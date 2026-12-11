// Headless editor tests: drive the Editor with mouse events, then simulate.
import std;
import vs.model;
import vs.sim;
import vs.io;
import vs.editor;

using namespace vs;

static int g_fail = 0, g_pass = 0;
#define CHECK(cond, ...)                                                                       \
    do {                                                                                       \
        if (cond) ++g_pass;                                                                    \
        else { ++g_fail; std::println("  FAIL {}:{}: {} {}", __FILE__, __LINE__, #cond, std::format(__VA_ARGS__)); } \
    } while (0)

static Vec2d at(double x, double y) { return {x, y}; }

static void click(Editor& ed, Vec2d p, bool shift = false) {
    ed.mouse_move(p);
    ed.mouse_down(p, shift, false, false);
    ed.mouse_up(p);
}
static void drag(Editor& ed, Vec2d a, Vec2d b) {
    ed.mouse_move(a);
    ed.mouse_down(a, false, false, false);
    ed.mouse_move({(a.x + b.x) / 2, (a.y + b.y) / 2});
    ed.mouse_move(b);
    ed.mouse_up(b);
}
static void place(Editor& ed, CompType t, int x, int y) {
    ed.begin_place(t);
    click(ed, at(x, y));
    ed.select_tool(Tool::Select);
}

// Build a 2-input AND circuit by mouse, return output value for inputs (a, b)
struct Sim {
    std::shared_ptr<Netlist> nl;
    Engine eng;
    explicit Sim(const Project& p) { nl = compile(p, 1); eng.load(nl); eng.settle(); }
    void set(u32 k, u64 v) { eng.poke(u32(nl->instances[0].comp_sim[k]), Value::known(v, 1)); eng.settle(); }
    Value get(u32 k) { return eng.port_value(nl->instances[0].comp_port[k]); }
};

static void build_and(Editor& ed) {
    place(ed, CompType::PinIn, 0, 9);    // 0
    place(ed, CompType::PinIn, 0, 11);   // 1
    place(ed, CompType::And, 10, 10);    // 2: inputs (6,9) (6,11), out (10,10)
    place(ed, CompType::PinOut, 16, 10); // 3
    drag(ed, at(0, 9), at(6, 9));        // starts on a port -> draws a wire
    drag(ed, at(0, 11), at(6, 11));
    drag(ed, at(10, 10), at(16, 10));
}

static bool and_works(const Project& p) {
    Sim s(p);
    bool ok = true;
    for (int a = 0; a < 2; ++a)
        for (int b = 0; b < 2; ++b) {
            s.set(0, a); s.set(1, b);
            ok &= s.get(3) == Value::known(a & b, 1);
        }
    return ok;
}

static void test_build_by_mouse() {
    Editor ed;
    build_and(ed);
    CHECK(ed.circ().comps.size() == 4, "{} comps", ed.circ().comps.size());
    CHECK(ed.circ().wires.size() == 3, "{} wires", ed.circ().wires.size());
    CHECK(and_works(ed.proj), "AND drawn by mouse simulates correctly");
}

static bool all_orthogonal(const Circuit& c) {
    return std::ranges::all_of(c.wires, [](const Wire& w) { return w.a.x == w.b.x || w.a.y == w.b.y; });
}

// No wire may pass through (or end inside) a component body except at its own pins.
static bool wires_avoid_bodies(const Project& p, const Circuit& c) {
    for (auto& k : c.comps) {
        if (k.type == CompType::Text) continue;
        Layout L = layout_of(k, &p);
        Rect r = world_rect(k, L.body);
        std::vector<Vec2i> pins;
        for (auto& pt : L.ports) pins.push_back(to_world(k, pt.off));
        for (auto& w : c.wires) {
            Vec2i d{w.b.x > w.a.x ? 1 : 0, w.b.y > w.a.y ? 1 : 0};
            for (Vec2i q = w.a;; q = q + d) {
                bool pin = std::ranges::find(pins, q) != pins.end();
                if (!pin && q.x > r.min.x && q.x < r.max.x && q.y > r.min.y && q.y < r.max.y) return false;
                if (q == w.b) break;
            }
        }
    }
    return true;
}

static void test_move_undo_redo() {
    Editor ed;
    build_and(ed);
    // drag the AND gate's body down by 4: its wires follow
    drag(ed, at(8, 10), at(8, 14));
    CHECK(ed.circ().comps[2].pos == (Vec2i{10, 14}), "moved to ({}, {})", ed.circ().comps[2].pos.x, ed.circ().comps[2].pos.y);
    CHECK(and_works(ed.proj), "still connected after move");
    CHECK(all_orthogonal(ed.circ()), "re-routed wires are orthogonal");
    CHECK(!ed.preview(), "preview cleared after release");
    // move a pin far away, then the output pin: still connected
    drag(ed, at(-1, 9), at(-1, -6));
    drag(ed, at(17, 10), at(30, 25));
    CHECK(and_works(ed.proj), "connected after moving the pins");
    CHECK(wires_avoid_bodies(ed.proj, ed.circ()), "re-routed wires avoid component bodies");
    ed.undo(); ed.undo();
    CHECK(ed.undo(), "undo");
    CHECK(ed.circ().comps[2].pos == (Vec2i{10, 10}), "position restored");
    CHECK(ed.circ().wires.size() == 3, "original wires restored ({} wires)", ed.circ().wires.size());
    CHECK(and_works(ed.proj), "works after undo");
    CHECK(ed.redo(), "redo");
    CHECK(ed.circ().comps[2].pos == (Vec2i{10, 14}) && and_works(ed.proj), "redo re-applies the move");
}

static void test_move_preview() {
    Editor ed;
    build_and(ed);
    ed.mouse_move(at(8, 10));
    ed.mouse_down(at(8, 10), false, false, false);
    ed.mouse_move(at(8, 13));
    const auto* pv = ed.preview();
    CHECK(pv != nullptr, "dragging shows a live preview");
    if (pv) {
        CHECK(pv->circ.comps[2].pos == (Vec2i{10, 13}), "preview has the gate at its new spot");
        CHECK(pv->wire_src.size() == pv->circ.wires.size(), "every preview wire maps to a source");
        Project p = ed.proj;
        p.circuits[0] = pv->circ;
        CHECK(and_works(p), "the previewed circuit is connected");
    }
    CHECK(ed.circ().comps[2].pos == (Vec2i{10, 10}), "model untouched while dragging");
    ed.cancel();
    CHECK(!ed.preview() && ed.circ().comps[2].pos == (Vec2i{10, 10}), "cancel drops the preview");
}

static void test_rotate_keeps_wires() {
    Editor ed;
    build_and(ed);
    click(ed, at(8, 10));
    ed.rotate_selection();
    CHECK(ed.circ().comps[2].facing == 1, "rotated");
    CHECK(and_works(ed.proj), "rotated gate still wired");
    CHECK(all_orthogonal(ed.circ()), "orthogonal after rotate");
    ed.edit_props([](Component& k) { k.p.inputs = 3; }); // input pins shift
    Sim s(ed.proj);
    s.set(0, 1); s.set(1, 1);
    // third input floats -> AND gives E, so just check the original inputs are still attached
    CHECK(s.get(3).bit(0) != 0, "inputs still reach the gate after changing input count");
}

static void test_smart_route() {
    // pin -> output pin with an AND gate in the way: a straight wire would run into the
    // gate's output pin; the router must go around it.
    Editor ed;
    place(ed, CompType::PinIn, 0, 0);    // 0
    place(ed, CompType::PinOut, 30, 0);  // 1
    place(ed, CompType::And, 15, 0);     // 2: body x 11..15, output pin at (15,0)
    ed.select_tool(Tool::Wire);
    drag(ed, at(0, 0), at(30, 0));
    CHECK(wires_avoid_bodies(ed.proj, ed.circ()), "route goes around the gate");
    Sim s(ed.proj);
    s.set(0, 1);
    CHECK(s.get(1) == Value::known(1, 1), "output follows input (not shorted to the gate), got {}", format_value(s.get(1)));
    s.set(0, 0);
    CHECK(s.get(1) == Value::known(0, 1), "output follows input (0)");
    // Alt = plain L-shaped wire
    Editor e2;
    e2.select_tool(Tool::Wire);
    e2.force_simple = true;
    drag(e2, at(0, 0), at(5, 3));
    CHECK(e2.circ().wires.size() == 2, "forced L route");
}

static void test_l_wire_and_normalize() {
    Editor ed;
    ed.select_tool(Tool::Wire);
    drag(ed, at(0, 0), at(5, 3)); // horizontal first: (0,0)-(5,0), (5,0)-(5,3)
    CHECK(ed.circ().wires.size() == 2, "L wire has 2 segments, got {}", ed.circ().wires.size());
    CHECK(ed.circ().wires[0] == Wire::make({0, 0}, {5, 0}) || ed.circ().wires[1] == Wire::make({0, 0}, {5, 0}), "horizontal leg");
    drag(ed, at(3, 0), at(9, 0)); // overlaps the first leg -> merged into (0,0)-(9,0)
    bool merged = std::ranges::any_of(ed.circ().wires, [](const Wire& w) { return w == Wire::make({0, 0}, {9, 0}); });
    CHECK(merged, "overlapping collinear wires merge");
    CHECK(ed.circ().wires.size() == 2, "{} wires after merge", ed.circ().wires.size());
}

static void test_select_copy_paste_delete() {
    Editor ed;
    build_and(ed);
    // marquee everything
    ed.mouse_move(at(-10, -10));
    ed.mouse_down(at(-10, -10), false, false, false);
    ed.mouse_move(at(30, 30));
    ed.mouse_up(at(30, 30));
    CHECK(ed.sel.comps.size() == 4 && ed.sel.wires.size() == 3, "marquee selected {} comps {} wires", ed.sel.comps.size(), ed.sel.wires.size());
    auto text = ed.copy_text();
    CHECK(!text.empty(), "copy produced text");
    ed.paste_text(text, Vec2i{0, 30});
    CHECK(ed.circ().comps.size() == 8 && ed.circ().wires.size() == 6, "paste doubled: {} comps {} wires", ed.circ().comps.size(), ed.circ().wires.size());
    CHECK(ed.sel.comps.size() == 4, "pasted items selected");
    // the pasted copy is an independent working AND gate (pins 4,5 -> out 7)
    {
        Sim s(ed.proj);
        s.set(4, 1); s.set(5, 1);
        CHECK(s.get(7) == Value::known(1, 1), "pasted AND works");
        s.set(5, 0);
        CHECK(s.get(7) == Value::known(0, 1), "pasted AND works (0)");
    }
    ed.delete_selection();
    CHECK(ed.circ().comps.size() == 4 && ed.circ().wires.size() == 3, "delete removed the pasted copy");
    CHECK(and_works(ed.proj), "original still works");
    ed.select_all();
    ed.delete_selection();
    CHECK(ed.circ().comps.empty() && ed.circ().wires.empty(), "everything deleted");
    ed.undo();
    CHECK(ed.circ().comps.size() == 4, "undo delete");
}

static void test_rotate_and_props() {
    Editor ed;
    place(ed, CompType::And, 0, 0);
    click(ed, at(-2, 0));
    CHECK(ed.sel.comps.size() == 1, "clicked gate selected");
    ed.rotate_selection();
    CHECK(ed.circ().comps[0].facing == 1, "rotated to south");
    ed.edit_props([](Component& k) { k.p.inputs = 5; k.p.width = 8; });
    auto L = layout_of(ed.circ().comps[0], &ed.proj);
    CHECK(L.ports.size() == 6 && L.ports[0].width == 8, "props applied: {} ports", L.ports.size());
    ed.undo();
    CHECK(ed.circ().comps[0].p.inputs == 2, "undo props");
}

static void test_subcircuit_editing() {
    Editor ed;
    build_and(ed);
    ed.proj.circuits[0].name = "andgate";
    ed.add_circuit("top");
    CHECK(ed.view == 1, "new circuit is viewed");
    ed.begin_place(CompType::SubCircuit, "andgate");
    click(ed, at(10, 10));
    ed.select_tool(Tool::Select);
    CHECK(ed.circ().comps.size() == 1, "subcircuit placed");
    auto L = layout_of(ed.circ().comps[0], &ed.proj);
    CHECK(L.ports.size() == 3, "instance has 3 ports, got {}", L.ports.size());
    CHECK(ed.rename_circuit(0, "and2"), "rename");
    CHECK(ed.circ().comps[0].p.sub == "and2", "instances follow rename");
    CHECK(!ed.delete_circuit(0), "cannot delete a circuit in use");
    // per-circuit undo snapshots + full snapshots for structural edits
    ed.undo(); // rename
    CHECK(ed.proj.circuits[0].name == "andgate" && ed.proj.circuits[1].comps[0].p.sub == "andgate", "undo rename (full snapshot)");
    ed.undo(); // placement in "top"
    CHECK(ed.proj.circuits[1].comps.empty() && ed.proj.circuits[0].comps.size() == 4, "undo placement only touches that circuit");
    ed.undo(); // add circuit
    CHECK(ed.proj.circuits.size() == 1, "undo add circuit");
    ed.redo(); ed.redo(); ed.redo();
    CHECK(ed.proj.circuits.size() == 2 && ed.proj.circuits[0].name == "and2" && ed.proj.circuits[1].comps.size() == 1, "redo all");
}

// Circuit names in list order, joined with commas.
static std::string circuit_order(const Project& p) {
    std::string s;
    for (auto& c : p.circuits) s += (s.empty() ? "" : ",") + c.name;
    return s;
}

static void test_move_circuit() {
    Editor ed;
    ed.proj.circuits[0].name = "a";
    ed.add_circuit("b");
    ed.add_circuit("c");
    ed.proj.main = 0;
    ed.set_view(0, {7}); // a non-empty path, to see that a move keeps it
    CHECK(circuit_order(ed.proj) == "a,b,c", "starting order, got {}", circuit_order(ed.proj));

    // refusals: nothing moves and no undo step is created
    CHECK(!ed.move_circuit(0, -1), "first circuit cannot go up");
    CHECK(circuit_order(ed.proj) == "a,b,c", "order kept after refused up, got {}", circuit_order(ed.proj));
    CHECK(!ed.move_circuit(2, +1), "last circuit cannot go down");
    CHECK(circuit_order(ed.proj) == "a,b,c", "order kept after refused down, got {}", circuit_order(ed.proj));
    CHECK(!ed.move_circuit(0, 2), "delta other than -1/+1 is refused");
    CHECK(circuit_order(ed.proj) == "a,b,c", "order kept after refused delta, got {}", circuit_order(ed.proj));
    CHECK(!ed.move_circuit(0, 0) && !ed.move_circuit(-1, +1) && !ed.move_circuit(3, -1), "zero delta and bad source refused");
    CHECK(circuit_order(ed.proj) == "a,b,c" && ed.proj.main == 0 && ed.view == 0, "refusals leave main and view alone");

    CHECK(ed.move_circuit(0, +1), "move a down");
    CHECK(circuit_order(ed.proj) == "b,a,c", "order is b,a,c, got {}", circuit_order(ed.proj));
    CHECK(ed.proj.circuits[ed.proj.main].name == "a", "main is still a, got {}", ed.proj.circuits[ed.proj.main].name);
    CHECK(ed.circ().name == "a", "viewed circuit is still a, got {}", ed.circ().name);
    CHECK(ed.view_path == std::vector<u32>{7}, "navigation path kept");

    CHECK(ed.undo(), "undo the move");
    CHECK(circuit_order(ed.proj) == "a,b,c", "undo restores the order, got {}", circuit_order(ed.proj));
    CHECK(ed.proj.main == 0 && ed.proj.circuits[ed.proj.main].name == "a", "undo restores main");
    // the refused calls pushed nothing: the next undo steps are the two add_circuit calls
    CHECK(ed.undo() && ed.undo() && ed.proj.circuits.size() == 1 && !ed.undo(), "refused moves left no undo step");

    // moving the neighbour of main/view: both still follow their circuit
    Editor e2;
    e2.proj.circuits[0].name = "a";
    e2.add_circuit("b");
    e2.add_circuit("c");
    e2.proj.main = 1;
    e2.set_view(1);
    CHECK(e2.move_circuit(2, -1), "move c up");
    CHECK(circuit_order(e2.proj) == "a,c,b", "order is a,c,b, got {}", circuit_order(e2.proj));
    CHECK(e2.proj.circuits[e2.proj.main].name == "b" && e2.circ().name == "b", "main and view follow b");

    // sub-circuit instances point at circuits by name, so a move leaves them alone
    Editor e3;
    build_and(e3);
    e3.proj.circuits[0].name = "andgate";
    e3.add_circuit("top");
    e3.begin_place(CompType::SubCircuit, "andgate");
    click(e3, at(10, 10));
    e3.select_tool(Tool::Select);
    CHECK(e3.move_circuit(1, -1), "move top above andgate");
    CHECK(circuit_order(e3.proj) == "top,andgate", "order is top,andgate, got {}", circuit_order(e3.proj));
    int top = e3.proj.find("top");
    CHECK(top == 0 && e3.proj.circuits[top].comps.size() == 1 && e3.proj.circuits[top].comps[0].p.sub == "andgate",
          "instance still points at andgate");
    CHECK(layout_of(e3.proj.circuits[top].comps[0], &e3.proj).ports.size() == 3, "instance still resolves its 3 ports");
}

static int wire_length(const Circuit& c) {
    int n = 0;
    for (auto& w : c.wires) n += (w.b.x - w.a.x) + (w.b.y - w.a.y);
    return n;
}

static void test_tidy() {
    // AND circuit wired with silly detours and a stray overlap, plus a fan-out net
    Editor ed;
    place(ed, CompType::PinIn, 0, 9);    // 0
    place(ed, CompType::PinIn, 0, 11);   // 1
    place(ed, CompType::And, 10, 10);    // 2
    place(ed, CompType::PinOut, 16, 10); // 3
    place(ed, CompType::LED, 16, 20);    // 4: also driven by the AND
    auto& w = ed.circ().wires;
    auto add = [&](int x0, int y0, int x1, int y1) { w.push_back(Wire::make({x0, y0}, {x1, y1})); };
    add(0, 9, 0, 2); add(0, 2, 3, 2); add(3, 2, 3, 9); add(3, 9, 6, 9);           // detour up
    add(0, 11, 0, 25); add(0, 25, 4, 25); add(4, 25, 4, 11); add(4, 11, 6, 11);  // detour down (crosses nothing)
    add(10, 10, 12, 10); add(12, 10, 12, 30); add(12, 30, 16, 30); add(16, 30, 16, 20); // output to LED, long way
    add(12, 10, 16, 10);
    ed.touch();
    CHECK(and_works(ed.proj), "messy circuit works before tidy");
    const int before = wire_length(ed.circ());
    ed.sel.clear();
    const int nets = ed.tidy_wires();
    CHECK(nets == 3, "tidied {} nets ({})", nets, ed.status);
    CHECK(and_works(ed.proj), "still works after tidy");
    CHECK(wire_length(ed.circ()) < before, "shorter: {} -> {}", before, wire_length(ed.circ()));
    CHECK(all_orthogonal(ed.circ()) && wires_avoid_bodies(ed.proj, ed.circ()), "clean geometry");
    {
        Sim s(ed.proj);
        s.set(0, 1); s.set(1, 1);
        CHECK(s.get(4) == Value::known(1, 1), "fan-out branch to the LED kept");
    }
    ed.undo();
    CHECK(wire_length(ed.circ()) == before, "tidy is one undo step");

    // selection scope: only the selected net changes
    click(ed, at(-1, 9)); // select pin A -> its net only
    ed.tidy_wires();
    bool b_detour_kept = std::ranges::any_of(ed.circ().wires, [](const Wire& x) { return x == Wire::make({0, 25}, {4, 25}); });
    CHECK(b_detour_kept, "unselected nets untouched");
    CHECK(and_works(ed.proj), "works after scoped tidy");
}

// Every output-like port value, keyed by component uid (positions change, uids don't).
static std::map<std::pair<u32, u32>, Value> snapshot_values(const Project& p) {
    auto nl = compile(p, 1);
    Engine eng;
    eng.load(nl);
    eng.settle();
    std::map<std::pair<u32, u32>, Value> out;
    const Circuit& c = p.circuits[p.main];
    for (u32 k = 0; k < c.comps.size(); ++k) {
        Layout L = layout_of(c.comps[k], &p);
        for (u32 q = 0; q < L.ports.size(); ++q) out[{c.comps[k].uid, q}] = eng.port_value(nl->instances[0].comp_port[k] + q);
    }
    return out;
}

static bool bodies_disjoint(const Project& p, const Circuit& c) {
    std::vector<Rect> r;
    // tunnels are attached to pins on purpose, so they touch their part
    for (auto& k : c.comps) if (k.type != CompType::Text && k.type != CompType::Tunnel) r.push_back(world_rect(k, layout_of(k, &p).body));
    for (std::size_t i = 0; i < r.size(); ++i)
        for (std::size_t j = i + 1; j < r.size(); ++j)
            if (r[i].overlaps(r[j])) return false;
    return true;
}

static void test_arrange_file(const char* path) {
    auto p = load_file(path);
    CHECK(bool(p), "load {}", path);
    if (!p) return;
    Editor ed;
    ed.set_project(*p, path);
    ed.set_view(ed.proj.main);
    auto before = snapshot_values(ed.proj);
    int n = ed.arrange();
    CHECK(n > 0, "arranged ({})", ed.status);
    CHECK(ed.status.find("tunnels") == std::string::npos, "{}: all nets routed ({})", path, ed.status);
    auto nl = compile(ed.proj, 2);
    CHECK(nl->errors.empty(), "{}: no compile errors after arrange ({})", path, nl->errors.empty() ? "" : nl->errors[0].msg);
    CHECK(snapshot_values(ed.proj) == before, "{}: every port value unchanged", path);
    CHECK(bodies_disjoint(ed.proj, ed.circ()), "{}: no overlapping parts", path);
    CHECK(all_orthogonal(ed.circ()) && wires_avoid_bodies(ed.proj, ed.circ()), "{}: clean wires", path);
}

static void test_arrange() {
    test_arrange_file("examples/demo.vsim");
    test_arrange_file("examples/adder4.vsim");
    // flow order on the half adder: inputs left of gates left of outputs
    auto p = load_file("examples/demo.vsim");
    Editor e2;
    e2.set_project(*p, "");
    e2.arrange();
    auto x_of = [&](std::string_view label) {
        for (auto& k : e2.circ().comps) if (k.p.label == label) return k.pos.x;
        return -1;
    };
    CHECK(x_of("A") < x_of("Sum") && x_of("B") < x_of("Carry"), "inputs left of outputs");
    e2.undo();
    CHECK(e2.circ().comps == p->circuits[0].comps, "arrange is one undo step");
}


static Vec2d mid2(Editor& ed, u32 i) {
    const Rect r = ed.bounds()[i];
    return {(r.min.x + r.max.x) / 2.0, (r.min.y + r.max.y) / 2.0};
}

static void test_canvas_pointer() {
    // loose drops: with an 11 px pick radius at low zoom, presses and drops near a pin snap to it
    Editor ed;
    place(ed, CompType::PinIn, 0, 9);
    place(ed, CompType::PinIn, 0, 11);
    place(ed, CompType::And, 10, 10);
    place(ed, CompType::PinOut, 16, 10);
    CHECK(ed.open_ports().size() == 6, "unwired circuit has 6 free pins ({})", ed.open_ports().size());
    ed.pick_radius = 0.8;
    drag(ed, at(0.5, 9.4), at(6.6, 8.6));
    drag(ed, at(0.4, 11.5), at(5.5, 11.3)); // just outside the pin body: generous radius
    drag(ed, at(10.6, 10.3), at(15.4, 9.5));
    CHECK(and_works(ed.proj), "snapped wires connect ({} wires)", ed.circ().wires.size());
    CHECK(ed.circ().comps[1].pos == (Vec2i{0, 11}), "loose presses drew wires, nothing moved");
    CHECK(ed.open_ports().empty(), "no free pins left ({})", ed.open_ports().size());
    CHECK(ed.dangling_ends().empty(), "no dangling wire ends");
    ed.pick_radius = 0.45;

    // a plain click on a 1-bit input toggles it; a drag moves it instead
    const Rect r = ed.bounds()[0];
    const Vec2d mid{(r.min.x + r.max.x) / 2.0, (r.min.y + r.max.y) / 2.0};
    CHECK(!ed.nearest_connection(mid), "input body centre is not on a pin");
    ed.events.clear();
    click(ed, mid);
    CHECK(ed.circ().comps[0].p.value == 1, "click toggled the input");
    CHECK(ed.events.size() == 1 && ed.events[0].kind == EditorEvent::Poke && ed.events[0].value == 1, "poke event sent");
    CHECK(ed.sel.comps.size() == 1 && ed.sel.comps[0] == 0, "clicked input is selected");
    click(ed, mid, true);
    CHECK(ed.circ().comps[0].p.value == 1, "shift-click does not toggle");
    ed.sel.clear();
    ed.events.clear();
    drag(ed, mid, {mid.x, mid.y - 3});
    CHECK(ed.circ().comps[0].p.value == 1 && ed.events.empty(), "dragging an input does not toggle it");
    CHECK(ed.circ().comps[0].pos == (Vec2i{0, 6}), "dragging moved it");
    CHECK(and_works(ed.proj), "wires followed the moved input");

    // zoomed out the pick radius grows, but presses on a part's body still act on the part
    ed.pick_radius = 1.6;
    ed.events.clear();
    click(ed, mid2(ed, 0));
    CHECK(ed.circ().comps[0].p.value == 0 && ed.events.size() == 1, "zoomed out: click on input body toggles it");
    const Vec2i gate = ed.circ().comps[2].pos;
    drag(ed, mid2(ed, 2), {mid2(ed, 2).x, mid2(ed, 2).y + 2});
    CHECK((ed.circ().comps[2].pos == gate + Vec2i{0, 2}), "zoomed out: dragging a gate body moves it");
    CHECK(and_works(ed.proj), "still connected after the move");
    ed.pick_radius = 0.45;

    // dragging from the middle of an unselected wire branches off it; a click selects it
    const std::size_t nw = ed.circ().wires.size();
    ed.sel.clear();
    click(ed, at(13, 10));
    CHECK(ed.sel.wires.size() == 1 && ed.sel.comps.empty() && ed.circ().wires.size() == nw, "click on a wire selects it");
    ed.sel.clear();
    drag(ed, at(13.1, 10.1), at(13, 14));
    CHECK(ed.circ().wires.size() > nw, "drag from a wire body drew a branch ({} -> {} wires)", nw, ed.circ().wires.size());
    const auto& dg = ed.dangling_ends();
    CHECK(dg.size() == 1 && dg[0] == (Vec2i{13, 14}), "the branch's free end is reported as dangling");
    place(ed, CompType::LED, 13, 14);
    CHECK(ed.dangling_ends().empty(), "an LED on the end connects it");
    Sim s(ed.proj);
    s.set(0, 1);
    s.set(1, 1);
    CHECK(s.get(4).v == 1, "branch carries the AND output to the LED");
}

int main() {
    struct T { const char* name; void (*fn)(); };
    T tests[] = {{"build circuit by mouse", test_build_by_mouse}, {"move + undo/redo (wires follow)", test_move_undo_redo},
                 {"live move preview", test_move_preview}, {"rotate/props keep wires", test_rotate_keeps_wires},
                 {"smart routing", test_smart_route}, {"tidy wires", test_tidy}, {"auto-arrange", test_arrange},
                 {"L-wires + merge", test_l_wire_and_normalize}, {"select/copy/paste/delete", test_select_copy_paste_delete},
                 {"rotate + properties", test_rotate_and_props}, {"subcircuit editing", test_subcircuit_editing},
                 {"move circuit", test_move_circuit},
                 {"canvas pointer (snap, click-toggle, branch)", test_canvas_pointer}};
    for (auto& t : tests) {
        int before = g_fail;
        t.fn();
        std::println("{} {}", g_fail == before ? "ok  " : "FAIL", t.name);
    }
    std::println("\n{} checks passed, {} failed", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
