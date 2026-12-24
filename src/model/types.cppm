// Core document types: components, wires, circuits, project.
export module vs.types;
import std;
import vs.value;
import vs.util;

export namespace vs {

enum class CompType : u8 {
    // Wiring
    PinIn, PinOut, Constant, Clock, Splitter, Tunnel, Probe, PullResistor, Power, Ground, BitExtender,
    // Gates
    And, Or, Not, Xor, Nand, Nor, Xnor, Buffer, CtrlBuffer, CtrlInverter, OddParity, EvenParity,
    // Plexers
    Mux, Demux, Decoder, PriorityEncoder, BitSelector,
    // Arithmetic
    Adder, Subtractor, Multiplier, Divider, Negator, Comparator, Shifter, BitCounter, BitFinder,
    // Memory
    DFF, TFF, JKFF, SRFF, Register, Counter, ShiftRegister, RAM, ROM, RandomGenerator,
    // I/O
    Button, LED, SevenSeg, HexDisplay, LedMatrix,
    // Misc
    SubCircuit, Text,
    Count
};

struct Props {
    u8 width = 1;    // data bit width
    u8 inputs = 2;   // gate inputs / splitter fanout / shift stages / matrix rows
    u8 sel = 1;      // select bits (plexers) / address bits (memories)
    u8 width2 = 8;   // bit extender output width / bit selector output width / matrix cols
    u8 mode = 0;     // per-type option (see registry)
    u32 negate = 0;  // gate input negation mask
    u64 value = 0;   // constant value, pin state, counter max, random generator seed (0 = pick one per run)
    u32 hi = 1, lo = 1;      // clock high/low durations in ticks
    u32 color = 0xff3a3aff;  // LED / text color, 0xRRGGBBAA
    std::string label;
    std::string sub;          // subcircuit name
    std::vector<u8> bitmap;   // splitter: combined bit -> end index (255 = unconnected)
    std::vector<u64> data;    // ROM / RAM initial contents
    bool operator==(const Props&) const = default;
};

struct Component {
    u32 uid = 0;
    CompType type = CompType::And;
    Vec2i pos;
    u8 facing = 0;
    Props p;
    bool operator==(const Component&) const = default;
};

struct Wire {
    Vec2i a, b; // axis-aligned, normalized so a <= b
    bool operator==(const Wire&) const = default;
    bool horizontal() const { return a.y == b.y; }
    // True if p lies on the segment (including endpoints)
    bool contains(Vec2i p) const {
        return a.y == b.y ? (p.y == a.y && p.x >= a.x && p.x <= b.x)
                          : (p.x == a.x && p.y >= a.y && p.y <= b.y);
    }
    bool interior(Vec2i p) const { return contains(p) && p != a && p != b; }
    static Wire make(Vec2i p, Vec2i q) { return p <= q ? Wire{p, q} : Wire{q, p}; }
};

struct Circuit {
    std::string name;
    std::vector<Component> comps;
    std::vector<Wire> wires;
    u32 next_uid = 1;
    u64 rev = 0; // bumped on every edit; drives cache rebuilds and recompiles

    u32 add(Component c) { c.uid = next_uid++; comps.push_back(std::move(c)); return comps.back().uid; }
    Component* find(u32 uid) {
        for (auto& c : comps) if (c.uid == uid) return &c;
        return nullptr;
    }
};

struct Project {
    std::vector<Circuit> circuits; // circuits[main] is the simulated top level
    int main = 0;
    u64 rev = 0;
    int find(std::string_view name) const {
        for (int i = 0; i < int(circuits.size()); ++i) if (circuits[i].name == name) return i;
        return -1;
    }
};

enum class PortDir : u8 { In, Out, InOut };

struct Port {
    Vec2i off;  // local offset (facing east), rotated by facing when placed
    u8 width = 1;
    PortDir dir = PortDir::In;
    std::string name;
};

struct Layout {
    std::vector<Port> ports;
    Rect body; // local bounds (facing east)
};

} // namespace vs
