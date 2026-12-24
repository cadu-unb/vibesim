// Builds GPU instance geometry for one circuit, and per-frame wire states.
export module vs.scene;
import std;
import vs.model;
import vs.sim;
import vs.render;

export namespace vs {

struct Pt { float x, y; };

// Component-local (facing east) point -> world point.
Pt world(const Component& c, float x, float y) {
    switch (c.facing & 3) {
    case 1: return {c.pos.x - y, c.pos.y + x};
    case 2: return {c.pos.x - x, c.pos.y - y};
    case 3: return {c.pos.x + y, c.pos.y - x};
    default: return {c.pos.x + x, c.pos.y + y};
    }
}

// Line colours are packed 0xRRGGBBAA (kind 2 lines); shape fills are RGBA8 in memory order.
constexpr u32 line_rgba(u8 r, u8 g, u8 b, u8 a = 255) { return u32(r) << 24 | u32(g) << 16 | u32(b) << 8 | a; }

struct ScenePalette {
    u32 body = pack_rgba(255, 255, 255);
    u32 display = pack_rgba(30, 30, 34);
    u32 bubble_bg = pack_rgba(255, 255, 255);
    u32 port_dot = line_rgba(120, 120, 130);
};

struct Scene {
    std::vector<ShapeInst> shapes;
    std::vector<LineInst> lines; // wires, junctions, port dots (under bodies)
    std::vector<LineInst> deco;  // component strokes (over bodies)
};

constexpr float kWireW = 0.17f, kBusW = 0.34f, kCompW = 0.12f;

// `wire_src` (optional) maps each wire to the wire of the compiled circuit whose net colour it shows
// (used while previewing a move, before the edit is compiled).
void build_scene(Scene& s, const Circuit& circ, const std::vector<Layout>& layouts, const CircuitView* view,
                 const std::vector<u8>* group_width, const ScenePalette& pal, const std::vector<i32>* wire_src = nullptr) {
    s.shapes.clear();
    s.lines.clear();
    s.deco.clear();
    s.shapes.reserve(circ.comps.size());
    s.lines.reserve(circ.wires.size() + circ.comps.size() * 2);

    // connection counts per grid point -> junction dots and unconnected-port dots
    std::unordered_map<Vec2i, int, Vec2iHash> count;
    count.reserve(circ.wires.size() * 2 + circ.comps.size() * 3);
    for (auto& w : circ.wires) { ++count[w.a]; ++count[w.b]; }
    for (std::size_t i = 0; i < circ.comps.size(); ++i)
        for (auto& p : layouts[i].ports) ++count[to_world(circ.comps[i], p.off)];
    for (auto& w : circ.wires) { // T-junctions: points lying inside a wire
        if (w.horizontal()) { for (i32 x = w.a.x + 1; x < w.b.x; ++x) if (auto it = count.find({x, w.a.y}); it != count.end()) it->second += 2; }
        else { for (i32 y = w.a.y + 1; y < w.b.y; ++y) if (auto it = count.find({w.a.x, y}); it != count.end()) it->second += 2; }
    }

    auto gw = [&](u32 g) -> u8 { return group_width && g < group_width->size() ? (*group_width)[g] : 1; };
    const u32 kNoGroup = 0xfffffff0u;

    for (std::size_t i = 0; i < circ.wires.size(); ++i) {
        const Wire& w = circ.wires[i];
        std::size_t src = i;
        if (wire_src) src = i < wire_src->size() && (*wire_src)[i] >= 0 ? std::size_t((*wire_src)[i]) : ~std::size_t(0);
        u32 g = view && src < view->wire_group.size() ? view->wire_group[src] : kNoGroup;
        s.lines.push_back({float(w.a.x), float(w.a.y), float(w.b.x), float(w.b.y), gw(g) > 1 ? kBusW : kWireW, g, 0});
    }
    for (auto& [p, n] : count) {
        if (n < 3) continue;
        u32 g = kNoGroup;
        if (view) if (auto it = view->point_group.find(p); it != view->point_group.end()) g = it->second;
        float r = gw(g) > 1 ? 0.62f : 0.46f;
        s.lines.push_back({float(p.x), float(p.y), float(p.x), float(p.y), r, g, 0});
    }

    for (std::size_t ci = 0; ci < circ.comps.size(); ++ci) {
        const Component& c = circ.comps[ci];
        const Layout& L = layouts[ci];
        const Rect& b = L.body;
        auto shape = [&](u8 sh, u32 extra = 0, u32 fill = 0) {
            s.shapes.push_back({float(b.min.x), float(b.min.y), float(b.max.x), float(b.max.y), float(c.pos.x), float(c.pos.y),
                                u32(sh) | u32(c.facing & 3) << 8 | extra, fill ? fill : pal.body});
        };
        auto line = [&](float x0, float y0, float x1, float y1, float wdt = kCompW) {
            Pt a = world(c, x0, y0), q = world(c, x1, y1);
            s.deco.push_back({a.x, a.y, q.x, q.y, wdt, 0, 1});
        };
        auto poly = [&](std::initializer_list<Pt> pts, float wdt = kCompW) {
            const Pt* prev = nullptr;
            for (auto& p : pts) { if (prev) line(prev->x, prev->y, p.x, p.y, wdt); prev = &p; }
        };
        auto bubble_at = [&](float x, float y) { // negation bubble centred at local (x, y)
            s.shapes.push_back({x - 0.4f, y - 0.4f, x + 0.4f, y + 0.4f, float(c.pos.x), float(c.pos.y),
                                u32(SH_CIRCLE) | u32(c.facing & 3) << 8, pal.bubble_bg});
        };
        const bool neg_out = gate_negated_output(c.type) || c.type == CompType::Not || c.type == CompType::CtrlInverter;
        const u32 bub = neg_out ? SF_BUBBLE : 0;

        switch (c.type) {
        case CompType::And: case CompType::Nand: shape(SH_AND, bub); break;
        case CompType::Or: case CompType::Nor: case CompType::Xor: case CompType::Xnor: {
            const bool x = c.type == CompType::Xor || c.type == CompType::Xnor;
            shape(x ? SH_XOR : SH_OR, bub);
            // input stubs reach the concave back
            float h = 0.5f * float(b.max.y - b.min.y);
            float xs = float(b.min.x) + (x ? 0.5f : 0.f), xe = float(b.max.x) - (neg_out ? 0.8f : 0.f), len = xe - xs;
            for (std::size_t pi = 1; pi < L.ports.size(); ++pi) {
                float y = float(L.ports[pi].off.y), t = y / h;
                float xb = xs + 0.28f * len * (1 - t * t);
                line(float(L.ports[pi].off.x), y, xb, y);
            }
            break;
        }
        case CompType::OddParity: case CompType::EvenParity: shape(SH_BOX); break; // vs.ui writes 2k+1 / 2k inside
        case CompType::Not: case CompType::Buffer: shape(SH_TRI, bub); break;
        case CompType::CtrlBuffer: case CompType::CtrlInverter: shape(SH_TRI, bub); line(-2, 2, -2, 0.67f); break;
        case CompType::Mux: shape(SH_MUX); line(-2, float(b.max.y), -2, float(b.max.y) - 0.5f); break;
        case CompType::Demux: case CompType::Decoder: shape(SH_DEMUX); line(-2, float(b.max.y), -2, float(b.max.y) - 0.5f); break;
        case CompType::PinIn: shape(SH_BOX); break;
        case CompType::PinOut: shape(SH_PILL); break;
        case CompType::Probe: shape(SH_PILL, 0, pal.display); break;
        case CompType::LED: shape(SH_CIRCLE, 0, pal.display); break;
        case CompType::Button: shape(SH_BOX); break;
        case CompType::Clock:
            shape(SH_BOX);
            poly({{-1.7f, 0.4f}, {-1.35f, 0.4f}, {-1.35f, -0.4f}, {-1.f, -0.4f}, {-1.f, 0.4f}, {-0.65f, 0.4f}, {-0.65f, -0.4f}, {-0.3f, -0.4f}}, 0.09f);
            break;
        case CompType::SevenSeg: case CompType::HexDisplay: case CompType::LedMatrix: shape(SH_BOX, 0, pal.display); break;
        case CompType::Constant: case CompType::Text: break;
        case CompType::Tunnel: {
            float l = float(b.max.x);
            poly({{0, 0}, {0.7f, -0.85f}, {l, -0.85f}, {l, 0.85f}, {0.7f, 0.85f}, {0, 0}});
            break;
        }
        case CompType::Splitter: {
            int f = std::max<int>(1, c.p.inputs), sp = std::clamp<int>(c.p.sel, 1, 8);
            float bw = c.p.width > 1 ? kBusW : kWireW;
            line(0, 0, 1, 1, bw);
            line(1, 1, 1, float(sp * f), bw);
            for (int k = 0; k < f; ++k) line(1, float(sp * (k + 1)), 2, float(sp * (k + 1)), kWireW);
            break;
        }
        case CompType::PullResistor:
            poly({{0, 0}, {-0.6f, 0}, {-0.85f, -0.35f}, {-1.25f, 0.35f}, {-1.65f, -0.35f}, {-2.05f, 0.35f}, {-2.3f, 0}, {-2.6f, 0}});
            line(-2.6f, -0.6f, -2.6f, 0.6f);
            break;
        case CompType::Power:
            line(0, 0, -1.2f, 0);
            poly({{-1.2f, -0.8f}, {-2.f, 0}, {-1.2f, 0.8f}, {-1.2f, -0.8f}});
            break;
        case CompType::Ground:
            line(0, 0, -1.f, 0);
            line(-1.f, -0.8f, -1.f, 0.8f);
            line(-1.4f, -0.5f, -1.4f, 0.5f);
            line(-1.8f, -0.2f, -1.8f, 0.2f);
            break;
        default: shape(SH_BOX); break;
        }

        // negated gate inputs
        if (is_gate(c.type) && c.p.negate)
            for (std::size_t pi = 1; pi < L.ports.size() && pi <= 32; ++pi)
                if ((c.p.negate >> (pi - 1)) & 1) bubble_at(float(L.ports[pi].off.x) + 0.4f, float(L.ports[pi].off.y));

        // clock-input triangle on edge-triggered boxes
        for (auto& p : L.ports)
            if (p.name == "clk" && p.off.x == b.min.x) {
                float y = float(p.off.y), x = float(p.off.x);
                poly({{x, y - 0.45f}, {x + 0.55f, y}, {x, y + 0.45f}}, 0.09f);
            }

        // unconnected ports get a small dot
        for (auto& p : L.ports) {
            Vec2i wp = to_world(c, p.off);
            auto it = count.find(wp);
            if (it == count.end() || it->second <= 1)
                s.lines.push_back({float(wp.x), float(wp.y), float(wp.x), float(wp.y), 0.3f, pal.port_dot, 2});
        }
    }
}

// Per-group wire states for the renderer's state buffer.
void compute_wire_states(std::vector<u8>& out, const Netlist& nl, const CircuitView& view, const Instance& inst,
                         const std::vector<WordVal>& words) {
    out.resize(inst.group_port.size());
    if (words.size() < nl.nwords) { std::ranges::fill(out, u8(WS_NONE)); return; }
    for (std::size_t g = 0; g < out.size(); ++g) {
        if (g < view.group_bad.size() && view.group_bad[g]) { out[g] = WS_WIDTHERR; continue; }
        out[g] = wire_state(read_port(nl, nl.ports[inst.group_port[g]], words.data()));
    }
}

std::vector<u8> group_widths(const Netlist& nl, const Instance& inst) {
    std::vector<u8> w(inst.group_port.size());
    for (std::size_t g = 0; g < w.size(); ++g) w[g] = nl.ports[inst.group_port[g]].width;
    return w;
}

} // namespace vs
