// Per-component-type metadata and port layouts.
//
// The port order produced by layout_of() is a contract with the simulation
// engine (sim/engine.cpp): each type's eval reads/writes ports by index.
export module vs.registry;
import std;
import vs.value;
import vs.util;
import vs.types;

export namespace vs {

enum PropFlag : u32 {
    PF_WIDTH = 1 << 0, PF_INPUTS = 1 << 1, PF_SEL = 1 << 2, PF_WIDTH2 = 1 << 3, PF_MODE = 1 << 4,
    PF_VALUE = 1 << 5, PF_CLOCK = 1 << 6, PF_COLOR = 1 << 7, PF_LABEL = 1 << 8, PF_NEGATE = 1 << 9,
    PF_DATA = 1 << 10, PF_BITMAP = 1 << 11, PF_FACING = 1 << 12,
};

struct TypeInfo {
    const char* name;      // serialized + palette name
    const char* category;
    u32 flags;
    const char* inputs_label = "Inputs";
    const char* sel_label = "Select bits";
    const char* width2_label = "Width 2";
    std::span<const char* const> modes = {};
    const char* mode_label = "Mode";
    const char* icon = "";  // short glyph text shown in palette
};

namespace detail {
constexpr const char* kShiftModes[] = {"Logical left", "Logical right", "Arithmetic right", "Rotate left", "Rotate right"};
constexpr const char* kExtModes[] = {"Zero", "One", "Sign"};
constexpr const char* kCmpModes[] = {"Unsigned", "Signed"};
constexpr const char* kTrigModes[] = {"Rising edge", "Falling edge"};
constexpr const char* kPullModes[] = {"Pull down (0)", "Pull up (1)", "Pull to error"};
constexpr const char* kFindModes[] = {"Lowest-order one", "Highest-order one", "Lowest-order zero", "Highest-order zero"};
constexpr const char* kXorModes[] = {"Odd parity", "Exactly one"};
} // namespace detail

constexpr u32 kGateFlags = PF_WIDTH | PF_INPUTS | PF_NEGATE | PF_FACING | PF_LABEL;
constexpr u32 kSeqFlags = PF_WIDTH | PF_MODE | PF_LABEL;

inline const TypeInfo kTypes[] = {
    {.name = "Input Pin", .category = "Wiring", .flags = PF_WIDTH | PF_FACING | PF_LABEL, .icon = "IN"},
    {.name = "Output Pin", .category = "Wiring", .flags = PF_WIDTH | PF_FACING | PF_LABEL, .icon = "OUT"},
    {.name = "Constant", .category = "Wiring", .flags = PF_WIDTH | PF_VALUE | PF_FACING, .icon = "1"},
    {.name = "Clock", .category = "Wiring", .flags = PF_CLOCK | PF_FACING | PF_LABEL, .icon = "CLK"},
    {.name = "Splitter", .category = "Wiring", .flags = PF_WIDTH | PF_INPUTS | PF_SEL | PF_BITMAP | PF_FACING, .inputs_label = "Fan out", .sel_label = "Spacing", .icon = "<"},
    {.name = "Tunnel", .category = "Wiring", .flags = PF_WIDTH | PF_LABEL | PF_FACING, .icon = "TN"},
    {.name = "Probe", .category = "Wiring", .flags = PF_FACING | PF_LABEL, .icon = "?"},
    {.name = "Pull Resistor", .category = "Wiring", .flags = PF_MODE | PF_FACING, .modes = detail::kPullModes, .mode_label = "Pull", .icon = "R"},
    {.name = "Power", .category = "Wiring", .flags = PF_WIDTH | PF_FACING, .icon = "VCC"},
    {.name = "Ground", .category = "Wiring", .flags = PF_WIDTH | PF_FACING, .icon = "GND"},
    {.name = "Bit Extender", .category = "Wiring", .flags = PF_WIDTH | PF_WIDTH2 | PF_MODE | PF_FACING, .width2_label = "Out width", .modes = detail::kExtModes, .mode_label = "Extension", .icon = "EXT"},

    {.name = "AND", .category = "Gates", .flags = kGateFlags, .icon = "&"},
    {.name = "OR", .category = "Gates", .flags = kGateFlags, .icon = ">=1"},
    {.name = "NOT", .category = "Gates", .flags = PF_WIDTH | PF_FACING | PF_LABEL, .icon = "!"},
    {.name = "XOR", .category = "Gates", .flags = kGateFlags | PF_MODE, .modes = detail::kXorModes, .mode_label = "Multi-input", .icon = "=1"},
    {.name = "NAND", .category = "Gates", .flags = kGateFlags, .icon = "!&"},
    {.name = "NOR", .category = "Gates", .flags = kGateFlags, .icon = "!>=1"},
    {.name = "XNOR", .category = "Gates", .flags = kGateFlags | PF_MODE, .modes = detail::kXorModes, .mode_label = "Multi-input", .icon = "!=1"},
    {.name = "Buffer", .category = "Gates", .flags = PF_WIDTH | PF_FACING | PF_LABEL, .icon = "1"},
    {.name = "Controlled Buffer", .category = "Gates", .flags = PF_WIDTH | PF_FACING | PF_LABEL, .icon = "TRI"},
    {.name = "Controlled Inverter", .category = "Gates", .flags = PF_WIDTH | PF_FACING | PF_LABEL, .icon = "!TRI"},
    {.name = "Odd Parity", .category = "Gates", .flags = kGateFlags, .icon = "2k+1"},
    {.name = "Even Parity", .category = "Gates", .flags = kGateFlags, .icon = "2k"},

    {.name = "Multiplexer", .category = "Plexers", .flags = PF_WIDTH | PF_SEL | PF_FACING | PF_LABEL, .icon = "MUX"},
    {.name = "Demultiplexer", .category = "Plexers", .flags = PF_WIDTH | PF_SEL | PF_FACING | PF_LABEL, .icon = "DMX"},
    {.name = "Decoder", .category = "Plexers", .flags = PF_SEL | PF_FACING | PF_LABEL, .icon = "DEC"},
    {.name = "Priority Encoder", .category = "Plexers", .flags = PF_SEL | PF_FACING | PF_LABEL, .icon = "PRI"},
    {.name = "Bit Selector", .category = "Plexers", .flags = PF_WIDTH | PF_WIDTH2 | PF_FACING | PF_LABEL, .width2_label = "Out width", .icon = "SEL"},

    {.name = "Adder", .category = "Arithmetic", .flags = PF_WIDTH | PF_FACING | PF_LABEL, .icon = "+"},
    {.name = "Subtractor", .category = "Arithmetic", .flags = PF_WIDTH | PF_FACING | PF_LABEL, .icon = "-"},
    {.name = "Multiplier", .category = "Arithmetic", .flags = PF_WIDTH | PF_FACING | PF_LABEL, .icon = "x"},
    {.name = "Divider", .category = "Arithmetic", .flags = PF_WIDTH | PF_FACING | PF_LABEL, .icon = "/"},
    {.name = "Negator", .category = "Arithmetic", .flags = PF_WIDTH | PF_FACING | PF_LABEL, .icon = "-x"},
    {.name = "Comparator", .category = "Arithmetic", .flags = PF_WIDTH | PF_MODE | PF_FACING | PF_LABEL, .modes = detail::kCmpModes, .mode_label = "Numeric type", .icon = "CMP"},
    {.name = "Shifter", .category = "Arithmetic", .flags = PF_WIDTH | PF_MODE | PF_FACING | PF_LABEL, .modes = detail::kShiftModes, .mode_label = "Shift type", .icon = "<<"},
    {.name = "Bit Counter", .category = "Arithmetic", .flags = PF_WIDTH | PF_FACING | PF_LABEL, .icon = "#"},
    {.name = "Bit Finder", .category = "Arithmetic", .flags = PF_WIDTH | PF_MODE | PF_FACING | PF_LABEL, .modes = detail::kFindModes, .mode_label = "Type", .icon = "?"},

    {.name = "D Flip-Flop", .category = "Memory", .flags = PF_MODE | PF_LABEL, .modes = detail::kTrigModes, .mode_label = "Trigger", .icon = "D"},
    {.name = "T Flip-Flop", .category = "Memory", .flags = PF_MODE | PF_LABEL, .modes = detail::kTrigModes, .mode_label = "Trigger", .icon = "T"},
    {.name = "JK Flip-Flop", .category = "Memory", .flags = PF_MODE | PF_LABEL, .modes = detail::kTrigModes, .mode_label = "Trigger", .icon = "JK"},
    {.name = "SR Flip-Flop", .category = "Memory", .flags = PF_MODE | PF_LABEL, .modes = detail::kTrigModes, .mode_label = "Trigger", .icon = "SR"},
    {.name = "Register", .category = "Memory", .flags = kSeqFlags, .modes = detail::kTrigModes, .mode_label = "Trigger", .icon = "REG"},
    {.name = "Counter", .category = "Memory", .flags = kSeqFlags | PF_VALUE, .modes = detail::kTrigModes, .mode_label = "Trigger", .icon = "CTR"},
    {.name = "Shift Register", .category = "Memory", .flags = kSeqFlags | PF_INPUTS, .inputs_label = "Stages", .modes = detail::kTrigModes, .mode_label = "Trigger", .icon = "SHR"},
    {.name = "RAM", .category = "Memory", .flags = PF_WIDTH | PF_SEL | PF_LABEL | PF_DATA | PF_MODE, .sel_label = "Address bits", .modes = detail::kTrigModes, .mode_label = "Trigger", .icon = "RAM"},
    {.name = "ROM", .category = "Memory", .flags = PF_WIDTH | PF_SEL | PF_LABEL | PF_DATA, .sel_label = "Address bits", .icon = "ROM"},
    {.name = "Random Generator", .category = "Memory", .flags = kSeqFlags | PF_VALUE, .modes = detail::kTrigModes, .mode_label = "Trigger", .icon = "RNG"},

    {.name = "Button", .category = "I/O", .flags = PF_FACING | PF_LABEL, .icon = "BTN"},
    {.name = "LED", .category = "I/O", .flags = PF_COLOR | PF_LABEL | PF_FACING, .icon = "LED"},
    {.name = "7-Segment Display", .category = "I/O", .flags = PF_COLOR | PF_LABEL, .icon = "8"},
    {.name = "Hex Digit Display", .category = "I/O", .flags = PF_COLOR | PF_LABEL, .icon = "F"},
    {.name = "LED Matrix", .category = "I/O", .flags = PF_INPUTS | PF_WIDTH | PF_COLOR | PF_LABEL, .inputs_label = "Rows", .icon = "MTX"},

    {.name = "Subcircuit", .category = "Circuits", .flags = PF_FACING | PF_LABEL, .icon = "SUB"},
    {.name = "Text", .category = "Misc", .flags = PF_LABEL | PF_COLOR, .icon = "Aa"},
};
static_assert(std::size(kTypes) == std::size_t(CompType::Count));

inline const TypeInfo& info(CompType t) { return kTypes[std::size_t(t)]; }

inline std::optional<CompType> type_from_name(std::string_view n) {
    for (std::size_t i = 0; i < std::size(kTypes); ++i)
        if (n == kTypes[i].name) return CompType(i);
    return std::nullopt;
}

// True for the two parity gates, drawn as a labelled box instead of a gate shape.
constexpr bool is_parity(CompType t) { return t == CompType::OddParity || t == CompType::EvenParity; }
// True for the multi-input gates: 2-32 inputs with per-input negation, output on port 0.
constexpr bool is_gate(CompType t) { return (t >= CompType::And && t <= CompType::Xnor && t != CompType::Not) || is_parity(t); }
constexpr bool gate_negated_output(CompType t) { return t == CompType::Nand || t == CompType::Nor || t == CompType::Xnor; }

constexpr int clog2(u64 n) { int b = 0; while ((1ull << b) < n) ++b; return b; }

void default_bitmap(Props& p) {
    int w = p.width, f = std::max<int>(1, p.inputs);
    p.bitmap.assign(w, 0);
    for (int i = 0; i < w; ++i) p.bitmap[i] = u8(i * f / w);
}

Component make_component(CompType t) {
    Component c;
    c.type = t;
    auto& p = c.p;
    switch (t) {
    case CompType::Power: c.facing = 1; break;
    case CompType::Ground: c.facing = 3; break;
    case CompType::Splitter: p.width = 2; p.inputs = 2; default_bitmap(p); break;
    case CompType::BitExtender: p.width = 8; p.width2 = 16; break;
    case CompType::Mux: case CompType::Demux: case CompType::Decoder: case CompType::PriorityEncoder: p.sel = 1; break;
    case CompType::BitSelector: p.width = 8; p.width2 = 1; break;
    case CompType::Adder: case CompType::Subtractor: case CompType::Multiplier: case CompType::Divider:
    case CompType::Negator: case CompType::Comparator: case CompType::Shifter: case CompType::BitCounter:
    case CompType::BitFinder:
        p.width = 8; break;
    case CompType::Register: p.width = 8; break;
    case CompType::Counter: p.width = 8; p.value = 0xff; break;
    case CompType::ShiftRegister: p.width = 1; p.inputs = 4; break;
    case CompType::RAM: case CompType::ROM: p.width = 8; p.sel = 8; break;
    case CompType::RandomGenerator: p.width = 8; p.value = 1; break; // non-zero seed: repeatable by default
    case CompType::LED: p.color = 0xff3a3aff; break;
    case CompType::SevenSeg: case CompType::HexDisplay: p.color = 0xff3a3aff; break;
    case CompType::LedMatrix: p.inputs = 5; p.width = 7; p.color = 0x3aff5aff; break;
    case CompType::Text: p.label = "Text"; p.color = 0; break; // 0 = theme text colour
    default: break;
    }
    return c;
}

// Subcircuit appearance: inputs on the left, outputs on the right, ordered by pin position.
struct SubPins {
    std::vector<const Component*> ins, outs;
};

SubPins sub_pins(const Circuit& c) {
    SubPins s;
    for (auto& k : c.comps) {
        if (k.type == CompType::PinIn) s.ins.push_back(&k);
        else if (k.type == CompType::PinOut) s.outs.push_back(&k);
    }
    auto by_pos = [](const Component* a, const Component* b) {
        return std::pair(a->pos.y, a->pos.x) < std::pair(b->pos.y, b->pos.x);
    };
    std::ranges::sort(s.ins, by_pos);
    std::ranges::sort(s.outs, by_pos);
    return s;
}

int pin_box_len(int w) { return w == 1 ? 2 : std::max(2, (w + 3) / 4 + 1); }

// Vertical offsets for n ports centred on y=0, spacing 1, skipping the centre for even n.
int plexer_offset(int i, int n) {
    int h = n / 2;
    if (n % 2) return i - h;
    return i < h ? i - h : i - h + 1;
}

Layout layout_of(const Component& c, const Project* proj = nullptr) {
    Layout L;
    auto& P = L.ports;
    const auto& p = c.p;
    auto in = [&](int x, int y, int w, std::string n = {}) { P.push_back({{x, y}, u8(w), PortDir::In, std::move(n)}); };
    auto out = [&](int x, int y, int w, std::string n = {}) { P.push_back({{x, y}, u8(w), PortDir::Out, std::move(n)}); };
    auto inout = [&](int x, int y, int w, std::string n = {}) { P.push_back({{x, y}, u8(w), PortDir::InOut, std::move(n)}); };
    const int w = p.width;

    switch (c.type) {
    case CompType::PinIn: { int l = pin_box_len(w); out(0, 0, w); L.body = {{-l, -1}, {0, 1}}; break; }
    case CompType::PinOut: { int l = pin_box_len(w); in(0, 0, w); L.body = {{0, -1}, {l, 1}}; break; }
    case CompType::Constant: { int l = std::max(1, (w + 3) / 4); out(0, 0, w); L.body = {{-l, -1}, {0, 1}}; break; }
    case CompType::Clock: out(0, 0, 1); L.body = {{-2, -1}, {0, 1}}; break;
    case CompType::Button: out(0, 0, 1); L.body = {{-2, -1}, {0, 1}}; break;
    case CompType::Probe: in(0, 0, 0); L.body = {{0, -1}, {3, 1}}; break; // width 0 = adapts to net
    case CompType::Tunnel: inout(0, 0, w); L.body = {{0, -1}, {std::max(2, int(p.label.size()) / 2 + 2), 1}}; break;
    case CompType::PullResistor: inout(0, 0, 0); L.body = {{-3, -1}, {0, 1}}; break;
    case CompType::Power: case CompType::Ground: out(0, 0, w); L.body = {{-2, -1}, {0, 1}}; break;
    case CompType::Splitter: { // `sel` = spacing between ends
        int f = std::max<int>(1, p.inputs), sp = std::clamp<int>(p.sel, 1, 8);
        inout(0, 0, w, "combined");
        for (int k = 0; k < f; ++k) {
            int cnt = 0;
            for (auto b : p.bitmap) cnt += (b == k);
            inout(2, sp * (k + 1), cnt);
        }
        L.body = {{0, 0}, {2, sp * f}};
        break;
    }
    case CompType::BitExtender:
        in(-4, 0, w, "in"); out(0, 0, p.width2, "out");
        L.body = {{-4, -2}, {0, 2}};
        break;

    case CompType::And: case CompType::Or: case CompType::Xor:
    case CompType::Nand: case CompType::Nor: case CompType::Xnor:
    case CompType::OddParity: case CompType::EvenParity: {
        int n = std::clamp<int>(p.inputs, 2, 32);
        out(0, 0, w);
        for (int i = 0; i < n; ++i) in(-4, -(n - 1) + 2 * i, w);
        int h = std::max(2, n);
        L.body = {{-4, -h}, {0, h}};
        break;
    }
    case CompType::Not: case CompType::Buffer: out(0, 0, w); in(-3, 0, w); L.body = {{-3, -1}, {0, 1}}; break;
    case CompType::CtrlBuffer: case CompType::CtrlInverter:
        out(0, 0, w); in(-3, 0, w); in(-2, 2, 1, "ctrl"); L.body = {{-3, -1}, {0, 1}};
        break;

    case CompType::Mux: {
        int n = 1 << p.sel, h = n / 2 + 1;
        out(0, 0, w);
        in(-2, h, p.sel, "sel");
        for (int i = 0; i < n; ++i) in(-4, plexer_offset(i, n), w, std::to_string(i));
        L.body = {{-4, -h}, {0, h}};
        break;
    }
    case CompType::Demux: case CompType::Decoder: {
        int n = 1 << p.sel, h = n / 2 + 1;
        in(-2, h, p.sel, "sel");
        if (c.type == CompType::Demux) in(-4, 0, w, "in");
        for (int i = 0; i < n; ++i) out(0, plexer_offset(i, n), c.type == CompType::Demux ? w : 1, std::to_string(i));
        L.body = {{-4, -h}, {0, h}};
        break;
    }
    case CompType::PriorityEncoder: {
        int n = 1 << p.sel, h = n / 2 + 1;
        out(0, 0, p.sel, "out"); out(0, 1, 1, "valid");
        for (int i = 0; i < n; ++i) in(-4, plexer_offset(i, n), 1, std::to_string(i));
        L.body = {{-4, -h}, {0, h}};
        break;
    }
    case CompType::BitSelector: {
        int groups = (w + p.width2 - 1) / std::max<int>(1, p.width2);
        out(0, 0, p.width2); in(-3, 0, w, "data"); in(-2, 1, std::max(1, clog2(groups)), "sel");
        L.body = {{-3, -1}, {0, 1}};
        break;
    }

    case CompType::Adder: case CompType::Subtractor: case CompType::Multiplier: case CompType::Divider:
        out(0, 0, w); in(-4, -1, w, "A"); in(-4, 1, w, "B");
        in(-2, -2, c.type == CompType::Adder || c.type == CompType::Subtractor ? 1 : w,
           c.type == CompType::Divider ? "hi" : c.type == CompType::Subtractor ? "bin" : "cin");
        out(-2, 2, c.type == CompType::Adder || c.type == CompType::Subtractor ? 1 : w,
            c.type == CompType::Divider ? "rem" : c.type == CompType::Subtractor ? "bout" : c.type == CompType::Multiplier ? "hi" : "cout");
        L.body = {{-4, -2}, {0, 2}};
        break;
    case CompType::Negator: out(0, 0, w); in(-4, 0, w); L.body = {{-4, -2}, {0, 2}}; break;
    case CompType::Comparator:
        out(0, -1, 1, ">"); out(0, 0, 1, "="); out(0, 1, 1, "<"); in(-4, -1, w, "A"); in(-4, 1, w, "B");
        L.body = {{-4, -2}, {0, 2}};
        break;
    case CompType::Shifter:
        out(0, 0, w); in(-4, -1, w, "data"); in(-4, 1, std::max(1, clog2(w)), "dist");
        L.body = {{-4, -2}, {0, 2}};
        break;
    case CompType::BitCounter: out(0, 0, clog2(u64(w) + 1)); in(-4, 0, w); L.body = {{-4, -2}, {0, 2}}; break;
    case CompType::BitFinder: // [index, present, in]
        out(0, -1, std::max(1, clog2(w)), "index"); out(0, 1, 1, "present"); in(-4, 0, w);
        L.body = {{-4, -2}, {0, 2}};
        break;

    // Flip-flops: [d1, d2?, clk, Q, nQ, set, reset]
    case CompType::DFF: case CompType::TFF:
        in(0, 1, 1, c.type == CompType::DFF ? "D" : "T"); in(0, 5, 1, "clk");
        out(4, 1, 1, "Q"); out(4, 5, 1, "~Q"); in(2, 0, 1, "set"); in(2, 6, 1, "reset");
        L.body = {{0, 0}, {4, 6}};
        break;
    case CompType::JKFF: case CompType::SRFF:
        in(0, 1, 1, c.type == CompType::JKFF ? "J" : "S"); in(0, 3, 1, c.type == CompType::JKFF ? "K" : "R");
        in(0, 5, 1, "clk"); out(4, 1, 1, "Q"); out(4, 5, 1, "~Q"); in(2, 0, 1, "set"); in(2, 6, 1, "reset");
        L.body = {{0, 0}, {4, 6}};
        break;
    case CompType::Register:
        in(0, 1, w, "D"); in(0, 3, 1, "en"); in(0, 5, 1, "clk"); out(4, 1, w, "Q"); in(2, 6, 1, "clr");
        L.body = {{0, 0}, {4, 6}};
        break;
    case CompType::Counter:
        in(0, 1, w, "D"); in(0, 3, 1, "load"); in(0, 5, 1, "en"); in(0, 7, 1, "clk");
        out(5, 1, w, "Q"); out(5, 3, 1, "carry"); in(2, 8, 1, "clr");
        L.body = {{0, 0}, {5, 8}};
        break;
    case CompType::ShiftRegister:
        in(0, 1, w, "in"); in(0, 3, 1, "shift"); in(0, 5, 1, "clk"); out(4, 1, w, "out"); in(2, 6, 1, "clr");
        L.body = {{0, 0}, {4, 6}};
        break;
    case CompType::RAM:
        in(0, 1, p.sel, "A"); in(0, 3, w, "Din"); in(0, 5, 1, "str"); in(0, 7, 1, "ld"); in(0, 9, 1, "clk");
        out(8, 1, w, "Dout"); in(4, 10, 1, "clr");
        L.body = {{0, 0}, {8, 10}};
        break;
    case CompType::ROM:
        in(0, 1, p.sel, "A"); out(8, 1, w, "D");
        L.body = {{0, 0}, {8, 6}};
        break;
    case CompType::RandomGenerator: // port order Q, clk, en, rst
        out(4, 1, w, "Q"); in(0, 5, 1, "clk"); in(0, 3, 1, "en"); in(2, 6, 1, "rst");
        L.body = {{0, 0}, {4, 6}};
        break;

    case CompType::LED: in(0, 0, 1); L.body = {{0, -1}, {2, 1}}; break;
    case CompType::SevenSeg: {
        static constexpr const char* top[] = {"g", "f", "a", "b"};
        static constexpr const char* bot[] = {"e", "d", "c", "dp"};
        // port order a,b,c,d,e,f,g,dp
        in(3, 0, 1, top[2]); in(4, 0, 1, top[3]); in(3, 7, 1, bot[2]); in(2, 7, 1, bot[1]);
        in(1, 7, 1, bot[0]); in(2, 0, 1, top[1]); in(1, 0, 1, top[0]); in(4, 7, 1, bot[3]);
        L.body = {{0, 0}, {5, 7}};
        break;
    }
    case CompType::HexDisplay: in(2, 7, 4, "value"); in(4, 7, 1, "dp"); L.body = {{0, 0}, {5, 7}}; break;
    case CompType::LedMatrix: {
        int rows = std::clamp<int>(p.inputs, 1, 32), cols = std::clamp<int>(w, 1, 32);
        for (int r = 0; r < rows; ++r) in(0, r + 1, cols, std::format("row {}", r));
        L.body = {{0, 0}, {cols + 1, rows + 1}};
        break;
    }

    case CompType::SubCircuit: {
        const Circuit* sub = nullptr;
        if (proj) if (int i = proj->find(p.sub); i >= 0) sub = &proj->circuits[i];
        int nin = 0, nout = 0;
        int bw = std::clamp(int(p.sub.size()) / 2 + 2, 4, 12);
        if (sub) {
            auto sp = sub_pins(*sub);
            nin = int(sp.ins.size()); nout = int(sp.outs.size());
            for (int i = 0; i < nin; ++i) in(0, 1 + 2 * i, sp.ins[i]->p.width, sp.ins[i]->p.label);
            for (int i = 0; i < nout; ++i) out(bw, 1 + 2 * i, sp.outs[i]->p.width, sp.outs[i]->p.label);
        }
        L.body = {{0, 0}, {bw, std::max(2, 2 * std::max(nin, nout))}};
        break;
    }
    case CompType::Text: L.body = {{0, -1}, {std::max(1, int(p.label.size()) / 2), 0}}; break;
    case CompType::Count: break;
    }
    return L;
}

} // namespace vs
