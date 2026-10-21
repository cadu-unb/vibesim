// Engine throughput benchmark: ~100k gates, clocked, measured in gate evals/sec.
import std;
import vs.model;
import vs.sim;
import vs.io;

using namespace vs;
using Clk = std::chrono::steady_clock;

// Places a component and wires its ports to named nets via tunnels.
struct Gen {
    Circuit c;
    int x = 0, y = 0;
    void place(CompType t, std::initializer_list<std::string_view> nets, std::function<void(Component&)> f = {}) {
        Component k = make_component(t);
        k.pos = {x, y};
        x += 12;
        if (x > 6000) { x = 0; y += 40; }
        if (f) f(k);
        Layout L = layout_of(k);
        int i = 0;
        for (auto n : nets) {
            if (!n.empty()) {
                Component tn = make_component(CompType::Tunnel);
                tn.pos = to_world(k, L.ports[i].off);
                tn.p.label = std::string(n);
                tn.p.width = L.ports[i].width ? L.ports[i].width : 1;
                c.add(tn);
            }
            ++i;
        }
        c.add(k);
    }
};

static double secs(Clk::time_point a, Clk::time_point b) { return std::chrono::duration<double>(b - a).count(); }

int main(int argc, char** argv) {
    int chains = 2000, len = 50; // 100k gates
    if (argc > 1) chains = std::atoi(argv[1]);
    Gen g;
    g.c.name = "bench";
    g.place(CompType::Clock, {"clk"});
    for (int k = 0; k < chains; ++k) {
        std::string prev = "clk";
        for (int i = 0; i < len; ++i) {
            std::string me = std::format("n{}_{}", k, i);
            g.place(CompType::Xor, {me, prev, "clk"});
            prev = me;
        }
    }
    Project proj;
    proj.circuits.push_back(std::move(g.c));
    std::println("circuit: {} gates in {} chains, {} components total", chains * len, chains, proj.circuits[0].comps.size());

    auto t0 = Clk::now();
    auto nl = compile(proj, 1);
    auto t1 = Clk::now();
    std::println("compile: {:.1f} ms  ({} words, {} sim comps, {} errors)", secs(t0, t1) * 1e3, nl->nwords, nl->comps.size(), nl->errors.size());

    Engine eng;
    eng.load(nl);
    eng.settle();
    const int ticks = 200;
    u64 e0 = eng.evals;
    u64 deltas = 0;
    auto t2 = Clk::now();
    for (int i = 0; i < ticks; ++i) { eng.tick(); deltas += eng.settle().deltas; }
    auto t3 = Clk::now();
    u64 ev = eng.evals - e0;
    double s = secs(t2, t3);
    std::println("simulate: {} ticks, {} deltas, {} evals in {:.1f} ms", ticks, deltas, ev, s * 1e3);
    std::println("  -> {:.1f} M gate evals/s, {:.0f} ticks/s, {:.2f} ms per tick", ev / s / 1e6, ticks / s, s / ticks * 1e3);

    auto text = save_project(proj);
    auto t4 = Clk::now();
    auto back = load_project(text);
    auto t5 = Clk::now();
    std::println("load .vsim: {:.1f} MB in {:.1f} ms ({})", text.size() / 1e6, secs(t4, t5) * 1e3, back ? "ok" : back.error());
    if (argc > 2) save_file(proj, argv[2]);
}
