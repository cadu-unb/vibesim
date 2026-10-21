// Editing logic: document, undo/redo, selection, tools, clipboard, hit testing.
// Input-agnostic: the UI translates mouse/keyboard into these calls.
export module vs.editor;
import std;
import vs.model;
import vs.io;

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
    enum class Drag { None, Marquee, Move, Wire, Poke };
    Drag drag = Drag::None;
    Vec2d press, cur;             // world coords
    Vec2i wire_from, wire_to;
    bool wire_h_first = true, wire_dir_set = false;
    Vec2i move_delta;
    i32 hover_comp = -1;
    Vec2i hover_grid;
    bool hover_port = false;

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
        cache_rev_ = ~0ull;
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
    i32 hit_wire(Vec2d p, double tol = 0.35) {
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
        if (port_points_.contains(g)) return true;
        for (auto& w : circ().wires) if (w.a == g || w.b == g) return true;
        return false;
    }
    bool is_port(Vec2i g) { refresh_cache(); return port_points_.contains(g); }

    static Vec2i snap(Vec2d p) { return {i32(std::lround(p.x)), i32(std::lround(p.y))}; }

    // ---- mouse ---------------------------------------------------------------------
    void mouse_move(Vec2d p) {
        cur = p;
        hover_grid = snap(p);
        hover_comp = hit_comp(p);
        double dx = p.x - hover_grid.x, dy = p.y - hover_grid.y;
        hover_port = dx * dx + dy * dy < 0.2 && is_connection_point(hover_grid);
        if (drag == Drag::Wire) {
            Vec2i g = snap(p);
            if (!wire_dir_set && (g.x != wire_from.x || g.y != wire_from.y)) {
                wire_h_first = std::abs(g.x - wire_from.x) >= std::abs(g.y - wire_from.y);
                wire_dir_set = true;
            }
            if (g == wire_from) wire_dir_set = false;
            wire_to = g;
        } else if (drag == Drag::Move) {
            move_delta = {i32(std::lround(p.x - press.x)), i32(std::lround(p.y - press.y))};
        }
    }

    void mouse_down(Vec2d p, bool shift, bool ctrl, bool double_click) {
        press = cur = p;
        Vec2i g = snap(p);
        const bool near_point = std::hypot(p.x - g.x, p.y - g.y) < 0.4;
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
        if (near_point && is_connection_point(g) && !(c >= 0 && sel.has_comp(u32(c)) && !is_port(g))) {
            start_wire(g);
            return;
        }
        if (c >= 0) {
            if (shift || ctrl) { Selection::toggle(sel.comps, u32(c)); return; }
            if (!sel.has_comp(u32(c))) { sel.clear(); sel.comps.push_back(u32(c)); }
            drag = Drag::Move;
            move_delta = {};
            return;
        }
        i32 w = hit_wire(p);
        if (w >= 0) {
            if (shift || ctrl) { Selection::toggle(sel.wires, u32(w)); return; }
            if (!sel.has_wire(u32(w))) { sel.clear(); sel.wires.push_back(u32(w)); }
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
        case Drag::Move: if (move_delta != Vec2i{}) move_selection(move_delta); break;
        case Drag::Marquee: marquee_select(); break;
        case Drag::Poke: if (poke_button_ >= 0) events.push_back({EditorEvent::Button, u32(poke_button_), 0}); poke_button_ = -1; break;
        case Drag::None: break;
        }
        drag = Drag::None;
        move_delta = {};
    }

    void cancel() {
        if (drag != Drag::None) { drag = Drag::None; move_delta = {}; return; }
        if (tool != Tool::Select) { tool = Tool::Select; return; }
        sel.clear();
    }

    // Wire preview segments while dragging (0, 1 or 2 segments).
    std::vector<Wire> wire_preview() const {
        std::vector<Wire> out;
        Vec2i a = wire_from, b = wire_to;
        if (a == b) return out;
        Vec2i mid = wire_h_first ? Vec2i{b.x, a.y} : Vec2i{a.x, b.y};
        if (mid != a) out.push_back(Wire::make(a, mid));
        if (mid != b) out.push_back(Wire::make(mid, b));
        return out;
    }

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
        checkpoint();
        for (u32 i : sel.comps) {
            auto& k = circ().comps[i];
            k.facing = u8((k.facing + dir) & 3);
        }
        touch();
    }

    void move_selection(Vec2i d) {
        if (sel.empty()) return;
        checkpoint();
        auto& c = circ();
        for (u32 i : sel.comps) c.comps[i].pos = c.comps[i].pos + d;
        for (u32 i : sel.wires) { c.wires[i].a = c.wires[i].a + d; c.wires[i].b = c.wires[i].b + d; }
        normalize_wires();
        touch();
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

    // Apply a property edit to every selected component of the same type.
    void edit_props(const std::function<void(Component&)>& f) {
        checkpoint();
        for (u32 i : sel.comps) f(circ().comps[i]);
        touch();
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
        cache_rev_ = ~0ull;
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
    std::unordered_set<Vec2i, Vec2iHash> port_points_;
    i32 poke_button_ = -1;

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
        port_points_.clear();
        layouts_.reserve(cs.size());
        bounds_.reserve(cs.size());
        for (auto& k : cs) {
            layouts_.push_back(layout_of(k, &proj));
            bounds_.push_back(world_rect(k, layouts_.back().body));
            for (auto& p : layouts_.back().ports) port_points_.insert(to_world(k, p.off));
        }
    }

    void start_wire(Vec2i g) {
        drag = Drag::Wire;
        wire_from = wire_to = g;
        wire_dir_set = false;
    }

    void finish_wire() {
        auto segs = wire_preview();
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
