// Editing logic: document, undo/redo, selection, tools, clipboard, hit testing.
// Input-agnostic: the UI translates mouse/keyboard into these calls.
export module vs.editor;
import std;
import vs.model;
import vs.io;
import vs.route;
import vs.arrange;

export namespace vs {

enum class Tool { Select, Wire, Place, Poke };

struct Selection {
    std::vector<u32> comps, wires; // sorted indices into the viewed circuit
    bool empty() const { return comps.empty() && wires.empty(); }
    void clear() { comps.clear(); wires.clear(); }
    bool has_comp(u32 i) const { return std::ranges::binary_search(comps, i); }
    bool has_wire(u32 i) const { return std::ranges::binary_search(wires, i); }
    static void toggle(std::vector<u32>& v, u32 i) {
        auto it = std::ranges::lower_bound(v, i);
        if (it != v.end() && *it == i) v.erase(it); else v.insert(it, i);
    }
    static void add(std::vector<u32>& v, u32 i) {
        auto it = std::ranges::lower_bound(v, i);
        if (it == v.end() || *it != i) v.insert(it, i);
    }
};

// Requests from the editor to the simulation / UI.
struct EditorEvent {
    enum Kind { Poke, Button, EditValue, OpenMemory, Drill } kind;
    u32 comp;
    u64 value = 0;
};

struct Vec2d { double x = 0, y = 0; };

class Editor {
public:
    Project proj;
    std::string path;
    bool dirty = false;

    int view = 0;                 // circuit being edited
    std::vector<u32> view_path;   // comp indices from main circuit down to the viewed instance (live view)
    Tool tool = Tool::Select;
    Component proto;              // component template for the Place tool
    Selection sel;
    std::vector<EditorEvent> events;
    std::string status;           // last action message

    // interaction state (read by UI for overlays)
    // Branch: pressed on an unselected wire; dragging starts a wire there, a click selects it.
    enum class Drag { None, Marquee, Move, Wire, Poke, Branch };
    Drag drag = Drag::None;
    Vec2d press, cur;             // world coords
    Vec2i wire_from, wire_to;
    bool wire_h_first = true, wire_dir_set = false;
    Vec2i move_delta;
    i32 hover_comp = -1;
    Vec2i hover_grid;
    bool hover_port = false;
    Vec2i hover_point;            // connection point under the pointer (valid when hover_port)
    bool wire_snapped = false;    // the wire being drawn ends on a pin or wire end
    // Pointer tolerances in world units. The UI sets them from screen pixels every frame so
    // targets keep the same on-screen size at any zoom.
    double pick_radius = 0.45;    // pins and wire ends
    double click_slop = 0.25;     // movement that still counts as a click
    bool smart_wires = true;   // route new wires around components (A*)
    bool force_simple = false; // set by the UI while Alt is held: plain L-shaped wires

    // Live rubber-band preview of a move: the circuit as it would look after release.
    struct Preview {
        Circuit circ;
        std::vector<i32> wire_src; // per preview wire: original wire it came from (-1 = none), for colouring
        std::vector<Rect> bounds;
        u64 rev = 0;
    };
    const Preview* preview() const { return preview_ ? &*preview_ : nullptr; }
    const Circuit& display_circ() const { return preview_ ? preview_->circ : circ(); }
    const std::vector<Rect>& display_bounds() { return preview_ ? preview_->bounds : bounds(); }
    u64 display_rev() const { return preview_ ? preview_->rev : 0; }

    Editor() { new_project(); }

    Circuit& circ() { return proj.circuits[view]; }
    const Circuit& circ() const { return proj.circuits[view]; }

    void new_project() {
        proj = {};
        proj.circuits.push_back({.name = "main"});
        view = 0;
        view_path.clear();
        sel.clear();
        undo_.clear(); redo_.clear();
        path.clear();
        dirty = false;
        touch(false);
    }

    void set_project(Project p, std::string file) {
        proj = std::move(p);
        view = proj.main;
        view_path.clear();
        sel.clear();
        undo_.clear(); redo_.clear();
        path = std::move(file);
        dirty = false;
        touch(false);
    }

    // ---- change tracking / undo ------------------------------------------------
    void touch(bool mark_dirty = true) {
        ++proj.rev;
        for (auto& c : proj.circuits) ++c.rev;
        if (mark_dirty) dirty = true;
        cache_rev_ = markers_rev_ = ~0ull;
    }
    // Undo snapshots hold only the edited circuit (plus main/view); structural edits that
    // add, remove or rename circuits snapshot the whole project.
    void checkpoint() { push_undo(capture(false, view)); }
    void checkpoint_full() { push_undo(capture(true, view)); }
    bool undo() { return step(undo_, redo_, "Undo"); }
    bool redo() { return step(redo_, undo_, "Redo"); }
    bool can_undo() const { return !undo_.empty(); }
    bool can_redo() const { return !redo_.empty(); }

    // ---- layout cache for the viewed circuit ----------------------------------
    const std::vector<Layout>& layouts() { refresh_cache(); return layouts_; }
    const std::vector<Rect>& bounds() { refresh_cache(); return bounds_; }

    // ---- hit testing -------------------------------------------------------------
    i32 hit_comp(Vec2d p) {
        refresh_cache();
        auto& cs = circ().comps;
        for (i32 i = i32(cs.size()) - 1; i >= 0; --i) {
            const Rect& r = bounds_[i];
            if (p.x >= r.min.x - 0.3 && p.x <= r.max.x + 0.3 && p.y >= r.min.y - 0.3 && p.y <= r.max.y + 0.3) return i;
        }
        return -1;
    }
    i32 hit_wire(Vec2d p) { return hit_wire(p, std::min(pick_radius * 0.8, 0.5)); }
    i32 hit_wire(Vec2d p, double tol) {
        auto& ws = circ().wires;
        for (i32 i = i32(ws.size()) - 1; i >= 0; --i) {
            const Wire& w = ws[i];
            double dx = std::max({double(w.a.x) - p.x, 0.0, p.x - double(w.b.x)});
            double dy = std::max({double(w.a.y) - p.y, 0.0, p.y - double(w.b.y)});
            if (dx * dx + dy * dy <= tol * tol) return i;
        }
        return -1;
    }
    // A connection point (port or wire end/body) at grid point g?
    bool is_connection_point(Vec2i g) {
        refresh_cache();
        return points_.contains(g);
    }
    // Nearest pin or wire end within pick_radius of p.
    std::optional<Vec2i> nearest_connection(Vec2d p) { return nearest_connection(p, pick_radius); }
    std::optional<Vec2i> nearest_connection(Vec2d p, double r) {
        refresh_cache();
        std::optional<Vec2i> best;
        double bd = r * r;
        for (i32 y = i32(std::ceil(p.y - r)); y <= i32(std::floor(p.y + r)); ++y)
            for (i32 x = i32(std::ceil(p.x - r)); x <= i32(std::floor(p.x + r)); ++x) {
                const double d = (x - p.x) * (x - p.x) + (y - p.y) * (y - p.y);
                if (d <= bd && points_.contains({x, y})) { bd = d; best = Vec2i{x, y}; }
            }
        return best;
    }
    // The pin or wire end a press at p would start a wire from. Over a part's body only a
    // tight radius counts, so presses there still select, move or toggle the part.
    std::optional<Vec2i> press_point(Vec2d p) {
        return nearest_connection(p, hit_comp(p) >= 0 ? std::min(pick_radius, 0.45) : pick_radius);
    }
    // Pins with nothing attached, and wire ends that connect to nothing (viewed circuit).
    const std::vector<Vec2i>& open_ports() { refresh_markers(); return open_ports_; }
    const std::vector<Vec2i>& dangling_ends() { refresh_markers(); return dangling_; }
    bool is_port(Vec2i g) {
        refresh_cache();
        auto it = points_.find(g);
        return it != points_.end() && (it->second & PORT);
    }

    static Vec2i snap(Vec2d p) { return {i32(std::lround(p.x)), i32(std::lround(p.y))}; }

    // ---- mouse ---------------------------------------------------------------------
    void mouse_move(Vec2d p) {
        cur = p;
        hover_grid = snap(p);
        hover_comp = hit_comp(p);
        const auto near = drag == Drag::Wire ? nearest_connection(p) : press_point(p);
        hover_port = near.has_value();
        if (near) hover_point = *near;
        if (drag == Drag::Branch && std::hypot(p.x - press.x, p.y - press.y) > click_slop) {
            start_wire(branch_from_);
            sel.clear();
        }
        if (drag == Drag::Wire) {
            // snap to a nearby pin or wire end, so the drop doesn't need pixel precision
            const auto target = near && *near != wire_from ? near : std::nullopt;
            wire_snapped = target.has_value();
            Vec2i g = target.value_or(snap(p));
            if (!wire_dir_set && (g.x != wire_from.x || g.y != wire_from.y)) {
                wire_h_first = std::abs(g.x - wire_from.x) >= std::abs(g.y - wire_from.y);
                wire_dir_set = true;
            }
            if (g == wire_from) wire_dir_set = false;
            wire_to = g;
            update_wire_route();
        } else if (drag == Drag::Move) {
            Vec2i d{i32(std::lround(p.x - press.x)), i32(std::lround(p.y - press.y))};
            if (d != move_delta) { move_delta = d; update_move_preview(); }
        }
    }

    void mouse_down(Vec2d p, bool shift, bool ctrl, bool double_click) {
        press = cur = p;
        Vec2i g = snap(p);
        click_toggle_ = -1;
        switch (tool) {
        case Tool::Place: place_at(g); return;
        case Tool::Wire: start_wire(g); return;
        case Tool::Poke: poke_down(p); return;
        case Tool::Select: break;
        }
        i32 c = hit_comp(p);
        if (double_click && c >= 0) {
            const Component& k = circ().comps[c];
            if (k.type == CompType::SubCircuit) { events.push_back({EditorEvent::Drill, u32(c)}); return; }
            if (k.type == CompType::RAM || k.type == CompType::ROM) { events.push_back({EditorEvent::OpenMemory, u32(c)}); return; }
        }
        if (auto pt = press_point(p); pt && !(c >= 0 && sel.has_comp(u32(c)) && !is_port(*pt))) {
            start_wire(*pt);
            return;
        }
        if (c >= 0) {
            if (shift || ctrl) { Selection::toggle(sel.comps, u32(c)); return; }
            // a plain click on a 1-bit input pin toggles it (decided on release)
            if (const Component& k = circ().comps[c]; k.type == CompType::PinIn && k.p.width == 1) click_toggle_ = c;
            if (!sel.has_comp(u32(c))) { sel.clear(); sel.comps.push_back(u32(c)); }
            drag = Drag::Move;
            move_delta = {};
            return;
        }
        i32 w = hit_wire(p);
        if (w >= 0) {
            if (shift || ctrl) { Selection::toggle(sel.wires, u32(w)); return; }
            if (!sel.has_wire(u32(w))) {
                // dragging from an unselected wire branches off it; a click selects it
                const Wire& ww = circ().wires[w];
                branch_from_ = {std::clamp(i32(std::lround(p.x)), ww.a.x, ww.b.x), std::clamp(i32(std::lround(p.y)), ww.a.y, ww.b.y)};
                branch_wire_ = w;
                drag = Drag::Branch;
                return;
            }
            drag = Drag::Move;
            move_delta = {};
            return;
        }
        if (!shift && !ctrl) sel.clear();
        drag = Drag::Marquee;
    }

    void mouse_up(Vec2d p) {
        cur = p;
        switch (drag) {
        case Drag::Wire: finish_wire(); break;
        case Drag::Move:
            if (move_delta != Vec2i{}) move_selection(move_delta);
            else if (click_toggle_ >= 0 && click_toggle_ < i32(circ().comps.size()) && std::hypot(p.x - press.x, p.y - press.y) <= click_slop) {
                Component& k = circ().comps[click_toggle_];
                k.p.value ^= 1;
                events.push_back({EditorEvent::Poke, u32(click_toggle_), k.p.value});
            }
            break;
        case Drag::Branch: sel.clear(); sel.wires.push_back(u32(branch_wire_)); break;
        case Drag::Marquee: marquee_select(); break;
        case Drag::Poke: if (poke_button_ >= 0) events.push_back({EditorEvent::Button, u32(poke_button_), 0}); poke_button_ = -1; break;
        case Drag::None: break;
        }
        drag = Drag::None;
        move_delta = {};
        click_toggle_ = -1;
        wire_snapped = false;
        preview_.reset();
    }

    void cancel() {
        if (drag != Drag::None) { drag = Drag::None; move_delta = {}; wire_snapped = false; preview_.reset(); return; }
        if (tool != Tool::Select) { tool = Tool::Select; return; }
        sel.clear();
    }

    // Wire segments that releasing the current wire drag would add.
    const std::vector<Wire>& wire_preview() const { return wire_route_; }

    // ---- editing operations ------------------------------------------------------
    void select_tool(Tool t) { tool = t; drag = Drag::None; }

    void begin_place(CompType t, std::string sub = {}) {
        proto = make_component(t);
        proto.p.sub = std::move(sub);
        tool = Tool::Place;
    }

    void place_at(Vec2i g) {
        checkpoint();
        Component c = proto;
        c.pos = g;
        circ().add(c);
        sel.clear();
        sel.comps.push_back(u32(circ().comps.size() - 1));
        touch();
        status = std::format("Placed {}", info(c.type).name);
    }

    void delete_selection() {
        if (sel.empty()) return;
        checkpoint();
        auto& c = circ();
        for (auto it = sel.comps.rbegin(); it != sel.comps.rend(); ++it) c.comps.erase(c.comps.begin() + *it);
        for (auto it = sel.wires.rbegin(); it != sel.wires.rend(); ++it) c.wires.erase(c.wires.begin() + *it);
        status = std::format("Deleted {} item(s)", sel.comps.size() + sel.wires.size());
        sel.clear();
        touch();
    }

    void rotate_selection(int dir = 1) {
        if (tool == Tool::Place) { proto.facing = u8((proto.facing + dir) & 3); return; }
        if (sel.comps.empty()) return;
        Change ch;
        for (u32 i : sel.comps) {
            Component k = circ().comps[i];
            k.facing = u8((k.facing + dir) & 3);
            ch.comps.push_back({i, std::move(k)});
        }
        commit(ch);
    }

    // Moves the selection; wires attached to moved pins follow (re-routed).
    void move_selection(Vec2i d) {
        if (sel.empty() || d == Vec2i{}) return;
        commit(move_change(d));
    }

    void select_all() {
        sel.clear();
        for (u32 i = 0; i < circ().comps.size(); ++i) sel.comps.push_back(i);
        for (u32 i = 0; i < circ().wires.size(); ++i) sel.wires.push_back(i);
    }

    std::string copy_text() const {
        if (sel.empty()) return {};
        Project p;
        p.circuits.push_back({.name = "clipboard"});
        auto& c = p.circuits[0];
        for (u32 i : sel.comps) c.comps.push_back(circ().comps[i]);
        for (u32 i : sel.wires) c.wires.push_back(circ().wires[i]);
        return save_project(p);
    }

    bool paste_text(const std::string& text, std::optional<Vec2i> at) {
        auto p = load_project(text);
        if (!p || p->circuits.empty()) { status = "Clipboard has no circuit data"; return false; }
        auto& src = p->circuits[0];
        if (src.comps.empty() && src.wires.empty()) return false;
        // anchor: top-left of pasted content
        Vec2i mn{std::numeric_limits<i32>::max(), std::numeric_limits<i32>::max()};
        for (auto& k : src.comps) { mn.x = std::min(mn.x, k.pos.x); mn.y = std::min(mn.y, k.pos.y); }
        for (auto& w : src.wires) { mn.x = std::min(mn.x, w.a.x); mn.y = std::min(mn.y, w.a.y); }
        Vec2i d = at ? *at - mn : Vec2i{2, 2};
        checkpoint();
        sel.clear();
        auto& c = circ();
        for (auto k : src.comps) {
            if (k.type == CompType::SubCircuit && k.p.sub == c.name) continue; // no self-recursion
            k.pos = k.pos + d;
            c.add(k);
            sel.comps.push_back(u32(c.comps.size() - 1));
        }
        for (auto w : src.wires) {
            c.wires.push_back({w.a + d, w.b + d});
            sel.wires.push_back(u32(c.wires.size() - 1));
        }
        touch();
        status = std::format("Pasted {} item(s)", src.comps.size() + src.wires.size());
        return true;
    }

    void duplicate() { auto t = copy_text(); if (!t.empty()) paste_text(t, std::nullopt); }

    // Apply a property edit to every selected component of the same type
    // (attached wires follow pins that move, e.g. when the input count changes).
    void edit_props(const std::function<void(Component&)>& f) {
        Change ch;
        for (u32 i : sel.comps) {
            Component k = circ().comps[i];
            f(k);
            ch.comps.push_back({i, std::move(k)});
        }
        commit(ch);
    }

    // ---- change planning: wires follow pins ---------------------------------------
    struct Change {
        std::vector<std::pair<u32, Component>> comps; // index -> new state
        Vec2i wire_delta{};                           // translation for `wires`
        std::vector<u32> wires;
    };
    struct Plan {
        std::vector<u8> remove;   // per existing wire: dropped (re-routed or translated)
        std::vector<Wire> add;
        std::vector<i32> add_src; // original wire each added segment replaces
    };

    // Traces every wire run attached to a pin that changes position and decides how it
    // follows: runs whose far end moves by the same offset are translated unchanged,
    // all others are re-routed from their fixed anchor to the pin's new position.
    Plan plan_change(const Change& ch) {
        refresh_cache();
        const Circuit& c = circ();
        const std::size_t nw = c.wires.size();
        Plan P;
        P.remove.assign(nw, 0);
        std::vector<u8> moved(nw, 0);
        for (u32 i : ch.wires) if (i < nw) moved[i] = 1;

        // old pin position -> new pin position
        std::unordered_map<Vec2i, Vec2i, Vec2iHash> pmap;
        std::vector<i32> override(c.comps.size(), -1);
        std::vector<Layout> new_layouts;
        for (std::size_t j = 0; j < ch.comps.size(); ++j) {
            auto& [i, k] = ch.comps[j];
            override[i] = i32(j);
            new_layouts.push_back(layout_of(k, &proj));
            const auto& lo = layouts_[i].ports;
            const auto& ln = new_layouts.back().ports;
            for (std::size_t q = 0; q < std::min(lo.size(), ln.size()); ++q) {
                Vec2i a = to_world(c.comps[i], lo[q].off), b = to_world(k, ln[q].off);
                if (a != b) pmap.try_emplace(a, b);
            }
        }
        if (ch.wire_delta != Vec2i{})
            for (u32 i : ch.wires) {
                pmap.try_emplace(c.wires[i].a, c.wires[i].a + ch.wire_delta);
                pmap.try_emplace(c.wires[i].b, c.wires[i].b + ch.wire_delta);
            }
        if (pmap.empty()) return P;

        std::unordered_map<Vec2i, std::vector<u32>, Vec2iHash> ends;
        for (u32 i = 0; i < nw; ++i) if (!moved[i]) { ends[c.wires[i].a].push_back(i); ends[c.wires[i].b].push_back(i); }
        auto in_interior = [&](Vec2i q) { return std::ranges::any_of(c.wires, [&](const Wire& w) { return w.interior(q); }); };

        struct Job { Vec2i from, to; std::vector<u32> chain; bool translate; Vec2i d; };
        std::vector<Job> jobs;
        std::vector<u8> visited(nw, 0);
        for (auto& [p, np] : pmap) {
            auto it = ends.find(p);
            if (it == ends.end()) continue;
            for (u32 w0 : it->second) {
                if (visited[w0]) continue;
                Job job;
                Vec2i cur = p, anchor = p;
                u32 w = w0;
                for (;;) {
                    visited[w] = 1;
                    job.chain.push_back(w);
                    const Vec2i q = c.wires[w].a == cur ? c.wires[w].b : c.wires[w].a;
                    anchor = q;
                    if (pmap.contains(q)) break;
                    auto& eq = ends[q];
                    if (eq.size() != 2 || (points_.contains(q) && (points_.at(q) & PORT)) || in_interior(q)) break; // junction, pin or end
                    u32 next = eq[0] == w ? eq[1] : eq[0];
                    if (visited[next]) break;
                    w = next;
                    cur = q;
                }
                auto am = pmap.find(anchor);
                job.from = am != pmap.end() ? am->second : anchor;
                job.to = np;
                job.d = np - p;
                job.translate = am != pmap.end() && am->second - anchor == job.d;
                jobs.push_back(std::move(job));
            }
        }

        // obstacles: components in their new state + pins
        std::vector<Rect> rects(c.comps.size());
        std::vector<std::vector<Vec2i>> pins(c.comps.size());
        for (std::size_t i = 0; i < c.comps.size(); ++i) {
            const Component& k = override[i] >= 0 ? ch.comps[override[i]].second : c.comps[i];
            const Layout& L = override[i] >= 0 ? new_layouts[override[i]] : layouts_[i];
            rects[i] = world_rect(k, L.body);
            for (auto& pt : L.ports) pins[i].push_back(to_world(k, pt.off));
        }
        std::vector<Wire> fixed; // wires that stay where they are (or are translated)
        for (u32 i = 0; i < nw; ++i) {
            if (moved[i]) fixed.push_back({c.wires[i].a + ch.wire_delta, c.wires[i].b + ch.wire_delta});
        }
        for (auto& j : jobs) for (u32 w : j.chain) P.remove[w] = 1;
        for (u32 i = 0; i < nw; ++i) if (!moved[i] && !P.remove[i]) fixed.push_back(c.wires[i]);

        auto add = [&](const Wire& w, i32 src) { P.add.push_back(w); P.add_src.push_back(src); fixed.push_back(w); };
        for (auto& j : jobs)
            if (j.translate) for (u32 w : j.chain) add({c.wires[w].a + j.d, c.wires[w].b + j.d}, i32(w));
        const bool use_router = smart_wires && jobs.size() <= 150;
        for (auto& j : jobs) {
            if (j.translate || j.from == j.to) continue;
            std::vector<Wire> segs;
            if (use_router) segs = route_between(j.from, j.to, rects, pins, fixed);
            if (segs.empty()) segs = l_route(j.from, j.to, true);
            for (auto& w : segs) add(w, i32(j.chain.front()));
        }
        return P;
    }

private:
    // Rebuilds the circuit with a change and its plan applied.
    Circuit apply_change(const Change& ch, const Plan& P, std::vector<i32>* src) const {
        Circuit n = circ();
        for (auto& [i, k] : ch.comps) n.comps[i] = k;
        std::vector<u8> moved(n.wires.size(), 0);
        for (u32 i : ch.wires) if (i < moved.size()) moved[i] = 1;
        std::vector<Wire> ws;
        if (src) src->clear();
        for (u32 i = 0; i < n.wires.size(); ++i) {
            if (i < P.remove.size() && P.remove[i]) continue;
            Wire w = n.wires[i];
            if (moved[i]) w = {w.a + ch.wire_delta, w.b + ch.wire_delta};
            ws.push_back(w);
            if (src) src->push_back(i32(i));
        }
        for (std::size_t k = 0; k < P.add.size(); ++k) {
            ws.push_back(P.add[k]);
            if (src) src->push_back(P.add_src[k]);
        }
        n.wires = std::move(ws);
        return n;
    }

    void commit(const Change& ch) {
        Plan P = plan_change(ch);
        // remember moved wires to keep them selected
        std::vector<Wire> keep;
        for (u32 i : sel.wires) keep.push_back({circ().wires[i].a + ch.wire_delta, circ().wires[i].b + ch.wire_delta});
        checkpoint();
        circ() = apply_change(ch, P, nullptr);
        sel.wires.clear();
        for (u32 i = 0; i < circ().wires.size(); ++i)
            if (std::ranges::find(keep, circ().wires[i]) != keep.end()) sel.wires.push_back(i);
        normalize_wires();
        preview_.reset();
        touch();
    }

    Change move_change(Vec2i d) const {
        Change ch;
        for (u32 i : sel.comps) {
            Component k = circ().comps[i];
            k.pos = k.pos + d;
            ch.comps.push_back({i, std::move(k)});
        }
        ch.wire_delta = d;
        ch.wires = sel.wires;
        return ch;
    }

    void update_move_preview() {
        if (move_delta == Vec2i{} || sel.comps.size() + sel.wires.size() > 3000) { preview_.reset(); return; }
        Change ch = move_change(move_delta);
        Plan P = plan_change(ch);
        Preview pv;
        pv.circ = apply_change(ch, P, &pv.wire_src);
        pv.bounds = bounds_;
        for (auto& [i, k] : ch.comps) pv.bounds[i] = world_rect(k, layouts_[i].body);
        pv.rev = ++preview_counter_;
        preview_ = std::move(pv);
    }

    // A* route between two points around the given obstacles; empty if none found.
    std::vector<Wire> route_between(Vec2i a, Vec2i b, const std::vector<Rect>& rects, const std::vector<std::vector<Vec2i>>& pins,
                                    const std::vector<Wire>& wires, int prefer_dir = -1) const {
        for (int margin : {8, 30}) {
            Rect area{{std::min(a.x, b.x) - margin, std::min(a.y, b.y) - margin}, {std::max(a.x, b.x) + margin, std::max(a.y, b.y) + margin}};
            if (i64(area.max.x - area.min.x + 1) * (area.max.y - area.min.y + 1) > 1'500'000) return {};
            RouteGrid g;
            g.init(area);
            const auto& cs = circ().comps;
            for (std::size_t i = 0; i < cs.size(); ++i) {
                if (cs[i].type == CompType::Text) continue;
                if (rects[i].overlaps(area)) g.add_body(rects[i]);
                for (Vec2i p : pins[i]) {
                    g.add_pin(p);
                    if (p != a && p != b) g.reserve_escape(p, rects[i]);
                }
            }
            for (auto& w : wires) g.add_wire(w);
            if (auto path = route(g, a, b, {.prefer_dir = prefer_dir})) return path_to_wires(*path);
        }
        return {};
    }

    // Electrical connectivity: nets formed by wires, T-junctions and touching pins.
    struct Conn {
        std::vector<u32> port_begin; // per comp: first index into port_net
        std::vector<i32> port_net;
        std::vector<i32> wire_net;
        i32 nnets = 0;
    };
    Conn connectivity() {
        refresh_cache();
        ensure_along();
        const Circuit& c = circ();
        const u32 nw = u32(c.wires.size());
        UnionFind uf(nw);
        std::unordered_map<Vec2i, u32, Vec2iHash> pid;
        auto point = [&](Vec2i p) {
            auto [it, fresh] = pid.try_emplace(p, 0u);
            if (fresh) {
                it->second = uf.add();
                if (auto a = along_.find(p); a != along_.end()) for (u32 w : a->second) uf.unite(it->second, w);
            }
            return it->second;
        };
        for (u32 w = 0; w < nw; ++w) { point(c.wires[w].a); point(c.wires[w].b); }
        Conn cn;
        std::vector<u32> port_pid;
        for (u32 i = 0; i < c.comps.size(); ++i) {
            cn.port_begin.push_back(u32(port_pid.size()));
            for (auto& pt : layouts_[i].ports) port_pid.push_back(point(to_world(c.comps[i], pt.off)));
        }
        cn.port_begin.push_back(u32(port_pid.size()));
        std::unordered_map<u32, i32> id;
        auto net_of = [&](u32 e) {
            auto [it, fresh] = id.try_emplace(uf.find(e), cn.nnets);
            if (fresh) ++cn.nnets;
            return it->second;
        };
        for (u32 w = 0; w < nw; ++w) cn.wire_net.push_back(net_of(w));
        for (u32 p : port_pid) cn.port_net.push_back(net_of(p));
        return cn;
    }

    template <class Term>
    std::optional<std::vector<Wire>> route_net(const std::vector<Term>& terms, Rect span, const std::vector<Rect>& rects,
                                               const std::vector<std::vector<Vec2i>>& pins, const std::vector<Wire>& others) const {
        for (int margin : {10, 30, 80}) {
            Rect area{{span.min.x - margin, span.min.y - margin}, {span.max.x + margin, span.max.y + margin}};
            if (i64(area.max.x - area.min.x + 1) * (area.max.y - area.min.y + 1) > 2'000'000) return std::nullopt;
            RouteGrid g;
            g.init(area);
            const auto& cs = circ().comps;
            for (std::size_t i = 0; i < cs.size(); ++i) {
                if (cs[i].type == CompType::Text) continue;
                if (rects[i].overlaps(area)) g.add_body(rects[i]);
                for (Vec2i p : pins[i]) {
                    g.add_pin(p);
                    if (std::ranges::none_of(terms, [&](const Term& t) { return t.p == p; })) g.reserve_escape(p, rects[i]);
                }
            }
            for (auto& w : others) g.add_wire(w);

            // tree grows from the driver (first output pin), else the left-most pin
            std::vector<Term> rest = terms;
            auto root = std::ranges::find_if(rest, [](const Term& t) { return t.out; });
            if (root == rest.end())
                root = std::ranges::min_element(rest, [](const Term& a, const Term& b) { return std::pair(a.p.x, a.p.y) < std::pair(b.p.x, b.p.y); });
            Rect tree{root->p, root->p};
            g.add_goal(root->p);
            rest.erase(root);
            std::vector<Wire> out;
            bool ok = true;
            while (!rest.empty()) {
                // next: the pin closest to the tree's bounding box
                auto dist = [&](const Term& t) {
                    return std::max({tree.min.x - t.p.x, 0, t.p.x - tree.max.x}) + std::max({tree.min.y - t.p.y, 0, t.p.y - tree.max.y});
                };
                auto it = std::ranges::min_element(rest, [&](const Term& a, const Term& b) { return dist(a) < dist(b); });
                auto path = route(g, it->p, it->p, {.multi_goal = true, .goal_box = tree});
                if (!path) {
                    ok = false;
                    break;
                }
                for (Vec2i q : *path) {
                    g.add_goal(q);
                    tree = {{std::min(tree.min.x, q.x), std::min(tree.min.y, q.y)}, {std::max(tree.max.x, q.x), std::max(tree.max.y, q.y)}};
                }
                for (auto& w : path_to_wires(*path)) out.push_back(w);
                rest.erase(it);
            }
            if (ok) return out;
        }
        return std::nullopt;
    }

    // Wires electrically connected (through wire ends and T-junctions) to any seed point.
    void ensure_along() {
        if (along_rev_ == proj.rev && along_view_ == view) return;
        const auto& ws = circ().wires;
        along_.clear();
        for (u32 i = 0; i < ws.size(); ++i) {
            const Wire& w = ws[i];
            Vec2i d{w.b.x > w.a.x ? 1 : 0, w.b.y > w.a.y ? 1 : 0};
            for (Vec2i q = w.a;; q = q + d) { along_[q].push_back(i); if (q == w.b) break; }
        }
        along_rev_ = proj.rev;
        along_view_ = view;
    }

    std::vector<u8> net_wires(std::initializer_list<Vec2i> seeds) {
        ensure_along();
        const auto& ws = circ().wires;
        std::vector<u8> in(ws.size(), 0);
        std::vector<u32> queue;
        auto visit_point = [&](Vec2i q, bool any) { // any: every wire through q; else only wires ending at q
            auto it = along_.find(q);
            if (it == along_.end()) return;
            for (u32 i : it->second)
                if (!in[i] && (any || ws[i].a == q || ws[i].b == q)) { in[i] = 1; queue.push_back(i); }
        };
        for (Vec2i s0 : seeds) visit_point(s0, true);
        while (!queue.empty()) {
            const Wire w = ws[queue.back()];
            queue.pop_back();
            visit_point(w.a, true); // T: this end lies on another wire, or plain wire-to-wire
            visit_point(w.b, true);
            Vec2i d{w.b.x > w.a.x ? 1 : 0, w.b.y > w.a.y ? 1 : 0};
            for (Vec2i q = w.a + d; q != w.b; q = q + d) visit_point(q, false); // other wires ending on this one
        }
        return in;
    }

    void update_wire_route() {
        const std::tuple key{wire_from, wire_to, wire_h_first, smart_wires && !force_simple, proj.rev};
        if (route_key_ && *route_key_ == key) return;
        route_key_ = key;
        wire_route_.clear();
        if (wire_from == wire_to) return;
        if (smart_wires && !force_simple) {
            refresh_cache();
            const auto& cs = circ().comps;
            std::vector<std::vector<Vec2i>> pins(cs.size());
            for (std::size_t i = 0; i < cs.size(); ++i)
                for (auto& p : layouts_[i].ports) pins[i].push_back(to_world(cs[i], p.off));
            // wires of the nets being joined are not obstacles: overlapping them just merges into the same net
            const auto joined = net_wires({wire_from, wire_to});
            std::vector<Wire> others;
            for (u32 i = 0; i < circ().wires.size(); ++i)
                if (!joined[i]) others.push_back(circ().wires[i]);
            const Vec2i d = wire_to - wire_from;
            const int dir = wire_h_first ? (d.x >= 0 ? 0 : 2) : (d.y >= 0 ? 1 : 3);
            wire_route_ = route_between(wire_from, wire_to, bounds_, pins, others, dir);
        }
        if (wire_route_.empty()) wire_route_ = l_route(wire_from, wire_to, wire_h_first);
    }

public:

    // ---- tidy wires ----------------------------------------------------------------
    // Rebuilds the wiring of the selected nets (every net if nothing is selected) as clean
    // routed trees: start at the net's driver pin, then connect each remaining pin to the
    // nearest point of the tree. Nets that can't be fully routed keep their old wiring.
    // Returns the number of nets re-routed.
    int tidy_wires() {
        refresh_cache();
        ensure_along();
        const Circuit& c = circ();
        const auto& ws = c.wires;
        if (ws.empty()) return 0;

        // label wire nets (one BFS over the point index)
        std::vector<i32> net(ws.size(), -1);
        i32 nnets = 0;
        std::vector<u32> queue;
        for (u32 i0 = 0; i0 < ws.size(); ++i0) {
            if (net[i0] >= 0) continue;
            net[i0] = nnets;
            queue.assign(1, i0);
            auto visit = [&](Vec2i q, bool any) {
                auto it = along_.find(q);
                if (it == along_.end()) return;
                for (u32 k : it->second)
                    if (net[k] < 0 && (any || ws[k].a == q || ws[k].b == q)) { net[k] = nnets; queue.push_back(k); }
            };
            while (!queue.empty()) {
                const Wire w = ws[queue.back()];
                queue.pop_back();
                visit(w.a, true);
                visit(w.b, true);
                Vec2i d{w.b.x > w.a.x ? 1 : 0, w.b.y > w.a.y ? 1 : 0};
                for (Vec2i q = w.a + d; q != w.b; q = q + d) visit(q, false);
            }
            ++nnets;
        }
        // terminals: pins lying on a net's wires
        struct Term { Vec2i p; bool out; };
        std::vector<std::vector<Term>> terms(nnets);
        std::vector<u8> scope(nnets, sel.empty() ? 1 : 0);
        for (u32 i : sel.wires) scope[net[i]] = 1;
        for (u32 ci = 0; ci < c.comps.size(); ++ci) {
            for (auto& pt : layouts_[ci].ports) {
                Vec2i wp = to_world(c.comps[ci], pt.off);
                auto it = along_.find(wp);
                if (it == along_.end()) continue;
                i32 n = net[it->second.front()];
                if (sel.has_comp(ci)) scope[n] = 1;
                auto& t = terms[n];
                if (std::ranges::none_of(t, [&](const Term& x) { return x.p == wp; })) t.push_back({wp, pt.dir == PortDir::Out});
            }
        }

        // obstacles shared by all nets
        std::vector<Rect> rects(c.comps.size());
        std::vector<std::vector<Vec2i>> pins(c.comps.size());
        for (std::size_t i = 0; i < c.comps.size(); ++i) {
            rects[i] = bounds_[i];
            for (auto& pt : layouts_[i].ports) pins[i].push_back(to_world(c.comps[i], pt.off));
        }
        std::vector<Wire> kept;
        std::vector<i32> todo;
        for (i32 n = 0; n < nnets; ++n) if (scope[n] && terms[n].size() >= 2) todo.push_back(n);
        if (todo.empty()) { status = "No nets to tidy"; return 0; }
        std::vector<u8> in_todo(nnets, 0);
        for (i32 n : todo) in_todo[n] = 1;
        for (u32 i = 0; i < ws.size(); ++i) if (!in_todo[net[i]]) kept.push_back(ws[i]);

        // small nets first: they get the direct routes
        auto span = [&](i32 n) {
            Rect b{terms[n][0].p, terms[n][0].p};
            for (auto& t : terms[n]) b = {{std::min(b.min.x, t.p.x), std::min(b.min.y, t.p.y)}, {std::max(b.max.x, t.p.x), std::max(b.max.y, t.p.y)}};
            return b;
        };
        std::ranges::stable_sort(todo, [&](i32 a, i32 b) {
            Rect ra = span(a), rb = span(b);
            return (ra.max.x - ra.min.x) + (ra.max.y - ra.min.y) < (rb.max.x - rb.min.x) + (rb.max.y - rb.min.y);
        });
        int done = 0, failed = 0;
        for (i32 n : todo) {
            if (auto r = route_net(terms[n], span(n), rects, pins, kept)) {
                kept.insert(kept.end(), r->begin(), r->end());
                ++done;
            } else {
                for (u32 i = 0; i < ws.size(); ++i) if (net[i] == n) kept.push_back(ws[i]);
                ++failed;
            }
        }
        checkpoint();
        circ().wires = std::move(kept);
        sel.wires.clear();
        normalize_wires();
        touch();
        status = failed ? std::format("Tidied {} net(s); {} kept as they were (no clean route)", done, failed)
                        : std::format("Tidied {} net(s)", done);
        return done;
    }

    // ---- auto-arrange ----------------------------------------------------------------
    // Lays out the selected components (or the whole circuit when fewer than two are
    // selected) left-to-right by signal flow, then re-routes every affected net.
    int arrange() {
        refresh_cache();
        ensure_along();
        const Circuit& c = circ();
        std::vector<u32> scope;
        const bool whole = sel.comps.size() < 2;
        if (whole) { for (u32 i = 0; i < c.comps.size(); ++i) scope.push_back(i); }
        else scope = sel.comps;
        // routing nets (wires + touching pins) and flow nets (also joined by tunnel label)
        const Conn cn = connectivity();

        // A tunnel whose net has exactly one real pin is a satellite: it is left out of the
        // layout and re-attached directly to that pin afterwards.
        std::vector<std::vector<std::pair<u32, u32>>> real_pins(cn.nnets); // (comp, port), non-tunnel
        for (u32 i = 0; i < c.comps.size(); ++i)
            if (c.comps[i].type != CompType::Tunnel)
                for (u32 q = 0; q < layouts_[i].ports.size(); ++q) real_pins[cn.port_net[cn.port_begin[i] + q]].push_back({i, q});
        std::vector<std::pair<u32, std::pair<u32, u32>>> satellites; // tunnel -> anchor pin
        std::vector<u8> is_satellite(c.comps.size(), 0);
        for (u32 i : scope) {
            if (c.comps[i].type != CompType::Tunnel) continue;
            const auto& rp = real_pins[cn.port_net[cn.port_begin[i]]];
            if (rp.size() != 1) continue;
            satellites.push_back({i, rp[0]});
            is_satellite[i] = 1;
        }

        std::vector<u32> nodes_of; // graph node -> comp
        for (u32 i : scope)
            if (c.comps[i].type != CompType::Text && !is_satellite[i]) nodes_of.push_back(i);
        if (nodes_of.size() < 2) { status = "Nothing to arrange"; return 0; }
        if (nodes_of.size() > 5000) { status = "Too many components to auto-arrange (max 5000); select a part"; return 0; }
        UnionFind flow(std::size_t(cn.nnets));
        {
            std::unordered_map<std::string, i32> by_label;
            for (u32 i = 0; i < c.comps.size(); ++i) {
                if (c.comps[i].type != CompType::Tunnel || c.comps[i].p.label.empty()) continue;
                i32 nt = cn.port_net[cn.port_begin[i]];
                auto [it, fresh] = by_label.try_emplace(c.comps[i].p.label, nt);
                if (!fresh) flow.unite(u32(it->second), u32(nt));
            }
        }
        std::vector<u8> net_has_out(cn.nnets, 0);
        for (u32 i = 0; i < c.comps.size(); ++i)
            for (u32 q = 0; q < layouts_[i].ports.size(); ++q)
                if (layouts_[i].ports[q].dir == PortDir::Out && c.comps[i].type != CompType::Tunnel)
                    net_has_out[cn.port_net[cn.port_begin[i] + q]] = 1;

        // new orientation: everything faces east (left-to-right flow), tunnels face their net
        std::vector<Component> nc(c.comps.begin(), c.comps.end());
        for (u32 i : nodes_of) {
            Component& k = nc[i];
            if (k.type == CompType::Tunnel) k.facing = net_has_out[cn.port_net[cn.port_begin[i]]] ? 0 : 2;
            else if ((info(k.type).flags & PF_FACING) && k.type != CompType::Power && k.type != CompType::Ground) k.facing = 0;
        }

        // graph
        std::vector<LNode> ln(nodes_of.size());
        std::vector<Rect> rel(nodes_of.size()); // body relative to pos
        for (u32 v = 0; v < nodes_of.size(); ++v) {
            const u32 i = nodes_of[v];
            Component k = nc[i];
            k.pos = {};
            rel[v] = world_rect(k, layouts_[i].body);
            const bool labeled = !k.p.label.empty() && k.type != CompType::Tunnel;
            ln[v].w = rel[v].max.x - rel[v].min.x;
            ln[v].h = rel[v].max.y - rel[v].min.y + (labeled ? 1 : 0);
            ln[v].hint = float(bounds_[i].min.y) + float(bounds_[i].min.x) * 1e-4f;
            switch (k.type) {
            case CompType::PinIn: case CompType::Clock: case CompType::Button: ln[v].pin = 1; break;
            case CompType::PinOut: case CompType::LED: case CompType::SevenSeg: case CompType::HexDisplay:
            case CompType::LedMatrix: case CompType::Probe: ln[v].pin = 2; break;
            default: break;
            }
        }
        std::vector<LEdge> le;
        {
            struct End { u32 node; PortDir dir; };
            std::unordered_map<u32, std::vector<End>> by_net;
            for (u32 v = 0; v < nodes_of.size(); ++v) {
                const u32 i = nodes_of[v];
                for (u32 q = 0; q < layouts_[i].ports.size(); ++q)
                    by_net[flow.find(u32(cn.port_net[cn.port_begin[i] + q]))].push_back({v, layouts_[i].ports[q].dir});
            }
            for (auto& [_, ends] : by_net) {
                const bool has_out = std::ranges::any_of(ends, [](const End& e) { return e.dir == PortDir::Out; });
                for (auto& d : ends) {
                    const bool driver = has_out ? d.dir == PortDir::Out : d.dir == PortDir::InOut;
                    if (!driver) continue;
                    for (auto& t : ends) {
                        const bool sink = has_out ? t.dir != PortDir::Out : t.dir == PortDir::In;
                        if (sink && t.node != d.node) le.push_back({d.node, t.node});
                    }
                }
            }
        }
        const auto tl = layered_layout(ln, le);

        // place: keep the arrangement where the scope was
        Vec2i origin{std::numeric_limits<i32>::max(), std::numeric_limits<i32>::max()};
        for (u32 i : nodes_of) { origin.x = std::min(origin.x, bounds_[i].min.x); origin.y = std::min(origin.y, bounds_[i].min.y); }
        for (u32 v = 0; v < nodes_of.size(); ++v) {
            Component& k = nc[nodes_of[v]];
            const bool labeled = !k.p.label.empty() && k.type != CompType::Tunnel;
            k.pos = origin + tl[v] + Vec2i{0, labeled ? 1 : 0} - rel[v].min;
        }
        for (auto& [t, anchor] : satellites) { // tunnels sit on their pin, flag pointing away
            const auto [ai, aq] = anchor;
            Component& tn = nc[t];
            tn.pos = to_world(nc[ai], layouts_[ai].ports[aq].off);
            const Rect r = world_rect(nc[ai], layouts_[ai].body);
            tn.facing = tn.pos.x <= r.min.x ? 2 : tn.pos.x >= r.max.x ? 0 : tn.pos.y <= r.min.y ? 3 : 1;
        }
        if (whole) { // text labels in a row above the arrangement
            i32 tx = origin.x;
            for (u32 i = 0; i < nc.size(); ++i)
                if (nc[i].type == CompType::Text) {
                    nc[i].pos = {tx, origin.y - 3};
                    tx += i32(nc[i].p.label.size()) / 2 + 4;
                }
        }

        // re-route every net touching a moved component
        std::vector<u8> affected(cn.nnets, 0);
        for (u32 i : scope)
            for (u32 q = 0; q < layouts_[i].ports.size(); ++q) affected[cn.port_net[cn.port_begin[i] + q]] = 1;
        struct Term { Vec2i p; bool out; };
        std::vector<std::vector<Term>> terms(cn.nnets);
        for (u32 i = 0; i < nc.size(); ++i)
            for (u32 q = 0; q < layouts_[i].ports.size(); ++q) {
                i32 nt = cn.port_net[cn.port_begin[i] + q];
                if (!affected[nt]) continue;
                Vec2i wp = to_world(nc[i], layouts_[i].ports[q].off);
                if (std::ranges::none_of(terms[nt], [&](const Term& t) { return t.p == wp; }))
                    terms[nt].push_back({wp, layouts_[i].ports[q].dir == PortDir::Out});
            }
        std::vector<Wire> wires;
        for (u32 w = 0; w < c.wires.size(); ++w) if (!affected[cn.wire_net[w]]) wires.push_back(c.wires[w]);
        std::vector<Rect> rects(nc.size());
        std::vector<std::vector<Vec2i>> pins(nc.size());
        for (u32 i = 0; i < nc.size(); ++i) {
            rects[i] = world_rect(nc[i], layouts_[i].body);
            for (auto& pt : layouts_[i].ports) pins[i].push_back(to_world(nc[i], pt.off));
        }
        std::vector<i32> todo;
        for (i32 nt = 0; nt < cn.nnets; ++nt) if (affected[nt] && terms[nt].size() >= 2) todo.push_back(nt);
        auto span_of = [&](i32 nt) {
            Rect b{terms[nt][0].p, terms[nt][0].p};
            for (auto& t : terms[nt]) b = {{std::min(b.min.x, t.p.x), std::min(b.min.y, t.p.y)}, {std::max(b.max.x, t.p.x), std::max(b.max.y, t.p.y)}};
            return b;
        };
        std::ranges::stable_sort(todo, [&](i32 a, i32 b) {
            Rect ra = span_of(a), rb = span_of(b);
            return (ra.max.x - ra.min.x) + (ra.max.y - ra.min.y) < (rb.max.x - rb.min.x) + (rb.max.y - rb.min.y);
        });
        int fallback = 0, auto_label = 0;
        std::vector<Component> tunnels;
        std::unordered_set<std::string> labels;
        for (auto& k : nc) if (k.type == CompType::Tunnel) labels.insert(k.p.label);
        for (i32 nt : todo) {
            if (auto r = route_net(terms[nt], span_of(nt), rects, pins, wires)) {
                wires.insert(wires.end(), r->begin(), r->end());
            } else { // no clean route: join the pins with same-label tunnels (exact, can't short anything)
                ++fallback;
                std::string label;
                do label = std::format("net{}", ++auto_label); while (labels.contains(label));
                labels.insert(label);
                for (auto& t : terms[nt]) {
                    Component tn = make_component(CompType::Tunnel);
                    tn.p.label = label;
                    tn.pos = t.p;
                    // match the pin's width and point the flag away from its component
                    for (u32 i = 0; i < nc.size(); ++i) {
                        auto it = std::ranges::find(pins[i], t.p);
                        if (it == pins[i].end()) continue;
                        const Rect& r = rects[i];
                        tn.facing = t.p.x <= r.min.x ? 2 : t.p.x >= r.max.x ? 0 : t.p.y <= r.min.y ? 3 : 1;
                        tn.p.width = std::max<u8>(1, layouts_[i].ports[std::size_t(it - pins[i].begin())].width);
                        break;
                    }
                    tunnels.push_back(tn);
                }
            }
        }

        checkpoint();
        circ().comps = std::move(nc);
        for (auto& t : tunnels) circ().add(t);
        circ().wires = std::move(wires);
        sel.wires.clear();
        normalize_wires();
        touch();
        status = std::format("Arranged {} component(s) in {} net(s){}", nodes_of.size(), todo.size(),
                             fallback ? std::format("; {} net(s) joined with tunnels (no clean route)", fallback) : "");
        return int(nodes_of.size());
    }

    // ---- circuits ------------------------------------------------------------------
    void add_circuit(std::string name) {
        checkpoint_full();
        proj.circuits.push_back({.name = std::move(name)});
        set_view(int(proj.circuits.size()) - 1);
        touch();
    }
    void set_view(int ci, std::vector<u32> path = {}) {
        view = std::clamp(ci, 0, int(proj.circuits.size()) - 1);
        view_path = std::move(path);
        sel.clear();
        drag = Drag::None;
        cache_rev_ = markers_rev_ = ~0ull;
    }
    bool rename_circuit(int ci, const std::string& name) {
        if (name.empty() || proj.find(name) >= 0) return false;
        checkpoint_full();
        std::string old = proj.circuits[ci].name;
        proj.circuits[ci].name = name;
        for (auto& c : proj.circuits)
            for (auto& k : c.comps)
                if (k.type == CompType::SubCircuit && k.p.sub == old) k.p.sub = name;
        touch();
        return true;
    }
    bool delete_circuit(int ci) {
        if (proj.circuits.size() <= 1) return false;
        const std::string name = proj.circuits[ci].name;
        for (auto& c : proj.circuits)
            for (auto& k : c.comps)
                if (k.type == CompType::SubCircuit && k.p.sub == name) { status = "Circuit is in use"; return false; }
        checkpoint_full();
        proj.circuits.erase(proj.circuits.begin() + ci);
        if (proj.main == ci) proj.main = 0;
        else if (proj.main > ci) --proj.main;
        set_view(std::min(view, int(proj.circuits.size()) - 1));
        touch();
        return true;
    }
    // Swap circuit `ci` with its neighbour (delta -1 = up, +1 = down). False, with nothing
    // changed, when delta is not -1/+1 or either index is outside the list.
    bool move_circuit(int ci, int delta) {
        const int n = int(proj.circuits.size()), cj = ci + delta;
        if ((delta != -1 && delta != 1) || ci < 0 || ci >= n || cj < 0 || cj >= n) return false;
        checkpoint_full();
        std::swap(proj.circuits[ci], proj.circuits[cj]);
        // main and view follow their circuit, not the slot. No set_view(): the viewed circuit
        // is the same one, so the navigation path and the selection stay valid.
        // Sub-circuit instances refer to circuits by name, so they need no fixing.
        auto follow = [&](int& i) { i = i == ci ? cj : i == cj ? ci : i; };
        follow(proj.main);
        follow(view);
        touch();
        return true;
    }

    // Merge collinear overlapping wires and drop zero-length ones.
    void normalize_wires() {
        auto& ws = circ().wires;
        std::vector<Wire> h, v, out;
        for (auto& w : ws) {
            if (w.a == w.b) continue;
            (w.horizontal() ? h : v).push_back(w);
        }
        auto merge = [&](std::vector<Wire>& list, bool horiz) {
            std::ranges::sort(list, [&](const Wire& a, const Wire& b) {
                return horiz ? std::pair(a.a.y, a.a.x) < std::pair(b.a.y, b.a.x) : std::pair(a.a.x, a.a.y) < std::pair(b.a.x, b.a.y);
            });
            for (std::size_t i = 0; i < list.size();) {
                Wire cur = list[i++];
                while (i < list.size()) {
                    const Wire& n = list[i];
                    bool same_line = horiz ? n.a.y == cur.a.y : n.a.x == cur.a.x;
                    bool overlap = horiz ? n.a.x < cur.b.x : n.a.y < cur.b.y; // strictly overlapping (touching ends stay separate)
                    if (!same_line || !overlap) break;
                    if (horiz) cur.b.x = std::max(cur.b.x, n.b.x); else cur.b.y = std::max(cur.b.y, n.b.y);
                    ++i;
                }
                out.push_back(cur);
            }
        };
        merge(h, true);
        merge(v, false);
        // keep selected wires selected: re-find them by geometry
        std::vector<Wire> picked;
        for (u32 i : sel.wires) if (i < ws.size()) picked.push_back(ws[i]);
        sel.wires.clear();
        for (u32 i = 0; i < out.size(); ++i)
            for (auto& w : picked)
                if (out[i].contains(w.a) && out[i].contains(w.b)) { sel.wires.push_back(i); break; }
        ws = std::move(out);
    }

private:
    struct Snap {
        std::optional<Project> full; // structural edit: whole project
        int circuit = 0;             // otherwise: this circuit's contents
        Circuit circ;
        int main = 0, view = 0;
        std::size_t cost() const {
            if (!full) return circ.comps.size() + circ.wires.size() + 1;
            std::size_t n = 1;
            for (auto& c : full->circuits) n += c.comps.size() + c.wires.size();
            return n;
        }
    };
    static constexpr std::size_t kUndoBudget = 2'000'000; // components + wires kept across all snapshots
    static constexpr std::size_t kUndoMaxSteps = 200;
    std::deque<Snap> undo_, redo_;

    Snap capture(bool full, int ci) const {
        Snap s;
        s.main = proj.main;
        s.view = view;
        s.circuit = ci;
        if (full) s.full = proj;
        else s.circ = proj.circuits[ci];
        return s;
    }
    void push_undo(Snap s) {
        undo_.push_back(std::move(s));
        redo_.clear();
        std::size_t total = 0;
        for (auto& u : undo_) total += u.cost();
        while (undo_.size() > 1 && (undo_.size() > kUndoMaxSteps || total > kUndoBudget)) {
            total -= undo_.front().cost();
            undo_.pop_front();
        }
    }
    bool step(std::deque<Snap>& from, std::deque<Snap>& to, const char* what) {
        if (from.empty()) return false;
        Snap s = std::move(from.back());
        from.pop_back();
        if (!s.full && s.circuit >= int(proj.circuits.size())) return false;
        to.push_back(capture(s.full.has_value(), s.circuit));
        restore(std::move(s));
        status = what;
        return true;
    }
    u64 cache_rev_ = ~0ull;
    int cache_view_ = -1;
    std::vector<Layout> layouts_;
    std::vector<Rect> bounds_;
    // Ports and wire ends (where a wire can start or snap), with how many of each meet there.
    enum : u8 { PORT = 1, PORT2 = 2, END = 4, END2 = 8 };
    std::unordered_map<Vec2i, u8, Vec2iHash> points_;
    u64 markers_rev_ = ~0ull;
    int markers_view_ = -1;
    std::vector<Vec2i> open_ports_, dangling_;
    i32 click_toggle_ = -1;
    Vec2i branch_from_;
    i32 branch_wire_ = -1;
    i32 poke_button_ = -1;
    std::optional<Preview> preview_;
    u64 preview_counter_ = 0;
    std::vector<Wire> wire_route_;
    std::unordered_map<Vec2i, std::vector<u32>, Vec2iHash> along_; // grid point -> wires covering it
    u64 along_rev_ = ~0ull;
    int along_view_ = -1;
    std::optional<std::tuple<Vec2i, Vec2i, bool, bool, u64>> route_key_;

    void restore(Snap s) {
        if (s.full) proj = std::move(*s.full);
        else proj.circuits[s.circuit] = std::move(s.circ);
        proj.main = std::clamp(s.main, 0, int(proj.circuits.size()) - 1);
        view = std::clamp(s.view, 0, int(proj.circuits.size()) - 1);
        sel.clear();
        touch();
    }

    void refresh_cache() {
        if (cache_rev_ == proj.rev && cache_view_ == view) return;
        cache_rev_ = proj.rev;
        cache_view_ = view;
        const auto& cs = circ().comps;
        layouts_.clear();
        bounds_.clear();
        points_.clear();
        layouts_.reserve(cs.size());
        bounds_.reserve(cs.size());
        for (auto& k : cs) {
            layouts_.push_back(layout_of(k, &proj));
            bounds_.push_back(world_rect(k, layouts_.back().body));
            for (auto& p : layouts_.back().ports) {
                u8& f = points_[to_world(k, p.off)];
                f |= (f & PORT) ? PORT2 : PORT;
            }
        }
        for (auto& w : circ().wires)
            for (Vec2i e : {w.a, w.b}) {
                u8& f = points_[e];
                f |= (f & END) ? END2 : END;
            }
    }

    // Connection status for the canvas markers; computed on first use after an edit.
    void refresh_markers() {
        refresh_cache();
        if (markers_rev_ == proj.rev && markers_view_ == view) return;
        markers_rev_ = proj.rev;
        markers_view_ = view;
        std::unordered_set<Vec2i, Vec2iHash> on_body; // points lying inside a wire (T-junctions, pins on a wire)
        for (auto& w : circ().wires) {
            const Vec2i d{w.b.x > w.a.x ? 1 : 0, w.b.y > w.a.y ? 1 : 0};
            if (d == Vec2i{}) continue;
            for (Vec2i q = w.a + d; q != w.b; q = q + d)
                if (points_.contains(q)) on_body.insert(q);
        }
        open_ports_.clear();
        dangling_.clear();
        for (auto& [p, f] : points_) {
            if ((f & PORT) && !(f & (PORT2 | END)) && !on_body.contains(p)) open_ports_.push_back(p);
            if ((f & END) && !(f & (END2 | PORT)) && !on_body.contains(p)) dangling_.push_back(p);
        }
    }

    void start_wire(Vec2i g) {
        drag = Drag::Wire;
        wire_from = wire_to = g;
        wire_dir_set = false;
        route_key_.reset();
        wire_route_.clear();
    }

    void finish_wire() {
        auto segs = wire_route_;
        if (segs.empty()) return;
        checkpoint();
        for (auto& s : segs) circ().wires.push_back(s);
        normalize_wires();
        touch();
    }

    void marquee_select() {
        refresh_cache();
        double x0 = std::min(press.x, cur.x), x1 = std::max(press.x, cur.x);
        double y0 = std::min(press.y, cur.y), y1 = std::max(press.y, cur.y);
        if (x1 - x0 < 0.2 && y1 - y0 < 0.2) return;
        auto inside = [&](Vec2i p) { return p.x >= x0 && p.x <= x1 && p.y >= y0 && p.y <= y1; };
        for (u32 i = 0; i < bounds_.size(); ++i)
            if (inside(bounds_[i].min) && inside(bounds_[i].max)) Selection::add(sel.comps, i);
        auto& ws = circ().wires;
        for (u32 i = 0; i < ws.size(); ++i)
            if (inside(ws[i].a) && inside(ws[i].b)) Selection::add(sel.wires, i);
    }

    void poke_down(Vec2d p) {
        i32 c = hit_comp(p);
        drag = Drag::Poke;
        if (c < 0) return;
        Component& k = circ().comps[c];
        switch (k.type) {
        case CompType::PinIn:
            if (k.p.width == 1) {
                k.p.value ^= 1;
                events.push_back({EditorEvent::Poke, u32(c), k.p.value});
            } else {
                // click on a hex digit cycles it; the UI may also open an editor
                events.push_back({EditorEvent::EditValue, u32(c), k.p.value});
            }
            break;
        case CompType::Button:
            poke_button_ = c;
            events.push_back({EditorEvent::Button, u32(c), 1});
            break;
        case CompType::RAM: case CompType::ROM:
            events.push_back({EditorEvent::OpenMemory, u32(c)});
            break;
        case CompType::SubCircuit:
            events.push_back({EditorEvent::Drill, u32(c)});
            break;
        default: break;
        }
    }
};

} // namespace vs
