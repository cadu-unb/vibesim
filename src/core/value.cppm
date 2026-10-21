// 4-state multi-bit logic value.
//
// Two bit-planes per value (up to 64 bits):
//   x=0 v=0 -> 0      x=0 v=1 -> 1
//   x=1 v=0 -> Z      x=1 v=1 -> E (error / conflict)
// so every gate evaluates all bits of a bus with a handful of bitwise ops.
export module vs.value;
import std;

export namespace vs {

using u64 = std::uint64_t;
using u32 = std::uint32_t;
using u16 = std::uint16_t;
using u8 = std::uint8_t;
using i32 = std::int32_t;
using i64 = std::int64_t;

constexpr u64 width_mask(int w) { return w >= 64 ? ~0ull : ((1ull << w) - 1); }

struct Value {
    u64 v = 0, x = 0;
    u8 w = 1;

    static constexpr Value known(u64 bits, int w) { return {bits & width_mask(w), 0, u8(w)}; }
    static constexpr Value floating(int w) { return {0, width_mask(w), u8(w)}; }
    static constexpr Value error(int w) { return {width_mask(w), width_mask(w), u8(w)}; }

    constexpr bool fully_known() const { return x == 0; }
    constexpr bool any_error() const { return (x & v) != 0; }
    constexpr bool all_floating() const { return x == width_mask(w) && v == 0; }
    constexpr bool operator==(const Value&) const = default;

    // Single-bit state: 0, 1, 2 = Z, 3 = E
    constexpr int bit(int i) const { return int((v >> i) & 1) | int(((x >> i) & 1) << 1); }
};

// Per-wire render state codes (shared with the renderer's shader)
enum WireState : u8 { WS_ZERO = 0, WS_ONE = 1, WS_FLOAT = 2, WS_ERROR = 3, WS_BUS = 4, WS_WIDTHERR = 5, WS_NONE = 6 };

constexpr u8 wire_state(const Value& val) {
    if (val.w == 1) return u8(val.bit(0));
    if (val.any_error()) return WS_ERROR;
    if (val.all_floating()) return WS_FLOAT;
    return WS_BUS;
}

std::string format_value(const Value& val, int base = 16) {
    if (val.w == 1) {
        static constexpr const char* s[] = {"0", "1", "Z", "E"};
        return s[val.bit(0)];
    }
    if (val.x) {
        if (val.all_floating()) return std::string(val.w, 'Z');
        std::string out;
        for (int i = val.w - 1; i >= 0; --i) out += "01ZE"[val.bit(i)];
        return out;
    }
    switch (base) {
    case 2: {
        std::string out;
        for (int i = val.w - 1; i >= 0; --i) out += char('0' + ((val.v >> i) & 1));
        return out;
    }
    case 10: return std::to_string(val.v);
    default: return std::format("{:0{}x}", val.v, (val.w + 3) / 4);
    }
}

} // namespace vs
