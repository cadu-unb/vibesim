// Orthogonal wire router: A* over the grid with bend penalties.
//
// Connectivity rules make routing more than path finding: a route must not
// create connections the user didn't ask for. So it never passes through a
// pin or wire end, never runs along an existing wire (collinear overlap would
// merge nets), and never bends on an existing wire (a bend is a segment end,
// which would T-connect). Crossing a wire at right angles is fine.
export module vs.route;
import std;
import vs.model;

export namespace vs {

class RouteGrid {
public:
    enum : u8 { BODY = 1, PIN = 2, HW = 4, VW = 8, GOAL = 16, RESERVED = 32 };

    void init(Rect a) {
        area_ = a;
        w_ = a.max.x - a.min.x + 1;
        h_ = a.max.y - a.min.y + 1;
        f_.assign(std::size_t(w_) * std::size_t(h_), 0);
    }
    const Rect& area() const { return area_; }
    bool inside(Vec2i p) const { return area_.contains(p); }
    u8 get(Vec2i p) const { return inside(p) ? f_[idx(p)] : u8(BODY); }
    i32 width() const { return w_; }
    i32 height() const { return h_; }
    std::size_t idx(Vec2i p) const { return std::size_t(p.y - area_.min.y) * std::size_t(w_) + std::size_t(p.x - area_.min.x); }
    Vec2i point(std::size_t i) const { return {area_.min.x + i32(i % std::size_t(w_)), area_.min.y + i32(i / std::size_t(w_))}; }

    void add_body(const Rect& r) {
        if (!r.overlaps(area_)) return;
        for (i32 y = std::max(r.min.y, area_.min.y); y <= std::min(r.max.y, area_.max.y); ++y)
            for (i32 x = std::max(r.min.x, area_.min.x); x <= std::min(r.max.x, area_.max.x); ++x) f_[idx({x, y})] |= BODY;
    }
    void add_pin(Vec2i p) { if (inside(p)) f_[idx(p)] |= PIN; }
    void add_goal(Vec2i p) { if (inside(p)) f_[idx(p)] |= GOAL; }
    // Keeps the cells just outside a component in front of each pin free, so other nets
    // can't wall a pin in. `body` is the pin's component; pins in `own` stay unreserved.
    void reserve_escape(Vec2i pin, const Rect& body) {
        for (Vec2i d : {Vec2i{1, 0}, Vec2i{-1, 0}, Vec2i{0, 1}, Vec2i{0, -1}}) {
            Vec2i q = pin + d;
            if (!body.contains(q) && inside(q)) f_[idx(q)] |= RESERVED;
        }
    }
    void add_wire(const Wire& w) {
        if (!Rect{w.a, w.b}.overlaps(area_)) return;
        const u8 bit = w.horizontal() ? HW : VW;
        if (w.horizontal()) {
            for (i32 x = std::max(w.a.x, area_.min.x); x <= std::min(w.b.x, area_.max.x); ++x) if (inside({x, w.a.y})) f_[idx({x, w.a.y})] |= bit;
        } else {
            for (i32 y = std::max(w.a.y, area_.min.y); y <= std::min(w.b.y, area_.max.y); ++y) if (inside({w.a.x, y})) f_[idx({w.a.x, y})] |= bit;
        }
        add_pin(w.a);
        add_pin(w.b);
    }

private:
    Rect area_{};
    i32 w_ = 0, h_ = 0;
    std::vector<u8> f_;
};

constexpr Vec2i kDirs[4] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};

// Collapses a cell path into axis-aligned segments.
std::vector<Wire> path_to_wires(const std::vector<Vec2i>& pts) {
    std::vector<Wire> out;
    if (pts.size() < 2) return out;
    Vec2i start = pts[0];
    for (std::size_t i = 1; i < pts.size(); ++i) {
        bool last = i + 1 == pts.size();
        bool turn = !last && ((pts[i + 1].x - pts[i].x) != (pts[i].x - pts[i - 1].x) || (pts[i + 1].y - pts[i].y) != (pts[i].y - pts[i - 1].y));
        if (last || turn) { out.push_back(Wire::make(start, pts[i])); start = pts[i]; }
    }
    return out;
}

std::vector<Wire> l_route(Vec2i a, Vec2i b, bool h_first) {
    std::vector<Wire> out;
    if (a == b) return out;
    Vec2i mid = h_first ? Vec2i{b.x, a.y} : Vec2i{a.x, b.y};
    if (mid != a) out.push_back(Wire::make(a, mid));
    if (mid != b) out.push_back(Wire::make(mid, b));
    return out;
}

struct RouteOptions {
    int bend_cost = 6;
    int cross_cost = 1;
    std::size_t max_expansions = 400000;
    int prefer_dir = -1; // first-segment direction to favour (index into kDirs), -1 = none
    // Multi-target: stop at any GOAL cell (e.g. an already routed part of the same net).
    // `goal_box` bounds the GOAL cells and keeps the heuristic admissible.
    bool multi_goal = false;
    Rect goal_box{};
};

// A* from `from` to `to` inside the grid. Returns cell path (both ends included).
std::optional<std::vector<Vec2i>> route(const RouteGrid& g, Vec2i from, Vec2i to, RouteOptions opt = {}) {
    if (!g.inside(from) || !g.inside(to)) return std::nullopt;
    if (from == to && !opt.multi_goal) return std::vector<Vec2i>{from};
    const std::size_t ncell = std::size_t(g.width()) * std::size_t(g.height());
    const std::size_t nstate = ncell * 4;
    std::vector<i32> dist(nstate, std::numeric_limits<i32>::max());
    std::vector<u32> parent(nstate, ~0u);
    using Item = std::pair<i32, u32>; // (f, state)
    std::priority_queue<Item, std::vector<Item>, std::greater<>> pq;
    auto h = [&](Vec2i p) {
        if (opt.multi_goal) { // distance to the goal bounding box
            const Rect& b = opt.goal_box;
            return std::max({b.min.x - p.x, 0, p.x - b.max.x}) + std::max({b.min.y - p.y, 0, p.y - b.max.y});
        }
        i32 dx = std::abs(p.x - to.x), dy = std::abs(p.y - to.y);
        return dx + dy + (dx && dy ? opt.bend_cost : 0);
    };
    auto is_goal = [&](Vec2i p) { return p == to || (opt.multi_goal && (g.get(p) & RouteGrid::GOAL)); };
    const std::size_t s0 = g.idx(from);
    for (u32 d = 0; d < 4; ++d) {
        u32 st = u32(s0 * 4 + d);
        const i32 g0 = opt.prefer_dir >= 0 && d != u32(opt.prefer_dir) ? 1 : 0; // tie-break toward the drag direction
        dist[st] = g0;
        pq.push({g0 + h(from), st});
    }
    std::size_t expansions = 0;
    u32 goal = ~0u;
    while (!pq.empty()) {
        auto [f, st] = pq.top();
        pq.pop();
        const std::size_t cell = st / 4;
        const u32 d = st % 4;
        const i32 gcost = dist[st];
        const Vec2i p = g.point(cell);
        if (f - h(p) > gcost) continue; // stale entry
        if (p != from && is_goal(p)) { goal = st; break; }
        if (++expansions > opt.max_expansions) break;
        const u8 here = g.get(p);
        for (u32 nd = 0; nd < 4; ++nd) {
            if (nd == ((d + 2) & 3)) continue; // no U-turns
            i32 cost = gcost + 1;
            if (nd != d) {
                // a bend is a segment end: not allowed on wires or pins (except at the start)
                if (p != from && (here & (RouteGrid::HW | RouteGrid::VW | RouteGrid::PIN))) continue;
                cost += opt.bend_cost;
            }
            const Vec2i n = p + kDirs[nd];
            if (!g.inside(n)) continue;
            const u8 fl = g.get(n);
            const bool horiz = (nd & 1) == 0;
            if (!is_goal(n)) {
                if (fl & (RouteGrid::BODY | RouteGrid::PIN | RouteGrid::RESERVED)) continue;
                if (horiz ? (fl & RouteGrid::HW) : (fl & RouteGrid::VW)) continue; // would overlap a wire
                if (fl & (RouteGrid::HW | RouteGrid::VW)) cost += opt.cross_cost;
            }
            const u32 ns = u32(g.idx(n) * 4 + nd);
            if (cost < dist[ns]) {
                dist[ns] = cost;
                parent[ns] = st;
                pq.push({cost + h(n), ns});
            }
        }
    }
    if (goal == ~0u) return std::nullopt;
    std::vector<Vec2i> path;
    for (u32 st = goal; st != ~0u; st = parent[st]) {
        Vec2i p = g.point(st / 4);
        if (path.empty() || path.back() != p) path.push_back(p);
    }
    std::ranges::reverse(path);
    return path;
}

} // namespace vs
