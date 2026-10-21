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

static void test_move_undo_redo() {
    Editor ed;
    build_and(ed);
    // drag the AND gate's body down by 4: wires no longer reach it
    drag(ed, at(8, 10), at(8, 14));
    CHECK(ed.circ().comps[2].pos == (Vec2i{10, 14}), "moved to ({}, {})", ed.circ().comps[2].pos.x, ed.circ().comps[2].pos.y);
    CHECK(!and_works(ed.proj), "disconnected after move");
    CHECK(ed.undo(), "undo");
    CHECK(ed.circ().comps[2].pos == (Vec2i{10, 10}), "position restored");
    CHECK(and_works(ed.proj), "works again after undo");
    CHECK(ed.redo(), "redo");
    CHECK(ed.circ().comps[2].pos == (Vec2i{10, 14}), "redo re-applies the move");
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

int main() {
    struct T { const char* name; void (*fn)(); };
    T tests[] = {{"build circuit by mouse", test_build_by_mouse}, {"move + undo/redo", test_move_undo_redo},
                 {"L-wires + merge", test_l_wire_and_normalize}, {"select/copy/paste/delete", test_select_copy_paste_delete},
                 {"rotate + properties", test_rotate_and_props}, {"subcircuit editing", test_subcircuit_editing}};
    for (auto& t : tests) {
        int before = g_fail;
        t.fn();
        std::println("{} {}", g_fail == before ? "ok  " : "FAIL", t.name);
    }
    std::println("\n{} checks passed, {} failed", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
