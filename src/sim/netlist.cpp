// Netlist compiler: Project -> flat word-level netlist (subcircuits inlined).
module vs.sim;
import std;
import vs.model;

namespace vs {
namespace {

u64 mix(u64 a, u64 b) {
    u64 k = a * 0x9e3779b97f4a7c15ull ^ (b + 0x632be59bd9b4e019ull + (a << 6) + (a >> 2));
    k ^= k >> 31; k *= 0xbf58476d1ce4e5b9ull; k ^= k >> 29;
    return k;
}

bool is_passive(CompType t) {
    switch (t) {
    case CompType::PinOut: case CompType::Probe: case CompType::Tunnel: case CompType::Splitter:
    case CompType::PullResistor: case CompType::LED: case CompType::SevenSeg: case CompType::HexDisplay:
    case CompType::LedMatrix: case CompType::SubCircuit: case CompType::Text:
        return true;
    default: return false;
    }
}

struct ConnPort {
    u32 group = 0;
    u8 width = 0; // effective width (0 = unconnected / no width)
    bool ok = false;
};

// Connectivity of one circuit, independent of where it's instantiated.
struct CircuitConn {
    std::vector<Layout> layouts;
    std::vector<u32> port_begin;
    std::vector<ConnPort> ports;
    std::vector<u8> group_width, group_bad;
    std::vector<u32> wire_group;
    std::unordered_map<Vec2i, u32, Vec2iHash> point_group;
};

CircuitConn build_conn(const Project& proj, int ci, std::vector<CompileError>& errs) {
    const Circuit& c = proj.circuits[ci];
    CircuitConn cc;
    std::unordered_map<Vec2i, u32, Vec2iHash> pid;
    pid.reserve(c.wires.size() * 2 + c.comps.size() * 3);
    UnionFind uf;
    auto point = [&](Vec2i p) {
        auto [it, inserted] = pid.try_emplace(p, 0u);
        if (inserted) it->second = uf.add();
        return it->second;
    };
    for (auto& w : c.wires) uf.unite(point(w.a), point(w.b));

    cc.layouts.reserve(c.comps.size());
    cc.port_begin.reserve(c.comps.size() + 1);
    std::vector<u32> port_pid;
    std::unordered_map<std::string, u32> tunnels;
    for (auto& k : c.comps) {
        cc.port_begin.push_back(u32(port_pid.size()));
        cc.layouts.push_back(layout_of(k, &proj));
        for (auto& p : cc.layouts.back().ports) port_pid.push_back(point(to_world(k, p.off)));
        if (k.type == CompType::Tunnel && !k.p.label.empty()) {
            u32 me = port_pid.back();
            auto [it, inserted] = tunnels.try_emplace(k.p.label, me);
            if (!inserted) uf.unite(it->second, me);
        }
    }
    cc.port_begin.push_back(u32(port_pid.size()));

    // T-junctions: a wire endpoint or port lying inside another wire connects to it.
    for (auto& w : c.wires) {
        u32 wp = pid[w.a];
        if (w.horizontal()) {
            for (i32 x = w.a.x + 1; x < w.b.x; ++x)
                if (auto it = pid.find({x, w.a.y}); it != pid.end()) uf.unite(wp, it->second);
        } else {
            for (i32 y = w.a.y + 1; y < w.b.y; ++y)
                if (auto it = pid.find({w.a.x, y}); it != pid.end()) uf.unite(wp, it->second);
        }
    }

    // Compact group ids
    std::vector<u32> gid(uf.size(), ~0u);
    u32 ngroups = 0;
    for (auto& [p, id] : pid) {
        u32 r = uf.find(id);
        if (gid[r] == ~0u) gid[r] = ngroups++;
        cc.point_group[p] = gid[r];
    }
    cc.group_width.assign(ngroups, 0);
    cc.group_bad.assign(ngroups, 0);

    // Widths: first explicit port width wins; mismatches flag the group.
    cc.ports.resize(port_pid.size());
    for (std::size_t ki = 0; ki < c.comps.size(); ++ki) {
        auto& L = cc.layouts[ki];
        for (std::size_t pi = 0; pi < L.ports.size(); ++pi) {
            u32 g = gid[uf.find(port_pid[cc.port_begin[ki] + pi])];
            cc.ports[cc.port_begin[ki] + pi].group = g;
            u8 w = L.ports[pi].width;
            if (w == 0) continue;
            if (cc.group_width[g] == 0) cc.group_width[g] = w;
            else if (cc.group_width[g] != w && !cc.group_bad[g]) {
                cc.group_bad[g] = 1;
                errs.push_back({ci, to_world(c.comps[ki], L.ports[pi].off),
                                std::format("width mismatch: {} vs {} bits", cc.group_width[g], w)});
            }
        }
    }
    for (auto& w : cc.group_width) if (w == 0) w = 1;
    for (std::size_t ki = 0; ki < c.comps.size(); ++ki) {
        auto& L = cc.layouts[ki];
        for (std::size_t pi = 0; pi < L.ports.size(); ++pi) {
            auto& cp = cc.ports[cc.port_begin[ki] + pi];
            u8 w = L.ports[pi].width;
            bool splitter_empty = c.comps[ki].type == CompType::Splitter && w == 0;
            if (w == 0 && !splitter_empty) w = cc.group_width[cp.group];
            cp.width = w;
            cp.ok = w != 0 && w == cc.group_width[cp.group];
        }
    }
    cc.wire_group.reserve(c.wires.size());
    for (auto& w : c.wires) cc.wire_group.push_back(cc.point_group[w.a]);
    return cc;
}

struct Builder {
    const Project& proj;
    Netlist& nl;
    std::vector<std::optional<CircuitConn>> conns;
    std::deque<std::vector<u32>> inst_bases; // per instance: per group first bit id (deque: stable refs across recursion)
    UnionFind uf;
    std::vector<int> stack;

    const CircuitConn& conn(int ci) {
        if (!conns[ci]) conns[ci] = build_conn(proj, ci, nl.errors);
        return *conns[ci];
    }

    // pin_bits: (bit base, width) per subcircuit pin, ins first then outs; null at top level.
    int instantiate(int ci, int parent, u32 parent_comp, u64 key, const std::vector<std::pair<u32, u8>>* pin_bits) {
        const Circuit& c = proj.circuits[ci];
        const CircuitConn& cc = conn(ci);
        int id = int(nl.instances.size());
        nl.instances.push_back({});
        inst_bases.push_back({});
        {
            Instance& I = nl.instances[id];
            I.circuit = ci; I.parent = parent; I.parent_comp = parent_comp; I.key = key;
            I.comp_child.assign(c.comps.size(), -1);
        }
        auto& bases = inst_bases[id];
        bases.resize(cc.group_width.size());
        for (std::size_t g = 0; g < bases.size(); ++g) bases[g] = uf.add_n(cc.group_width[g]);
        auto port_bits = [&](std::size_t ki, std::size_t pi) -> std::pair<u32, u8> {
            auto& cp = cc.ports[cc.port_begin[ki] + pi];
            return cp.ok ? std::pair(bases[cp.group], cp.width) : std::pair(0u, u8(0));
        };

        // Subcircuit pins: union with the parent's port bits.
        if (pin_bits) {
            auto sp = sub_pins(c);
            auto bind = [&](const Component* pin, std::size_t idx) {
                std::size_t ki = std::size_t(pin - c.comps.data());
                auto [b, w] = port_bits(ki, 0);
                if (idx >= pin_bits->size()) return;
                auto [pb, pw] = (*pin_bits)[idx];
                if (w && pw == w) for (u32 i = 0; i < w; ++i) uf.unite(b + i, pb + i);
            };
            for (std::size_t i = 0; i < sp.ins.size(); ++i) bind(sp.ins[i], i);
            for (std::size_t i = 0; i < sp.outs.size(); ++i) bind(sp.outs[i], sp.ins.size() + i);
        }

        stack.push_back(ci);
        for (std::size_t ki = 0; ki < c.comps.size(); ++ki) {
            const Component& k = c.comps[ki];
            if (k.type == CompType::Splitter) {
                auto [b0, w0] = port_bits(ki, 0);
                if (!w0) continue;
                std::vector<u32> idx(k.p.inputs + 1, 0);
                for (u32 j = 0; j < w0 && j < k.p.bitmap.size(); ++j) {
                    u8 e = k.p.bitmap[j];
                    if (e >= k.p.inputs) continue;
                    auto [be, we] = port_bits(ki, 1 + e);
                    u32 at = idx[e]++;
                    if (we && at < we) uf.unite(b0 + j, be + at);
                }
            } else if (k.type == CompType::SubCircuit) {
                int sub = proj.find(k.p.sub);
                if (sub < 0) { nl.errors.push_back({ci, k.pos, std::format("missing subcircuit '{}'", k.p.sub)}); continue; }
                if (std::ranges::find(stack, sub) != stack.end()) {
                    nl.errors.push_back({ci, k.pos, std::format("recursive subcircuit '{}'", k.p.sub)});
                    continue;
                }
                std::vector<std::pair<u32, u8>> pb;
                for (std::size_t pi = 0; pi < cc.layouts[ki].ports.size(); ++pi) pb.push_back(port_bits(ki, pi));
                int child = instantiate(sub, id, u32(ki), mix(key, k.uid), &pb);
                nl.instances[id].comp_child[ki] = child;
            }
        }
        stack.pop_back();
        return id;
    }

    // ---- second pass: homes, ports, components ----
    std::vector<u32> home_word, home_bit;

    void assign_homes() {
        home_word.assign(uf.size(), ~0u);
        home_bit.assign(uf.size(), 0);
        struct G { u8 w; u32 inst, g; };
        std::vector<G> gs;
        for (u32 i = 0; i < nl.instances.size(); ++i) {
            auto& cc = *conns[nl.instances[i].circuit];
            for (u32 g = 0; g < cc.group_width.size(); ++g) gs.push_back({cc.group_width[g], i, g});
        }
        std::ranges::stable_sort(gs, [](const G& a, const G& b) { return a.w > b.w; });
        for (auto& g : gs) {
            u32 base = inst_bases[g.inst][g.g];
            u32 word = ~0u, nb = 0;
            for (u32 i = 0; i < g.w; ++i) {
                u32 r = uf.find(base + i);
                if (home_word[r] != ~0u) continue;
                if (word == ~0u) { word = nl.nwords++; nl.word_width.push_back(0); }
                home_word[r] = word; home_bit[r] = nb++;
                nl.word_width[word] = u8(nb);
            }
        }
    }

    void emit_slices(u32 base, u8 w, SimPort& sp) {
        sp.slice_begin = u32(nl.slices.size());
        sp.width = w;
        sp.nslices = 0;
        for (u32 i = 0; i < w; ++i) {
            u32 r = uf.find(base + i);
            u32 hw = home_word[r], hb = home_bit[r];
            if (sp.nslices) {
                Slice& s = nl.slices.back();
                if (s.word == hw && s.shift + s.len == hb && s.dst + s.len == i) { ++s.len; continue; }
            }
            nl.slices.push_back({hw, u8(hb), 1, u8(i)});
            ++sp.nslices;
        }
        if (sp.nslices) sp.s0 = nl.slices[sp.slice_begin];
    }

    void emit() {
        std::vector<u32> last_fan_comp(nl.nwords, ~0u);
        std::vector<std::pair<u32, u32>> fan_pairs; // (word, comp)
        std::vector<std::pair<u32, Driver>> drv_pairs;
        nl.pull_up.assign(nl.nwords, 0);
        nl.pull_down.assign(nl.nwords, 0);
        nl.pull_err.assign(nl.nwords, 0);

        // Pass 0 emits active components only, so the ports the engine touches are
        // contiguous; pass 1 emits passive components and wire-group ports (UI only).
        for (int pass = 0; pass < 2; ++pass)
        for (u32 ii = 0; ii < nl.instances.size(); ++ii) {
            Instance& I = nl.instances[ii];
            const Circuit& c = proj.circuits[I.circuit];
            const CircuitConn& cc = *conns[I.circuit];
            auto& bases = inst_bases[ii];
            const bool top = I.parent < 0;

            if (pass == 0) {
                I.comp_port.resize(c.comps.size());
                I.comp_sim.assign(c.comps.size(), -1);
            }
            // group ports for wire coloring
            if (pass == 1) I.group_port.resize(cc.group_width.size());
            for (u32 g = 0; pass == 1 && g < cc.group_width.size(); ++g) {
                I.group_port[g] = u32(nl.ports.size());
                SimPort sp;
                emit_slices(bases[g], cc.group_width[g], sp);
                nl.ports.push_back(sp);
            }

            for (u32 ki = 0; ki < c.comps.size(); ++ki) {
                const Component& k = c.comps[ki];
                const Layout& L = cc.layouts[ki];
                bool active = !is_passive(k.type) && !(k.type == CompType::PinIn && !top);
                if (active != (pass == 0)) continue;
                I.comp_port[ki] = u32(nl.ports.size());
                u32 sim_index = u32(nl.comps.size());
                for (u32 pi = 0; pi < L.ports.size(); ++pi) {
                    const ConnPort& cp = cc.ports[cc.port_begin[ki] + pi];
                    SimPort sp;
                    if (cp.ok) emit_slices(bases[cp.group], cp.width, sp);
                    else { sp.width = std::max<u8>(1, L.ports[pi].width); sp.slice_begin = u32(nl.slices.size()); }
                    if (active && L.ports[pi].dir == PortDir::Out) {
                        sp.is_out = 1;
                        sp.out_slot = nl.nout++;
                        for (u32 s = 0; s < sp.nslices; ++s)
                            drv_pairs.push_back({nl.slices[sp.slice_begin + s].word, Driver{sp.out_slot, nl.slices[sp.slice_begin + s]}});
                    } else if (active) {
                        for (u32 s = 0; s < sp.nslices; ++s) {
                            u32 wd = nl.slices[sp.slice_begin + s].word;
                            if (last_fan_comp[wd] != sim_index) { last_fan_comp[wd] = sim_index; fan_pairs.push_back({wd, sim_index}); }
                        }
                    }
                    if (k.type == CompType::PullResistor && cp.ok) {
                        for (u32 s = 0; s < sp.nslices; ++s) {
                            const Slice& sl = nl.slices[sp.slice_begin + s];
                            u64 m = width_mask(sl.len) << sl.shift;
                            (k.p.mode == 1 ? nl.pull_up : k.p.mode == 2 ? nl.pull_err : nl.pull_down)[sl.word] |= m;
                        }
                    }
                    nl.ports.push_back(sp);
                }
                if (!active) continue;
                I.comp_sim[ki] = i32(sim_index);
                SimComp sc;
                sc.type = k.type;
                sc.w = k.p.width; sc.w2 = k.p.width2; sc.sel = k.p.sel; sc.mode = k.p.mode;
                sc.n = k.p.inputs; sc.negate = k.p.negate;
                sc.port_begin = I.comp_port[ki];
                SimCompExt ex;
                ex.param = k.p.value; ex.hi = std::max(1u, k.p.hi); ex.lo = std::max(1u, k.p.lo);
                ex.key = mix(I.key, k.uid);
                sc.state = nl.state_size;
                u32 st = 0;
                switch (k.type) {
                case CompType::PinIn: st = 2; break;
                case CompType::Clock: st = 1; nl.clocks.push_back(sim_index); break;
                case CompType::Button: st = 1; break;
                case CompType::DFF: case CompType::TFF: case CompType::JKFF: case CompType::SRFF:
                case CompType::Register: case CompType::Counter: st = 2; break;
                case CompType::RandomGenerator: st = 3; break; // current state, last clock level, state at simulation start
                case CompType::ShiftRegister: st = 1 + std::max<u32>(1, k.p.inputs); break;
                case CompType::RAM: st = 2; [[fallthrough]];
                case CompType::ROM: {
                    ex.mem = nl.mem_size;
                    u64 n = 1ull << std::min<u32>(k.p.sel, 24);
                    nl.mem_size += n;
                    if (!k.p.data.empty()) nl.mem_init.push_back({ex.mem, std::vector<u64>(k.p.data.begin(), k.p.data.begin() + std::min<u64>(n, k.p.data.size()))});
                    break;
                }
                default: break;
                }
                nl.state_size += st;
                nl.comps.push_back(sc);
                nl.ext.push_back(ex);
            }
        }

        // CSR: drivers and fanout per word
        auto build = [&](auto& pairs, auto& begin, auto& items) {
            begin.assign(nl.nwords + 1, 0);
            for (auto& [w, _] : pairs) ++begin[w + 1];
            for (u32 i = 0; i < nl.nwords; ++i) begin[i + 1] += begin[i];
            items.resize(pairs.size());
            std::vector<u32> fill(begin.begin(), begin.end() - 1);
            for (auto& [w, item] : pairs) items[fill[w]++] = item;
        };
        build(drv_pairs, nl.drv_begin, nl.drv);
        build(fan_pairs, nl.fan_begin, nl.fan);
    }
};

} // namespace

std::shared_ptr<Netlist> compile(const Project& proj, u64 generation) {
    auto nl = std::make_shared<Netlist>();
    nl->generation = generation;
    if (proj.circuits.empty()) return nl;
    Builder b{.proj = proj, .nl = *nl};
    b.conns.resize(proj.circuits.size());
    b.instantiate(proj.main, -1, 0, 0x5eed, nullptr);
    b.assign_homes();
    b.emit();
    nl->views.resize(proj.circuits.size());
    for (std::size_t ci = 0; ci < proj.circuits.size(); ++ci) {
        if (!b.conns[ci]) continue;
        auto& v = nl->views[ci];
        v.valid = true;
        v.group_bad = std::move(b.conns[ci]->group_bad);
        v.wire_group = std::move(b.conns[ci]->wire_group);
        v.point_group = std::move(b.conns[ci]->point_group);
    }
    return nl;
}

} // namespace vs
