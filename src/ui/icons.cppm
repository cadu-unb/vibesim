// Component icons as data: each icon is a list of drawing primitives on a 16x16 grid.
// No ImGui here, so headless tests can link it; vs.ui turns the primitives into draw calls
// and picks the theme colours.
export module vs.icons;
import std;
import vs.value;
import vs.util;
import vs.types;

export namespace vs {

// Side of the icon grid, in grid units. Everything an icon draws stays inside [0, kIconGrid].
constexpr float kIconGrid = 16.f;

// Colour of a primitive, resolved against the current theme when drawn.
enum class IconRole : std::uint8_t {
    Stroke, // theme text colour
    Green,
    Red,
    Amber,
    Fill,   // body fill
};

enum class IconShape : std::uint8_t { Line, Polyline, Rect, Circle, Arc, Text };

// One drawing primitive. `v` holds `n` numbers whose meaning depends on `shape`
// (grid units, y grows downwards; angles in degrees, 0 = +x, 90 = +y):
//   Line      x0 y0 x1 y1
//   Polyline  x y pairs, n / 2 points
//   Rect      x0 y0 x1 y1 corner_radius
//   Circle    cx cy r
//   Arc       cx cy r angle0 angle1
//   Text      cx cy height   (`text` centred on cx, cy)
struct IconPrim {
    static constexpr std::size_t kMaxValues = 16; // 8 polyline points

    IconShape shape = IconShape::Line;
    IconRole role = IconRole::Stroke;
    bool filled = false; // Rect, Circle and closed Polyline: fill instead of outline
    bool closed = false; // Polyline: join the last point to the first
    std::uint8_t n = 0;
    std::array<float, kMaxValues> v{};
    const char* text = "";

    friend constexpr bool operator==(const IconPrim& a, const IconPrim& b) {
        return a.shape == b.shape && a.role == b.role && a.filled == b.filled && a.closed == b.closed && a.n == b.n &&
               a.v == b.v && std::string_view(a.text) == std::string_view(b.text);
    }
};

// Bounding box of what a primitive draws, in grid units (stroke width not included).
struct IconExtent {
    float x0, y0, x1, y1;
};

} // namespace vs

namespace vs::detail {

constexpr IconPrim prim(IconShape shape, std::initializer_list<float> values, IconRole role, bool filled = false, bool closed = false,
                        const char* text = "") {
    IconPrim p{.shape = shape, .role = role, .filled = filled, .closed = closed, .text = text};
    for (float f : values) p.v[p.n++] = f;
    return p;
}
constexpr IconPrim line(float x0, float y0, float x1, float y1, IconRole role = IconRole::Stroke) {
    return prim(IconShape::Line, {x0, y0, x1, y1}, role);
}
constexpr IconPrim polyline(std::initializer_list<float> xy, IconRole role = IconRole::Stroke) {
    return prim(IconShape::Polyline, xy, role);
}
constexpr IconPrim polygon(std::initializer_list<float> xy, bool filled = false, IconRole role = IconRole::Stroke) {
    return prim(IconShape::Polyline, xy, role, filled, true);
}
constexpr IconPrim rect(float x0, float y0, float x1, float y1, float radius = 0, bool filled = false, IconRole role = IconRole::Stroke) {
    return prim(IconShape::Rect, {x0, y0, x1, y1, radius}, role, filled);
}
constexpr IconPrim circle(float cx, float cy, float r, bool filled = false, IconRole role = IconRole::Stroke) {
    return prim(IconShape::Circle, {cx, cy, r}, role, filled);
}
constexpr IconPrim arc(float cx, float cy, float r, float deg0, float deg1, IconRole role = IconRole::Stroke) {
    return prim(IconShape::Arc, {cx, cy, r, deg0, deg1}, role);
}
constexpr IconPrim text(float cx, float cy, float height, const char* s, IconRole role = IconRole::Stroke) {
    return prim(IconShape::Text, {cx, cy, height}, role, false, false, s);
}

// Gate building blocks. `x` is the left edge of the body, so the negated variants can
// shift the same shape left and make room for the output bubble.

// AND body: flat back, 10 wide, round front.
constexpr IconPrim and_back(float x) { return polyline({x + 5, 3, x, 3, x, 13, x + 5, 13}); }
constexpr IconPrim and_front(float x) { return arc(x + 5, 8, 5, -90, 90); }

// OR body: back curved inwards, two arcs meeting in a point at (x + 11, 8).
constexpr IconPrim or_back(float x) { return polyline({x + 3, 3, x, 3, x + 1.1f, 5.5f, x + 1.5f, 8, x + 1.1f, 10.5f, x, 13, x + 3, 13}); }
constexpr IconPrim or_top(float x) { return arc(x + 3, 11.9f, 8.9f, -90, -26); }
constexpr IconPrim or_bottom(float x) { return arc(x + 3, 4.1f, 8.9f, 26, 90); }
// The extra, detached back curve of XOR; `x` is its left edge.
constexpr IconPrim xor_curve(float x) { return polyline({x, 3, x + 1.1f, 5.5f, x + 1.5f, 8, x + 1.1f, 10.5f, x, 13}); }

// Buffer triangle pointing right, tip at (x + 9, 8).
constexpr IconPrim triangle(float x) { return polygon({x, 3, x, 13, x + 9, 8}); }
// Control line entering the triangle's lower edge from below.
constexpr IconPrim control(float x) { return line(x + 4.5f, 15, x + 4.5f, 10.5f); }

// Output bubble centred on (cx, 8).
constexpr IconPrim bubble(float cx, float r = 1.4f) { return circle(cx, 8, r); }

constexpr auto G = IconRole::Green;

// ---- Wiring ----
constexpr IconPrim kPinIn[] = {rect(3, 3, 13, 13), circle(8, 8, 2.5f, true, G)};
constexpr IconPrim kPinOut[] = {circle(8, 8, 5.5f), circle(8, 8, 2.5f, true, G)};
constexpr IconPrim kConstant[] = {text(8, 8, 14, "1", G)};
constexpr IconPrim kClock[] = {rect(1.5f, 3, 14.5f, 13),
                               polyline({3.5f, 10.5f, 3.5f, 5.5f, 6.5f, 5.5f, 6.5f, 10.5f, 9.5f, 10.5f, 9.5f, 5.5f, 12.5f, 5.5f, 12.5f, 10.5f})};
constexpr IconPrim kSplitter[] = {line(4, 3, 4, 13), line(4, 3, 13, 3), line(4, 8, 13, 8), line(4, 13, 13, 13)};
constexpr IconPrim kTunnel[] = {polygon({1.5f, 8, 5.5f, 4, 14.5f, 4, 14.5f, 12, 5.5f, 12})};
constexpr IconPrim kProbe[] = {rect(5, 4.5f, 15, 11.5f, 3.5f), line(1, 8, 5, 8)};
constexpr IconPrim kPullResistor[] = {polyline({1, 8, 3, 8, 4.5f, 4.5f, 7, 11.5f, 9.5f, 4.5f, 12, 11.5f, 13.5f, 8, 15, 8})};
constexpr IconPrim kPower[] = {line(8, 14.5f, 8, 7), polygon({8, 1.5f, 4, 7, 12, 7})};
constexpr IconPrim kGround[] = {line(8, 1.5f, 8, 8), line(2.5f, 8, 13.5f, 8), line(4.5f, 11, 11.5f, 11), line(6.5f, 14, 9.5f, 14)};
constexpr IconPrim kBitExtender[] = {polygon({2.5f, 5.5f, 13.5f, 2, 13.5f, 14, 2.5f, 10.5f})};

// ---- Gates ----
constexpr IconPrim kAnd[] = {and_back(3), and_front(3)};
constexpr IconPrim kOr[] = {or_back(2.5f), or_top(2.5f), or_bottom(2.5f)};
constexpr IconPrim kNot[] = {triangle(2), bubble(12.4f)};
constexpr IconPrim kXor[] = {xor_curve(2), or_back(4), or_top(4), or_bottom(4)};
constexpr IconPrim kNand[] = {and_back(1.5f), and_front(1.5f), bubble(12.9f)};
constexpr IconPrim kNor[] = {or_back(1), or_top(1), or_bottom(1), bubble(13.4f)};
constexpr IconPrim kXnor[] = {xor_curve(0.6f), or_back(2.2f), or_top(2.2f), or_bottom(2.2f), bubble(14.5f, 1.3f)};
constexpr IconPrim kBuffer[] = {triangle(3.5f)};
constexpr IconPrim kCtrlBuffer[] = {triangle(3.5f), control(3.5f)};
constexpr IconPrim kCtrlInverter[] = {triangle(2), bubble(12.4f), control(2)};

} // namespace vs::detail

export namespace vs {

// Return the primitives of a component type's icon; empty when the type has no icon yet.
std::span<const IconPrim> icon_of(CompType t) {
    using namespace detail;
    switch (t) {
    case CompType::PinIn: return kPinIn;
    case CompType::PinOut: return kPinOut;
    case CompType::Constant: return kConstant;
    case CompType::Clock: return kClock;
    case CompType::Splitter: return kSplitter;
    case CompType::Tunnel: return kTunnel;
    case CompType::Probe: return kProbe;
    case CompType::PullResistor: return kPullResistor;
    case CompType::Power: return kPower;
    case CompType::Ground: return kGround;
    case CompType::BitExtender: return kBitExtender;
    case CompType::And: return kAnd;
    case CompType::Or: return kOr;
    case CompType::Not: return kNot;
    case CompType::Xor: return kXor;
    case CompType::Nand: return kNand;
    case CompType::Nor: return kNor;
    case CompType::Xnor: return kXnor;
    case CompType::Buffer: return kBuffer;
    case CompType::CtrlBuffer: return kCtrlBuffer;
    case CompType::CtrlInverter: return kCtrlInverter;
    default: return {};
    }
}

// Compute the bounding box of what `p` draws. Arcs are measured along the curve, so a
// centre may sit anywhere as long as the visible part stays on the grid. Text is
// estimated as `height` tall and 0.6 * height wide per character.
IconExtent icon_extent(const IconPrim& p) {
    const auto& v = p.v;
    switch (p.shape) {
    case IconShape::Circle: return {v[0] - v[2], v[1] - v[2], v[0] + v[2], v[1] + v[2]};
    case IconShape::Text: {
        const float hw = 0.3f * v[2] * float(std::string_view(p.text).size()), hh = 0.5f * v[2];
        return {v[0] - hw, v[1] - hh, v[0] + hw, v[1] + hh};
    }
    case IconShape::Arc: {
        IconExtent e{1e9f, 1e9f, -1e9f, -1e9f};
        const int steps = 64;
        for (int i = 0; i <= steps; ++i) {
            const float a = (v[3] + (v[4] - v[3]) * float(i) / float(steps)) * std::numbers::pi_v<float> / 180.f;
            const float x = v[0] + v[2] * std::cos(a), y = v[1] + v[2] * std::sin(a);
            e = {std::min(e.x0, x), std::min(e.y0, y), std::max(e.x1, x), std::max(e.y1, y)};
        }
        return e;
    }
    default: { // Line, Polyline, Rect: x y pairs (a Rect's 5th value is its corner radius)
        IconExtent e{1e9f, 1e9f, -1e9f, -1e9f};
        for (int i = 0; i + 1 < p.n; i += 2)
            e = {std::min(e.x0, v[i]), std::min(e.y0, v[i + 1]), std::max(e.x1, v[i]), std::max(e.y1, v[i + 1])};
        return e;
    }
    }
}

} // namespace vs
