// Headless engine tests. Circuits are built programmatically; most nets are
// connected with tunnels placed on port positions so the tests don't depend on
// wire routing (wire connectivity has its own test).
import std;
import vs.model;
import vs.sim;
import vs.io;

using namespace vs;

static int g_fail = 0, g_pass = 0;
#define CHECK(cond, ...)                                                                       \
    do {                                                                                       \
        if (cond) ++g_pass;                                                                    \
        else { ++g_fail; std::println("  FAIL {}:{}: {} {}", __FILE__, __LINE__, #cond, std::format(__VA_ARGS__)); } \
    } while (0)

struct TB {
    Project proj;
    std::shared_ptr<Netlist> nl;
    Engine eng;
    int cur = 0;
    int next_x = 0;

    TB() { proj.circuits.push_back({.name = "main"}); }
    Circuit& c() { return proj.circuits[cur]; }

    u32 add(CompType t, std::function<void(Component&)> f = {}) {
        Component k = make_component(t);
        k.pos = {next_x, 0};
        next_x += 40;
        if (f) f(k);
        c().add(k);
        return u32(c().comps.size() - 1);
    }
    void tunnel(u32 k, int port, std::string name) {
        Component comp = c().comps[k];
        Layout L = layout_of(comp, &proj);
        Component t = make_component(CompType::Tunnel);
        t.pos = to_world(comp, L.ports[port].off);
        t.p.label = std::move(name);
        u8 w = L.ports[port].width;
        t.p.width = w ? w : 1;
        c().add(t);
    }
    // pin helpers
    u32 in(std::string net, int w = 1) { u32 k = add(CompType::PinIn, [&](Component& x) { x.p.width = u8(w); x.p.label = net; }); tunnel(k, 0, net); return k; }
    u32 out(std::string net, int w = 1) { u32 k = add(CompType::PinOut, [&](Component& x) { x.p.width = u8(w); x.p.label = net; }); tunnel(k, 0, net); return k; }
    u32 gate(CompType t, std::vector<std::string> nets, int w = 1) {
        u32 k = add(t, [&](Component& x) { x.p.width = u8(w); x.p.inputs = u8(std::max<std::size_t>(2, nets.size() - 1)); });
        for (std::size_t i = 0; i < nets.size(); ++i) if (!nets[i].empty()) tunnel(k, int(i), nets[i]);
        return k;
    }

    void build(bool roundtrip = false) {
        if (roundtrip) {
            auto text = save_project(proj);
            auto p = load_project(text);
            if (!p) { std::println("  roundtrip load failed: {}", p.error()); std::exit(1); }
            if (save_project(*p) != text) { ++g_fail; std::println("  FAIL roundtrip text differs"); }
            proj = std::move(*p);
        }
        nl = compile(proj, 1);
        for (auto& e : nl->errors) std::println("  compile error: {}", e.msg);
        eng.load(nl);
        eng.settle();
    }
    const Instance& top() const { return nl->instances[0]; }
    void set(u32 k, u64 v) {
        int w = proj.circuits[proj.main].comps[k].p.width;
        eng.poke(u32(top().comp_sim[k]), Value::known(v, w));
        eng.settle();
    }
    Value get(u32 k, int port = 0) { return eng.port_value(top().comp_port[k] + port); }
    void tick(int n = 1) { for (int i = 0; i < n; ++i) { eng.tick(); eng.settle(); } }
};

static void test_gates(bool rt) {
    TB t;
    u32 a = t.in("a"), b = t.in("b");
    u32 oand = t.out("and"), oor = t.out("or"), oxor = t.out("xor"), onand = t.out("nand"), onot = t.out("not");
    t.gate(CompType::And, {"and", "a", "b"});
    t.gate(CompType::Or, {"or", "a", "b"});
    t.gate(CompType::Xor, {"xor", "a", "b"});
    t.gate(CompType::Nand, {"nand", "a", "b"});
    t.gate(CompType::Not, {"not", "a"});
    t.build(rt);
    for (int x = 0; x < 2; ++x)
        for (int y = 0; y < 2; ++y) {
            t.set(a, x); t.set(b, y);
            CHECK(t.get(oand) == Value::known(x & y, 1), "and {} {}", x, y);
            CHECK(t.get(oor) == Value::known(x | y, 1), "or");
            CHECK(t.get(oxor) == Value::known(x ^ y, 1), "xor");
            CHECK(t.get(onand) == Value::known(!(x & y), 1), "nand");
            CHECK(t.get(onot) == Value::known(!x, 1), "not");
        }
}

static void test_parity(bool rt) {
    // full truth table, three 1-bit inputs
    {
        TB t;
        u32 a = t.in("a"), b = t.in("b"), c = t.in("c");
        u32 oodd = t.out("odd"), oeven = t.out("even");
        t.gate(CompType::OddParity, {"odd", "a", "b", "c"});
        t.gate(CompType::EvenParity, {"even", "a", "b", "c"});
        t.build(rt);
        for (int v = 0; v < 8; ++v) {
            t.set(a, v & 1); t.set(b, (v >> 1) & 1); t.set(c, v >> 2);
            const int ones = std::popcount(unsigned(v));
            CHECK(t.get(oodd) == Value::known(ones == 1 || ones == 3, 1), "odd parity of {:03b}", v);
            CHECK(t.get(oeven) == Value::known(ones == 0 || ones == 2, 1), "even parity of {:03b}", v);
        }
    }
    // buses are evaluated bit by bit
    {
        TB t;
        u32 a = t.in("a", 4), b = t.in("b", 4);
        u32 oodd = t.out("odd", 4), oeven = t.out("even", 4);
        t.gate(CompType::OddParity, {"odd", "a", "b"}, 4);
        t.gate(CompType::EvenParity, {"even", "a", "b"}, 4);
        t.build(rt);
        t.set(a, 0b1100); t.set(b, 0b1010);
        CHECK(t.get(oodd) == Value::known(0b0110, 4), "odd parity bus, got {}", format_value(t.get(oodd)));
        CHECK(t.get(oeven) == Value::known(0b1001, 4), "even parity bus, got {}", format_value(t.get(oeven)));
    }
    // a floating input makes the output an error, as in XOR
    {
        TB t;
        u32 a = t.in("a");
        u32 oodd = t.out("odd"), oeven = t.out("even");
        t.gate(CompType::OddParity, {"odd", "a", ""});
        t.gate(CompType::EvenParity, {"even", "a", ""});
        t.build(rt);
        t.set(a, 1);
        CHECK(t.get(oodd).x == 1, "odd parity with a floating input");
        CHECK(t.get(oeven).x == 1, "even parity with a floating input");
    }
}

// Both parity types keep their type and every property through the .vsim text format.
static void test_parity_file_roundtrip() {
    Project proj;
    proj.circuits.push_back({.name = "main"});
    for (CompType type : {CompType::OddParity, CompType::EvenParity}) {
        Component k = make_component(type);
        k.pos = {type == CompType::OddParity ? 10 : 30, 20};
        k.facing = 1;
        k.p.width = 4;
        k.p.inputs = 5;
        k.p.negate = 0b10010;
        k.p.label = type == CompType::OddParity ? "odd gate" : "even gate";
        proj.circuits[0].add(k);
    }
    const std::string text = save_project(proj);
    auto loaded = load_project(text);
    CHECK(loaded.has_value(), "load failed: {}", loaded ? "" : loaded.error());
    if (!loaded) return;
    CHECK(loaded->circuits.size() == 1 && loaded->circuits[0].comps.size() == 2, "two components read back");
    if (loaded->circuits.size() != 1 || loaded->circuits[0].comps.size() != 2) return;
    for (int i = 0; i < 2; ++i) {
        const Component& was = proj.circuits[0].comps[i];
        const Component& now = loaded->circuits[0].comps[i];
        CHECK(now.type == was.type, "type of component {}", i);
        CHECK(now.pos == was.pos && now.facing == was.facing, "position and facing of component {}", i);
        CHECK(now.p == was.p, "properties of component {}", i);
    }
    CHECK(save_project(*loaded) == text, "second save differs");
}

static void test_ripple_adder(bool rt) {
    // 4-bit ripple-carry adder from gates; A and B are 4-bit pins split into bits.
    TB t;
    u32 a = t.in("A", 4), b = t.in("B", 4), s = t.out("S", 4), co = t.out("cout");
    auto split = [&](std::string bus) {
        u32 k = t.add(CompType::Splitter, [&](Component& x) { x.p.width = 4; x.p.inputs = 4; default_bitmap(x.p); });
        t.tunnel(k, 0, bus);
        for (int i = 0; i < 4; ++i) t.tunnel(k, 1 + i, std::format("{}{}", bus, i));
    };
    split("A"); split("B"); split("S");
    u32 gnd = t.add(CompType::Ground);
    t.tunnel(gnd, 0, "c0");
    for (int i = 0; i < 4; ++i) {
        auto A = std::format("A{}", i), B = std::format("B{}", i), S = std::format("S{}", i);
        auto ci = std::format("c{}", i), cn = i == 3 ? std::string("cout") : std::format("c{}", i + 1);
        t.gate(CompType::Xor, {"x" + A, A, B});
        t.gate(CompType::Xor, {S, "x" + A, ci});
        t.gate(CompType::And, {"g" + A, A, B});
        t.gate(CompType::And, {"p" + A, "x" + A, ci});
        t.gate(CompType::Or, {cn, "g" + A, "p" + A});
    }
    t.build(rt);
    int bad = 0;
    for (int x = 0; x < 16; ++x)
        for (int y = 0; y < 16; ++y) {
            t.set(a, x); t.set(b, y);
            if (t.get(s) != Value::known((x + y) & 15, 4) || t.get(co) != Value::known((x + y) >> 4, 1)) ++bad;
        }
    CHECK(bad == 0, "{} wrong sums", bad);
}

static void test_arith(bool rt) {
    TB t;
    u32 a = t.in("a", 8), b = t.in("b", 8);
    u32 sum = t.out("sum", 8), carry = t.out("carry"), prod = t.out("prod", 8), hi = t.out("hi", 8);
    u32 gt = t.out("gt"), eq = t.out("eq"), lt = t.out("lt");
    t.gate(CompType::Adder, {"sum", "a", "b", "", "carry"}, 8);
    t.gate(CompType::Multiplier, {"prod", "a", "b", "", "hi"}, 8);
    u32 cmp = t.add(CompType::Comparator, [](Component& x) { x.p.width = 8; });
    t.tunnel(cmp, 0, "gt"); t.tunnel(cmp, 1, "eq"); t.tunnel(cmp, 2, "lt"); t.tunnel(cmp, 3, "a"); t.tunnel(cmp, 4, "b");
    t.build(rt);
    int bad = 0;
    for (int x = 0; x < 256; x += 7)
        for (int y = 0; y < 256; y += 5) {
            t.set(a, x); t.set(b, y);
            bad += t.get(sum) != Value::known((x + y) & 255, 8);
            bad += t.get(carry) != Value::known((x + y) >> 8, 1);
            bad += t.get(prod) != Value::known((x * y) & 255, 8);
            bad += t.get(hi) != Value::known((x * y) >> 8, 8);
            bad += t.get(gt) != Value::known(x > y, 1) || t.get(eq) != Value::known(x == y, 1) || t.get(lt) != Value::known(x < y, 1);
        }
    CHECK(bad == 0, "{} wrong arithmetic results", bad);
}

static void test_dff_shift(bool rt) {
    TB t;
    u32 d = t.in("d");
    u32 clk = t.add(CompType::Clock);
    t.tunnel(clk, 0, "clk");
    std::vector<u32> q;
    std::string prev = "d";
    for (int i = 0; i < 4; ++i) {
        u32 ff = t.add(CompType::DFF);
        auto qn = std::format("q{}", i);
        t.tunnel(ff, 0, prev); t.tunnel(ff, 1, "clk"); t.tunnel(ff, 2, qn);
        q.push_back(t.out(qn));
        prev = qn;
    }
    t.build(rt);
    // clock starts low; each 2 ticks = one rising edge
    const int pattern[] = {1, 0, 1, 1, 0, 0};
    std::vector<int> fed;
    for (int bit : pattern) {
        t.set(d, bit);
        t.tick(2);
        fed.push_back(bit);
    }
    // after 6 edges: q0 = last fed, q3 = fed[2]
    for (int i = 0; i < 4; ++i)
        CHECK(t.get(q[i]) == Value::known(fed[fed.size() - 1 - i], 1), "q{} = {}", i, format_value(t.get(q[i])));
}

static void test_counter_register_ram(bool rt) {
    TB t;
    u32 clk = t.in("clk");
    u32 ctr = t.add(CompType::Counter, [](Component& x) { x.p.width = 4; x.p.value = 9; });
    t.tunnel(ctr, 3, "clk"); t.tunnel(ctr, 4, "count");
    u32 cnt = t.out("count", 4);

    u32 addr = t.in("addr", 4), din = t.in("din", 8), str = t.in("str");
    u32 ram = t.add(CompType::RAM, [](Component& x) { x.p.width = 8; x.p.sel = 4; });
    t.tunnel(ram, 0, "addr"); t.tunnel(ram, 1, "din"); t.tunnel(ram, 2, "str"); t.tunnel(ram, 4, "clk"); t.tunnel(ram, 5, "dout");
    u32 dout = t.out("dout", 8);
    t.build(rt);

    auto pulse = [&] { t.set(clk, 1); t.set(clk, 0); };
    for (int i = 0; i < 12; ++i) pulse();
    CHECK(t.get(cnt) == Value::known(12 % 10, 4), "counter wraps at max: {}", format_value(t.get(cnt)));

    t.set(str, 1);
    for (int i = 0; i < 16; ++i) { t.set(addr, i); t.set(din, i * 13 + 1); pulse(); }
    t.set(str, 0);
    int bad = 0;
    for (int i = 0; i < 16; ++i) { t.set(addr, i); bad += t.get(dout) != Value::known((i * 13 + 1) & 255, 8); }
    CHECK(bad == 0, "{} wrong RAM reads", bad);
}

static void test_tristate(bool rt) {
    TB t;
    u32 a = t.in("a"), b = t.in("b"), ea = t.in("ea"), eb = t.in("eb");
    t.gate(CompType::CtrlBuffer, {"bus", "a", "ea"});
    t.gate(CompType::CtrlBuffer, {"bus", "b", "eb"});
    u32 o = t.out("bus");
    t.build(rt);
    t.set(a, 1); t.set(b, 0);
    t.set(ea, 0); t.set(eb, 0);
    CHECK(t.get(o).bit(0) == 2, "both off -> Z, got {}", format_value(t.get(o)));
    t.set(ea, 1);
    CHECK(t.get(o) == Value::known(1, 1), "a drives");
    t.set(eb, 1);
    CHECK(t.get(o).bit(0) == 3, "conflict -> E, got {}", format_value(t.get(o)));
    t.set(b, 1);
    CHECK(t.get(o) == Value::known(1, 1), "agreeing drivers");

    // pull-down resolves Z to 0
    TB p;
    u32 en = p.in("en");
    u32 x = p.in("x");
    p.gate(CompType::CtrlBuffer, {"n", "x", "en"});
    u32 pr = p.add(CompType::PullResistor);
    p.tunnel(pr, 0, "n");
    u32 po = p.out("n");
    p.build(rt);
    p.set(x, 1); p.set(en, 0);
    CHECK(p.get(po) == Value::known(0, 1), "pull-down, got {}", format_value(p.get(po)));
    p.set(en, 1);
    CHECK(p.get(po) == Value::known(1, 1), "driven over pull");
}

static void test_oscillation() {
    // n = NAND(en, n): stable while en=0, oscillates once enabled.
    // (A bare NOT loop settles at E in 4-state logic, which is correct.)
    TB t;
    u32 en = t.in("en");
    t.gate(CompType::Nand, {"n", "en", "n"});
    t.build();
    CHECK(!t.eng.pending(), "stable while disabled");
    t.eng.poke(u32(t.top().comp_sim[en]), Value::known(1, 1));
    auto r = t.eng.settle(1000);
    CHECK(r.oscillating, "ring oscillator must be detected");
}

static void test_wires() {
    // Pin --wire--> T-junction --> two outputs; a crossing wire must NOT connect.
    TB t;
    auto& c = t.c();
    Component in = make_component(CompType::PinIn);  in.pos = {0, 0};  c.add(in);
    Component o1 = make_component(CompType::PinOut); o1.pos = {20, 0}; c.add(o1);
    Component o2 = make_component(CompType::PinOut); o2.pos = {10, 10}; c.add(o2);
    Component in2 = make_component(CompType::PinIn); in2.pos = {5, -5}; c.add(in2);
    Component o3 = make_component(CompType::PinOut); o3.pos = {5, 5}; c.add(o3);
    c.wires.push_back(Wire::make({0, 0}, {20, 0}));   // main line
    c.wires.push_back(Wire::make({10, 0}, {10, 10})); // T at (10,0): endpoint on the line
    c.wires.push_back(Wire::make({5, -5}, {5, 5}));   // crosses main line at (5,0) without an endpoint
    t.build(true);
    t.set(0, 1); t.set(3, 0);
    CHECK(t.get(1) == Value::known(1, 1), "straight wire");
    CHECK(t.get(2) == Value::known(1, 1), "T-junction connects");
    CHECK(t.get(4) == Value::known(0, 1), "crossing wire stays separate, got {}", format_value(t.get(4)));
    t.set(3, 1); t.set(0, 0);
    CHECK(t.get(4) == Value::known(1, 1), "crossing wire carries its own value");
    CHECK(t.get(1) == Value::known(0, 1), "main line unaffected");
}

static void test_subcircuit(bool rt) {
    // half adder subcircuit, two instances + OR = full adder
    TB t;
    t.proj.circuits.push_back({.name = "half"});
    t.cur = 1;
    {
        u32 a = t.add(CompType::PinIn, [](Component& x) { x.pos = {0, 0}; x.p.label = "a"; });
        u32 b = t.add(CompType::PinIn, [](Component& x) { x.pos = {0, 10}; x.p.label = "b"; });
        u32 s = t.add(CompType::PinOut, [](Component& x) { x.pos = {100, 0}; x.p.label = "s"; });
        u32 cy = t.add(CompType::PinOut, [](Component& x) { x.pos = {100, 10}; x.p.label = "c"; });
        t.tunnel(a, 0, "a"); t.tunnel(b, 0, "b"); t.tunnel(s, 0, "s"); t.tunnel(cy, 0, "c");
        t.gate(CompType::Xor, {"s", "a", "b"});
        t.gate(CompType::And, {"c", "a", "b"});
    }
    t.cur = 0;
    u32 a = t.in("a"), b = t.in("b"), ci = t.in("ci"), s = t.out("s"), co = t.out("co");
    auto half = [&](std::string x, std::string y, std::string so, std::string cyo) {
        u32 k = t.add(CompType::SubCircuit, [](Component& z) { z.p.sub = "half"; });
        t.tunnel(k, 0, x); t.tunnel(k, 1, y); t.tunnel(k, 2, so); t.tunnel(k, 3, cyo);
    };
    half("a", "b", "s1", "c1");
    half("s1", "ci", "s", "c2");
    t.gate(CompType::Or, {"co", "c1", "c2"});
    t.build(rt);
    CHECK(t.nl->instances.size() == 3, "3 instances, got {}", t.nl->instances.size());
    int bad = 0;
    for (int v = 0; v < 8; ++v) {
        t.set(a, v & 1); t.set(b, (v >> 1) & 1); t.set(ci, v >> 2);
        int sum = (v & 1) + ((v >> 1) & 1) + (v >> 2);
        bad += t.get(s) != Value::known(sum & 1, 1);
        bad += t.get(co) != Value::known(sum >> 1, 1);
    }
    CHECK(bad == 0, "{} wrong full-adder results", bad);
}

static void test_mux_shift_rom(bool rt) {
    TB t;
    u32 sel = t.in("sel", 2), x = t.in("x", 8);
    u32 mux = t.add(CompType::Mux, [](Component& k) { k.p.width = 8; k.p.sel = 2; });
    t.tunnel(mux, 0, "m"); t.tunnel(mux, 1, "sel");
    for (int i = 0; i < 4; ++i) {
        u32 cst = t.add(CompType::Constant, [&](Component& k) { k.p.width = 8; k.p.value = u64(10 * (i + 1)); });
        t.tunnel(cst, 0, std::format("k{}", i));
        t.tunnel(mux, 2 + i, std::format("k{}", i));
    }
    u32 m = t.out("m", 8);
    u32 sh = t.add(CompType::Shifter, [](Component& k) { k.p.width = 8; k.p.mode = 3; });
    t.tunnel(sh, 0, "rot"); t.tunnel(sh, 1, "x"); t.tunnel(sh, 2, "dist");
    u32 dist = t.in("dist", 3);
    u32 rot = t.out("rot", 8);
    u32 rom = t.add(CompType::ROM, [](Component& k) { k.p.width = 8; k.p.sel = 2; k.p.data = {7, 9, 11, 13}; });
    t.tunnel(rom, 0, "sel"); t.tunnel(rom, 1, "romd");
    u32 romd = t.out("romd", 8);
    t.build(rt);
    for (int s = 0; s < 4; ++s) {
        t.set(sel, s);
        CHECK(t.get(m) == Value::known(10 * (s + 1), 8), "mux sel {}", s);
        CHECK(t.get(romd) == Value::known(7 + 2 * s, 8), "rom addr {}", s);
    }
    t.set(x, 0x81); t.set(dist, 1);
    CHECK(t.get(rot) == Value::known(0x03, 8), "rotate left, got {}", format_value(t.get(rot)));
}

// One Bit Finder per mode, all fed by the same 8-bit input.
static void test_bit_finder(bool rt) {
    TB t;
    u32 x = t.in("x", 8);
    u32 idx[4], pres[4];
    for (int m = 0; m < 4; ++m) {
        u32 f = t.add(CompType::BitFinder, [&](Component& k) { k.p.width = 8; k.p.mode = u8(m); });
        t.tunnel(f, 0, std::format("i{}", m)); t.tunnel(f, 1, std::format("p{}", m)); t.tunnel(f, 2, "x");
        idx[m] = t.out(std::format("i{}", m), 3);
        pres[m] = t.out(std::format("p{}", m));
    }
    u32 floating = t.add(CompType::BitFinder, [](Component& k) { k.p.width = 8; });
    t.tunnel(floating, 0, "fi"); t.tunnel(floating, 1, "fp");
    u32 fi = t.out("fi", 3), fp = t.out("fp");
    t.build(rt);

    Layout L = layout_of(t.c().comps[floating], &t.proj);
    CHECK(L.ports.size() == 3 && L.ports[0].width == 3 && L.ports[1].width == 1, "index is 3 bits, present 1 bit, for width 8");
    CHECK(t.nl->errors.empty(), "{} compile errors", t.nl->errors.size());

    auto expect = [&](int m, u64 in, u64 index, u64 present) {
        t.set(x, in);
        CHECK(t.get(idx[m]) == Value::known(index, 3), "mode {} in {:#x}: index {}", m, in, format_value(t.get(idx[m])));
        CHECK(t.get(pres[m]) == Value::known(present, 1), "mode {} in {:#x}: present {}", m, in, format_value(t.get(pres[m])));
    };
    expect(0, 0b00101000, 3, 1); // lowest-order one
    expect(1, 0b00101000, 5, 1); // highest-order one
    expect(2, 0b00101000, 0, 1); // lowest-order zero
    expect(3, 0b00101000, 7, 1); // highest-order zero
    // searched bit absent
    expect(0, 0x00, 0, 0);
    expect(1, 0x00, 0, 0);
    expect(2, 0xff, 0, 0);
    expect(3, 0xff, 0, 0);
    // a floating input puts both outputs in error
    CHECK(t.get(fi).x == 0b111, "floating input: index {}", format_value(t.get(fi)));
    CHECK(t.get(fp).x == 1, "floating input: present {}", format_value(t.get(fp)));
}

// Random Generator: the sequence is recomputed here from the documented formula
// (48-bit LCG, output = state >> 12), so the engine is checked against the spec, not itself.
static void test_random_generator(bool rt) {
    constexpr u64 mul = 0x5DEECE66Dull, mask48 = (1ull << 48) - 1;
    auto next = [&](u64 s) { return (s * mul + 0xB) & mask48; };
    auto q_of = [](u64 s) { return (s >> 12) & 0xffffffffull; };
    const u64 s0 = (1 ^ mul) & mask48;

    TB t;
    u32 clk = t.in("clk"), en = t.in("en"), rst = t.in("rst");
    auto rng_cfg = [](Component& x) { x.p.width = 32; x.p.value = 1; };
    u32 r1 = t.add(CompType::RandomGenerator, rng_cfg);
    t.tunnel(r1, 0, "q1"); t.tunnel(r1, 1, "clk"); t.tunnel(r1, 2, "en"); t.tunnel(r1, 3, "rst");
    u32 r2 = t.add(CompType::RandomGenerator, rng_cfg); // same seed, enable and reset left floating
    t.tunnel(r2, 0, "q2"); t.tunnel(r2, 1, "clk");
    u32 q1 = t.out("q1", 32), q2 = t.out("q2", 32);
    t.build(rt);
    t.set(en, 1);

    auto pulse = [&] { t.set(clk, 1); t.set(clk, 0); };
    CHECK(t.get(q1) == Value::known(q_of(s0), 32), "before the first edge: {}", format_value(t.get(q1)));
    u64 s = s0;
    for (int i = 0; i < 3; ++i) {
        pulse();
        s = next(s);
        CHECK(t.get(q1) == Value::known(q_of(s), 32), "value {}: {}", i + 1, format_value(t.get(q1)));
        CHECK(t.get(q2) == t.get(q1), "same seed, same value {}: {}", i + 1, format_value(t.get(q2)));
    }
    CHECK(q_of(s) != q_of(s0), "sequence moved");

    // enable = 0 holds the value over a clock edge
    t.set(en, 0);
    pulse();
    CHECK(t.get(q1) == Value::known(q_of(s), 32), "enable 0 holds: {}", format_value(t.get(q1)));
    CHECK(t.get(q2) == Value::known(q_of(next(s)), 32), "floating enable advances: {}", format_value(t.get(q2)));
    t.set(en, 1);

    // asynchronous reset: back to the initial value with no clock edge
    t.set(rst, 1);
    CHECK(t.get(q1) == Value::known(q_of(s0), 32), "reset 1: {}", format_value(t.get(q1)));
    t.set(rst, 0);
    pulse();
    CHECK(t.get(q1) == Value::known(q_of(next(s0)), 32), "restarts after reset: {}", format_value(t.get(q1)));

    // the simulation Reset command (Engine::reset) also restores the initial value
    pulse();
    t.eng.reset();
    t.eng.settle();
    CHECK(t.get(q1) == Value::known(q_of(s0), 32), "engine reset: {}", format_value(t.get(q1)));
    CHECK(t.get(q2) == Value::known(q_of(s0), 32), "engine reset, second generator: {}", format_value(t.get(q2)));
}

int main() {
    struct T { const char* name; std::function<void(bool)> fn; };
    std::vector<T> tests = {
        {"gates", test_gates}, {"parity gates", test_parity}, {"ripple adder (splitters)", test_ripple_adder}, {"arithmetic", test_arith},
        {"dff shift chain", test_dff_shift}, {"counter/ram", test_counter_register_ram}, {"tri-state & pull", test_tristate},
        {"subcircuits", test_subcircuit}, {"mux/shift/rom", test_mux_shift_rom}, {"bit finder", test_bit_finder}, {"random generator", test_random_generator},
    };
    for (auto& t : tests)
        for (bool rt : {false, true}) {
            int before = g_fail;
            t.fn(rt);
            std::println("{} {}{}", g_fail == before ? "ok  " : "FAIL", t.name, rt ? " (after save/load)" : "");
        }
    { int before = g_fail; test_parity_file_roundtrip(); std::println("{} parity gates file round trip", g_fail == before ? "ok  " : "FAIL"); }
    { int before = g_fail; test_oscillation(); std::println("{} oscillation detection", g_fail == before ? "ok  " : "FAIL"); }
    { int before = g_fail; test_wires(); std::println("{} wire connectivity", g_fail == before ? "ok  " : "FAIL"); }
    std::println("\n{} checks passed, {} failed", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
