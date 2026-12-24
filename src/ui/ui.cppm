// User interface: theme, fonts, dock layout, canvas widget + overlays,
// component palette, properties, hex editor, timing view, status bar.
module;
#include <cstdio> // snprintf: avoids GCC 15.2 ICE (nonnull_arg_p) when only reached via import std
#include <imgui.h>
#include <imgui_internal.h>
export module vs.ui;
import std;
import vs.model;
import vs.sim;
import vs.editor;
import vs.io;
import vs.render;
import vs.scene;
import vs.icons;

namespace vs::fonts {
const unsigned char inter_regular[] = {
#embed "../../third_party/fonts/Inter-Regular.ttf"
};
const unsigned char inter_semibold[] = {
#embed "../../third_party/fonts/Inter-SemiBold.ttf"
};
const unsigned char mono[] = {
#embed "../../third_party/fonts/JetBrainsMono-Regular.ttf"
};
} // namespace vs::fonts

export namespace vs {

enum class Request { New, Open, Save, SaveAs, ExportPng, Quit, LoadMemory, SaveMemory, Minimize, Maximize };

struct TraceRow {
    std::string name;
    u32 port;  // global SimPort index
    u8 width;
};

// Screen rectangle (window pixels) of a named click target, see Workspace::targets.
struct TargetRect {
    ImVec2 min, max;
};

struct Workspace {
    Editor ed;
    SimThread sim;
    CanvasRenderer canvas;
    Scene scene;
    Camera cam;
    std::shared_ptr<const Netlist> nl; // compiled from ed.proj at compiled_rev
    u64 compiled_rev = ~0ull, generation = 0;
    int view_inst = -1;                // netlist instance shown in the canvas, -1 = not live
    bool scene_dirty = true;
    std::vector<u8> wire_states;
    const Snapshot* snap = nullptr;
    std::vector<TraceRow> trace;

    // settings / view state
    bool dark = true, grid = true, stats = false, show_timing = true, show_demo = false;
    bool running = false;
    double freq = 4.0;      // ticks per second, <= 0 = max
    float ui_scale = 1.0f;
    float fps = 0, frame_ms = 0;
    float timing_px = 14.0f; // pixels per tick in the timing view
    bool timing_follow = true;
    // pointer input
    enum ScrollMode { ScrollAuto, ScrollZooms, ScrollPans };
    int scroll_mode = ScrollAuto;
    bool touchpad_scroll = false; // this frame's wheel input came from a touchpad (set by the app)
    float pinch = 1.0f;           // pinch zoom factor this frame (set by the app)

    // popups / windows
    int edit_value_comp = -1;
    char edit_buf[40] = {};
    bool open_value_popup = false;
    int mem_comp = -1;     // RAM/ROM component index in the viewed circuit
    char mem_edit_buf[24] = {};
    i64 mem_edit_addr = -1;
    bool rename_open = false;
    int rename_index = -1;
    char rename_buf[64] = {};
    bool about_open = false; // Help > About... was picked; the dialog opens on this frame

    std::vector<Request> requests;
    ImVec2 canvas_min{}, canvas_max{};
    bool first_frame = true;
    bool fit_request = true;
    int fit_frames = 3; // re-fit during the first frames while the dock layout settles

    // Click targets by name ("tool.wire", "palette.AND", ...) drawn in the last frame, so UI
    // scripts can click widgets without pixel coordinates (`uiclick @name`). Rebuilt by
    // draw_ui every frame; only what is on screen is in it.
    std::unordered_map<std::string, TargetRect> targets;
};

// Register the screen rectangle `min`..`max` as the click target `name` for this frame.
void mark_target(Workspace& ws, std::string name, ImVec2 min, ImVec2 max) {
    ws.targets.insert_or_assign(std::move(name), TargetRect{min, max});
}

// Register the last ImGui item drawn as the click target `name` for this frame.
// Call it right after the item. An item scrolled out of view is not registered, so a
// script gets "unknown target" instead of a click that lands on something else.
void mark_target(Workspace& ws, std::string name) {
    if (ImGui::IsItemVisible()) mark_target(ws, std::move(name), ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
}

struct UiColors {
    ImU32 sel, hover, ghost, text, text_dim, err, val[7], led_off, seg_off, accent;
};

UiColors g_col;
ImFont* g_font_ui = nullptr;
ImFont* g_font_bold = nullptr;
ImFont* g_font_mono = nullptr;
CanvasPalette g_canvas_pal;
ScenePalette g_scene_pal;

ImVec4 hex(u32 rgb, float a = 1.f) {
    return ImVec4(float((rgb >> 16) & 255) / 255.f, float((rgb >> 8) & 255) / 255.f, float(rgb & 255) / 255.f, a);
}
Rgba rgba(u32 rgb, float a = 1.f) { auto v = hex(rgb, a); return {v.x, v.y, v.z, v.w}; }
ImU32 col32(u32 rgb, int a = 255) { return IM_COL32((rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255, a); }
u32 fill32(u32 rgb) { return pack_rgba(u8(rgb >> 16), u8(rgb >> 8), u8(rgb)); }

void load_fonts(float scale) {
    ImGuiIO& io = ImGui::GetIO();
    io.Fonts->Clear();
    ImFontConfig cfg;
    cfg.FontDataOwnedByAtlas = false;
    cfg.OversampleH = 2;
    g_font_ui = io.Fonts->AddFontFromMemoryTTF((void*)fonts::inter_regular, int(sizeof fonts::inter_regular), 15.f, &cfg);
    g_font_bold = io.Fonts->AddFontFromMemoryTTF((void*)fonts::inter_semibold, int(sizeof fonts::inter_semibold), 15.f, &cfg);
    g_font_mono = io.Fonts->AddFontFromMemoryTTF((void*)fonts::mono, int(sizeof fonts::mono), 14.f, &cfg);
    io.FontDefault = g_font_ui;
    ImGui::GetStyle().FontScaleDpi = scale;
}

void apply_theme(bool dark, float scale) {
    ImGuiStyle& st = ImGui::GetStyle();
    st = ImGuiStyle();
    st.WindowRounding = 6; st.ChildRounding = 6; st.FrameRounding = 5; st.PopupRounding = 6;
    st.ScrollbarRounding = 8; st.GrabRounding = 4; st.TabRounding = 5;
    st.WindowPadding = {10, 10}; st.FramePadding = {8, 5}; st.ItemSpacing = {8, 6}; st.ItemInnerSpacing = {6, 4};
    st.WindowBorderSize = 1; st.FrameBorderSize = 0; st.PopupBorderSize = 1; st.TabBorderSize = 0;
    st.ScrollbarSize = 12; st.GrabMinSize = 10; st.IndentSpacing = 14;
    st.DockingSeparatorSize = 2;
    st.WindowMenuButtonPosition = ImGuiDir_None;
    st.SeparatorTextBorderSize = 1;
    st.FontSizeBase = 15.f;
    st.FontScaleDpi = scale;

    ImVec4* c = st.Colors;
    const u32 accent = 0x4c8dff;
    if (dark) {
        const u32 bg0 = 0x16171b, bg1 = 0x1d1e23, bg2 = 0x24262c, bg3 = 0x2d3038, bg4 = 0x383c46, txt = 0xe4e6eb;
        c[ImGuiCol_Text] = hex(txt);
        c[ImGuiCol_TextDisabled] = hex(0x8b909c);
        c[ImGuiCol_WindowBg] = hex(bg1);
        c[ImGuiCol_ChildBg] = hex(bg1, 0);
        c[ImGuiCol_PopupBg] = hex(bg2, 0.98f);
        c[ImGuiCol_Border] = hex(0x30333b);
        c[ImGuiCol_BorderShadow] = hex(0, 0);
        c[ImGuiCol_FrameBg] = hex(bg2);
        c[ImGuiCol_FrameBgHovered] = hex(bg3);
        c[ImGuiCol_FrameBgActive] = hex(bg4);
        c[ImGuiCol_TitleBg] = hex(bg0);
        c[ImGuiCol_TitleBgActive] = hex(bg0);
        c[ImGuiCol_TitleBgCollapsed] = hex(bg0);
        c[ImGuiCol_MenuBarBg] = hex(bg0);
        c[ImGuiCol_ScrollbarBg] = hex(bg1, 0);
        c[ImGuiCol_ScrollbarGrab] = hex(bg4);
        c[ImGuiCol_ScrollbarGrabHovered] = hex(0x4a4f5c);
        c[ImGuiCol_ScrollbarGrabActive] = hex(0x5a6070);
        c[ImGuiCol_CheckMark] = hex(accent);
        c[ImGuiCol_SliderGrab] = hex(accent, 0.8f);
        c[ImGuiCol_SliderGrabActive] = hex(accent);
        c[ImGuiCol_Button] = hex(bg3);
        c[ImGuiCol_ButtonHovered] = hex(bg4);
        c[ImGuiCol_ButtonActive] = hex(accent, 0.6f);
        c[ImGuiCol_Header] = hex(accent, 0.22f);
        c[ImGuiCol_HeaderHovered] = hex(accent, 0.32f);
        c[ImGuiCol_HeaderActive] = hex(accent, 0.45f);
        c[ImGuiCol_Separator] = hex(0x30333b);
        c[ImGuiCol_SeparatorHovered] = hex(accent, 0.6f);
        c[ImGuiCol_SeparatorActive] = hex(accent);
        c[ImGuiCol_ResizeGrip] = hex(accent, 0.15f);
        c[ImGuiCol_ResizeGripHovered] = hex(accent, 0.5f);
        c[ImGuiCol_ResizeGripActive] = hex(accent, 0.8f);
        c[ImGuiCol_Tab] = hex(bg0);
        c[ImGuiCol_TabHovered] = hex(bg3);
        c[ImGuiCol_TabSelected] = hex(bg1);
        c[ImGuiCol_TabSelectedOverline] = hex(accent);
        c[ImGuiCol_TabDimmed] = hex(bg0);
        c[ImGuiCol_TabDimmedSelected] = hex(bg1);
        c[ImGuiCol_TabDimmedSelectedOverline] = hex(0x30333b);
        c[ImGuiCol_DockingPreview] = hex(accent, 0.5f);
        c[ImGuiCol_DockingEmptyBg] = hex(bg0);
        c[ImGuiCol_TableHeaderBg] = hex(bg2);
        c[ImGuiCol_TableBorderStrong] = hex(0x30333b);
        c[ImGuiCol_TableBorderLight] = hex(0x292b31);
        c[ImGuiCol_TableRowBgAlt] = hex(0xffffff, 0.02f);
        c[ImGuiCol_TextSelectedBg] = hex(accent, 0.35f);
        c[ImGuiCol_NavCursor] = hex(accent);
        c[ImGuiCol_ModalWindowDimBg] = hex(0, 0.5f);

        g_canvas_pal.bg = rgba(0x15161a);
        g_canvas_pal.grid = rgba(0x40444f);
        g_canvas_pal.outline = rgba(0xc9ccd6);
        const u32 wires[8] = {0x2a7a3e, 0x52f07a, 0x4c8dff, 0xff4d4d, 0xc4c8d4, 0xffa21c, 0x7d8290, 0x7d8290};
        for (int i = 0; i < 8; ++i) g_canvas_pal.wire[i] = rgba(wires[i]);
        g_scene_pal = {fill32(0x22242b), fill32(0x101114), fill32(0x15161a), line_rgba(0x8b, 0x90, 0x9c)};
        g_col = {col32(accent), col32(accent, 110), col32(0xc9ccd6, 120), col32(txt), col32(0x8b909c), col32(0xff4d4d),
                 {col32(0x3fae5c), col32(0x52f07a), col32(0x4c8dff), col32(0xff4d4d), col32(txt), col32(0xffa21c), col32(0x8b909c)},
                 col32(0x3a2222), col32(0x2a2b30), col32(accent)};
    } else {
        const u32 bg0 = 0xe9eaee, bg1 = 0xf6f6f8, bg2 = 0xffffff, bg3 = 0xe2e4ea, bg4 = 0xd3d6de, txt = 0x1d1f24;
        c[ImGuiCol_Text] = hex(txt);
        c[ImGuiCol_TextDisabled] = hex(0x7a7f8a);
        c[ImGuiCol_WindowBg] = hex(bg1);
        c[ImGuiCol_ChildBg] = hex(bg1, 0);
        c[ImGuiCol_PopupBg] = hex(bg2, 0.98f);
        c[ImGuiCol_Border] = hex(0xd5d8df);
        c[ImGuiCol_BorderShadow] = hex(0, 0);
        c[ImGuiCol_FrameBg] = hex(bg2);
        c[ImGuiCol_FrameBgHovered] = hex(bg3);
        c[ImGuiCol_FrameBgActive] = hex(bg4);
        c[ImGuiCol_TitleBg] = hex(bg0);
        c[ImGuiCol_TitleBgActive] = hex(bg0);
        c[ImGuiCol_TitleBgCollapsed] = hex(bg0);
        c[ImGuiCol_MenuBarBg] = hex(bg0);
        c[ImGuiCol_ScrollbarBg] = hex(bg1, 0);
        c[ImGuiCol_ScrollbarGrab] = hex(0xc8ccd4);
        c[ImGuiCol_ScrollbarGrabHovered] = hex(0xb4b9c3);
        c[ImGuiCol_ScrollbarGrabActive] = hex(0x9ea4b0);
        c[ImGuiCol_CheckMark] = hex(accent);
        c[ImGuiCol_SliderGrab] = hex(accent, 0.8f);
        c[ImGuiCol_SliderGrabActive] = hex(accent);
        c[ImGuiCol_Button] = hex(bg3);
        c[ImGuiCol_ButtonHovered] = hex(bg4);
        c[ImGuiCol_ButtonActive] = hex(accent, 0.5f);
        c[ImGuiCol_Header] = hex(accent, 0.16f);
        c[ImGuiCol_HeaderHovered] = hex(accent, 0.24f);
        c[ImGuiCol_HeaderActive] = hex(accent, 0.36f);
        c[ImGuiCol_Separator] = hex(0xd5d8df);
        c[ImGuiCol_SeparatorHovered] = hex(accent, 0.6f);
        c[ImGuiCol_SeparatorActive] = hex(accent);
        c[ImGuiCol_ResizeGrip] = hex(accent, 0.15f);
        c[ImGuiCol_ResizeGripHovered] = hex(accent, 0.5f);
        c[ImGuiCol_ResizeGripActive] = hex(accent, 0.8f);
        c[ImGuiCol_Tab] = hex(bg0);
        c[ImGuiCol_TabHovered] = hex(bg3);
        c[ImGuiCol_TabSelected] = hex(bg1);
        c[ImGuiCol_TabSelectedOverline] = hex(accent);
        c[ImGuiCol_TabDimmed] = hex(bg0);
        c[ImGuiCol_TabDimmedSelected] = hex(bg1);
        c[ImGuiCol_TabDimmedSelectedOverline] = hex(0xd5d8df);
        c[ImGuiCol_DockingPreview] = hex(accent, 0.4f);
        c[ImGuiCol_DockingEmptyBg] = hex(bg0);
        c[ImGuiCol_TableHeaderBg] = hex(bg3);
        c[ImGuiCol_TableBorderStrong] = hex(0xd5d8df);
        c[ImGuiCol_TableBorderLight] = hex(0xe4e6eb);
        c[ImGuiCol_TableRowBgAlt] = hex(0, 0.025f);
        c[ImGuiCol_TextSelectedBg] = hex(accent, 0.3f);
        c[ImGuiCol_NavCursor] = hex(accent);
        c[ImGuiCol_ModalWindowDimBg] = hex(0, 0.3f);

        g_canvas_pal.bg = rgba(0xfbfbfa);
        g_canvas_pal.grid = rgba(0xb9bcc4);
        g_canvas_pal.outline = rgba(0x23252b);
        const u32 wires[8] = {0x0b6b1f, 0x16c43a, 0x2563eb, 0xdc2626, 0x23252b, 0xe07b00, 0x9aa0ac, 0x9aa0ac};
        for (int i = 0; i < 8; ++i) g_canvas_pal.wire[i] = rgba(wires[i]);
        g_scene_pal = {fill32(0xffffff), fill32(0x2a2b30), fill32(0xffffff), line_rgba(0x80, 0x85, 0x90)};
        g_col = {col32(accent), col32(accent, 110), col32(0x23252b, 110), col32(txt), col32(0x7a7f8a), col32(0xdc2626),
                 {col32(0x0b6b1f), col32(0x16a834), col32(0x2563eb), col32(0xdc2626), col32(txt), col32(0xe07b00), col32(0x7a7f8a)},
                 col32(0x4a2a2a), col32(0x3a3b40), col32(accent)};
    }
    st.ScaleAllSizes(scale);
}

} // namespace vs

namespace vs {

// ---------------------------------------------------------------------------
// helpers

const char* kFacingNames[] = {"East", "South", "West", "North"};

struct View {
    Workspace& ws;
    ImVec2 origin;
    double zoom; // points per unit
    ImVec2 to_screen(float x, float y) const {
        return {origin.x + float((x - ws.cam.x) * zoom), origin.y + float((y - ws.cam.y) * zoom)};
    }
    ImVec2 to_screen(Pt p) const { return to_screen(p.x, p.y); }
    ImVec2 to_screen(Vec2i p) const { return to_screen(float(p.x), float(p.y)); }
    Vec2d to_world(ImVec2 s) const { return {ws.cam.x + (s.x - origin.x) / zoom, ws.cam.y + (s.y - origin.y) / zoom}; }
};

// True when the canvas shows a simulated instance whose netlist matches the current document
// (an edit earlier in this frame invalidates comp/port indices until the next compile).
bool live(const Workspace& ws) {
    return ws.view_inst >= 0 && ws.nl && ws.compiled_rev == ws.ed.proj.rev && ws.snap && ws.snap->nl == ws.nl &&
           ws.snap->words.size() == ws.nl->nwords;
}

std::optional<Value> port_value(const Workspace& ws, u32 comp, u32 port) {
    if (!live(ws)) return std::nullopt;
    const Instance& I = ws.nl->instances[ws.view_inst];
    if (comp >= I.comp_port.size()) return std::nullopt;
    return read_port(*ws.nl, ws.nl->ports[I.comp_port[comp] + port], ws.snap->words.data());
}

export i32 sim_index(const Workspace& ws, u32 comp) {
    if (!ws.nl || ws.view_inst < 0 || ws.compiled_rev != ws.ed.proj.rev) return -1;
    const Instance& I = ws.nl->instances[ws.view_inst];
    return comp < I.comp_sim.size() ? I.comp_sim[comp] : -1;
}

ImU32 value_color(const Value& v) {
    return g_col.val[std::min<int>(wire_state(v), 6)];
}

void text_world(const View& v, ImFont* font, float size_units, Pt p, float align_x, float align_y, ImU32 col, std::string_view s,
                float min_px = 5.5f) {
    float px = float(size_units * v.zoom);
    if (px < min_px || s.empty()) return;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    ImGui::PushFont(font, px);
    ImVec2 sz = ImGui::CalcTextSize(s.data(), s.data() + s.size());
    ImGui::PopFont();
    ImVec2 at = v.to_screen(p);
    at.x -= sz.x * align_x;
    at.y -= sz.y * align_y;
    dl->AddText(font, px, at, col, s.data(), s.data() + s.size());
}

std::string short_hex(u64 v, int w) { return std::format("{:0{}x}", v, std::max(1, (w + 3) / 4)); }

// ---------------------------------------------------------------------------
// canvas overlays: values, displays, labels, selection, previews

void draw_seven_seg(const View& v, const Component& c, u32 segs, ImU32 on, ImU32 off) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    struct S { float x0, y0, x1, y1; };
    static constexpr S seg[7] = {
        {1.45f, 1.1f, 3.35f, 1.1f}, {3.6f, 1.35f, 3.6f, 3.3f}, {3.6f, 3.75f, 3.6f, 5.65f}, {1.45f, 5.9f, 3.35f, 5.9f},
        {1.2f, 3.75f, 1.2f, 5.65f}, {1.2f, 1.35f, 1.2f, 3.3f}, {1.45f, 3.5f, 3.35f, 3.5f}};
    const float th = float(0.42 * v.zoom);
    for (int i = 0; i < 7; ++i) {
        bool lit = (segs >> i) & 1;
        dl->AddLine(v.to_screen(world(c, seg[i].x0, seg[i].y0)), v.to_screen(world(c, seg[i].x1, seg[i].y1)), lit ? on : off, th);
    }
    bool dp = (segs >> 7) & 1;
    dl->AddCircleFilled(v.to_screen(world(c, 4.25f, 5.95f)), float(0.28 * v.zoom), dp ? on : off);
}

constexpr u8 kHexSegs[16] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F, 0x77, 0x7C, 0x39, 0x5E, 0x79, 0x71};

ImU32 rgba_to_im(u32 rgba_prop, int alpha = -1) {
    return IM_COL32((rgba_prop >> 24) & 255, (rgba_prop >> 16) & 255, (rgba_prop >> 8) & 255, alpha >= 0 ? alpha : int(rgba_prop & 255));
}

void draw_component_overlay(Workspace& ws, const View& v, u32 ci, const Component& c, const Layout& L, const Rect& wb) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float z = float(v.zoom);
    auto pv = [&](u32 port) { return port_value(ws, ci, port); };
    const Rect& b = L.body;
    const Pt center = world(c, 0.5f * float(b.min.x + b.max.x), 0.5f * float(b.min.y + b.max.y));
    const bool boxy = !(is_gate(c.type) || c.type == CompType::Not || c.type == CompType::Buffer || c.type == CompType::CtrlBuffer ||
                        c.type == CompType::CtrlInverter || c.type == CompType::Splitter || c.type == CompType::Tunnel ||
                        c.type == CompType::Power || c.type == CompType::Ground || c.type == CompType::PullResistor ||
                        c.type == CompType::Text || c.type == CompType::Constant || c.type == CompType::LED);

    switch (c.type) {
    case CompType::PinIn: case CompType::PinOut: case CompType::Probe: {
        auto val = pv(0);
        std::string s;
        ImU32 col = g_col.text_dim;
        if (val) { s = c.type == CompType::Probe || val->w > 1 ? format_value(*val) : format_value(*val); col = value_color(*val); }
        else if (c.type == CompType::PinIn) s = c.p.width == 1 ? std::to_string(c.p.value & 1) : short_hex(c.p.value, c.p.width);
        else s = "?";
        if (val && val->w > 1 && val->x == 0) col = g_col.text;
        text_world(v, g_font_mono, 1.25f, center, 0.5f, 0.5f, col, s);
        break;
    }
    case CompType::Constant: {
        int w = c.p.width;
        text_world(v, g_font_mono, 1.3f, center, 0.5f, 0.5f, g_col.val[c.p.value & 1 && w == 1 ? 1 : (w == 1 ? 0 : 4)],
                   w == 1 ? std::to_string(c.p.value & 1) : short_hex(c.p.value & width_mask(w), w));
        break;
    }
    case CompType::LED: {
        auto val = pv(0);
        bool on = val && val->bit(0) == 1;
        ImVec2 cc = v.to_screen(world(c, 1, 0));
        if (on) {
            dl->AddCircleFilled(cc, 1.25f * z, rgba_to_im(c.p.color, 60));
            dl->AddCircleFilled(cc, 0.82f * z, rgba_to_im(c.p.color));
        }
        break;
    }
    case CompType::Button: {
        auto val = pv(0);
        bool on = val && val->bit(0) == 1;
        ImVec2 a = v.to_screen(world(c, -1.75f, -0.75f)), q = v.to_screen(world(c, -0.25f, 0.75f));
        ImVec2 mn{std::min(a.x, q.x), std::min(a.y, q.y)}, mx{std::max(a.x, q.x), std::max(a.y, q.y)};
        dl->AddRectFilled(mn, mx, on ? g_col.accent : g_col.seg_off, 0.25f * z);
        break;
    }
    case CompType::SevenSeg: {
        u32 segs = 0;
        for (u32 i = 0; i < 8; ++i) if (auto val = pv(i); val && val->bit(0) == 1) segs |= 1u << i;
        draw_seven_seg(v, c, segs, rgba_to_im(c.p.color), g_col.seg_off);
        break;
    }
    case CompType::HexDisplay: {
        u32 segs = 0;
        auto val = pv(0);
        if (val && val->x == 0) segs = kHexSegs[val->v & 15];
        if (auto dp = pv(1); dp && dp->bit(0) == 1) segs |= 0x80;
        draw_seven_seg(v, c, segs, rgba_to_im(c.p.color), g_col.seg_off);
        break;
    }
    case CompType::LedMatrix: {
        int rows = std::clamp<int>(c.p.inputs, 1, 32), cols = std::clamp<int>(c.p.width, 1, 32);
        for (int r = 0; r < rows; ++r) {
            auto val = pv(u32(r));
            for (int j = 0; j < cols; ++j) {
                bool lit = val && val->bit(cols - 1 - j) == 1;
                dl->AddCircleFilled(v.to_screen(world(c, float(j + 1), float(r + 1))), 0.38f * z, lit ? rgba_to_im(c.p.color) : g_col.seg_off);
            }
        }
        break;
    }
    case CompType::Tunnel: {
        float l = float(b.max.x);
        text_world(v, g_font_ui, 1.1f, world(c, 0.35f + 0.5f * l, 0), 0.5f, 0.5f, g_col.text, c.p.label);
        break;
    }
    case CompType::Text:
        text_world(v, g_font_ui, 1.3f, world(c, 0, -0.5f), 0.f, 0.5f, c.p.color ? rgba_to_im(c.p.color) : g_col.text, c.p.label, 4.f);
        break;
    case CompType::SubCircuit:
        text_world(v, g_font_bold, 1.15f, Pt{center.x, float(wb.min.y) + 0.9f}, 0.5f, 0.5f, g_col.text, c.p.sub);
        break;
    case CompType::Register: case CompType::Counter: {
        text_world(v, g_font_bold, 1.0f, Pt{center.x, float(wb.min.y) + 0.9f}, 0.5f, 0.5f, g_col.text_dim, info(c.type).icon);
        if (auto q = pv(c.type == CompType::Register ? 3 : 4)) text_world(v, g_font_mono, 1.2f, center, 0.5f, 0.5f, g_col.text, format_value(*q));
        break;
    }
    case CompType::RAM: case CompType::ROM: {
        text_world(v, g_font_bold, 1.2f, Pt{center.x, center.y - 0.6f}, 0.5f, 0.5f, g_col.text, info(c.type).icon);
        text_world(v, g_font_ui, 0.9f, Pt{center.x, center.y + 0.6f}, 0.5f, 0.5f, g_col.text_dim,
                   std::format("{} x {}", 1ull << c.p.sel, c.p.width));
        break;
    }
    case CompType::OddParity: case CompType::EvenParity: // gates, so not `boxy`, but drawn as a labelled box
        text_world(v, g_font_bold, 1.1f, center, 0.5f, 0.5f, g_col.text_dim, info(c.type).icon);
        break;
    default:
        if (boxy && c.type != CompType::Clock && c.type != CompType::PinIn && c.type != CompType::PinOut && c.type != CompType::SevenSeg &&
            c.type != CompType::HexDisplay && c.type != CompType::LedMatrix && c.type != CompType::Button)
            text_world(v, g_font_bold, 1.1f, center, 0.5f, 0.5f, g_col.text_dim, info(c.type).icon);
        break;
    }

    // port names inside boxes
    if (boxy && z >= 13 && c.type != CompType::PinIn && c.type != CompType::PinOut && c.type != CompType::Probe &&
        c.type != CompType::SevenSeg && c.type != CompType::LedMatrix && c.type != CompType::Clock && c.type != CompType::Button) {
        for (auto& p : L.ports) {
            if (p.name.empty() || p.name == "clk") continue; // the clock triangle already marks clk
            Vec2i wp = to_world(c, p.off);
            float ax = 0.5f, ay = 0.5f;
            Pt at{float(wp.x), float(wp.y)};
            if (wp.x == wb.min.x) { ax = 0; at.x += 0.35f; }
            else if (wp.x == wb.max.x) { ax = 1; at.x -= 0.35f; }
            else if (wp.y == wb.min.y) { ay = 0; at.y += 0.25f; }
            else if (wp.y == wb.max.y) { ay = 1; at.y -= 0.25f; }
            else continue;
            text_world(v, g_font_ui, 0.8f, at, ax, ay, g_col.text_dim, p.name);
        }
    }

    // user label above the component
    if (!c.p.label.empty() && c.type != CompType::Tunnel && c.type != CompType::Text)
        text_world(v, g_font_ui, 1.0f, Pt{0.5f * float(wb.min.x + wb.max.x), float(wb.min.y) - 0.25f}, 0.5f, 1.0f, g_col.text, c.p.label);
}

void draw_layout_outline(const View& v, const Component& c, const Layout& L, ImU32 col, Vec2i offset = {}) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    Rect r = world_rect(c, L.body);
    ImVec2 a = v.to_screen(Vec2i{r.min.x + offset.x, r.min.y + offset.y});
    ImVec2 q = v.to_screen(Vec2i{r.max.x + offset.x, r.max.y + offset.y});
    float pad = 4;
    dl->AddRect({a.x - pad, a.y - pad}, {q.x + pad, q.y + pad}, col, 4, 0, 1.5f);
    for (auto& p : L.ports) {
        Vec2i wp = to_world(c, p.off) + offset;
        dl->AddCircleFilled(v.to_screen(wp), 3, col);
    }
}

void draw_overlays(Workspace& ws, const View& v) {
    Editor& ed = ws.ed;
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const auto& cs = ed.display_circ().comps; // the rubber-band preview while dragging
    const auto& lays = ed.layouts();
    const auto& bnds = ed.display_bounds();
    const ImVec2 cmin = ws.canvas_min, cmax = ws.canvas_max;
    const Vec2d w0 = v.to_world(cmin), w1 = v.to_world(cmax);

    // per-component overlays, culled to the visible area
    if (v.zoom >= 3.5) {
        for (u32 i = 0; i < cs.size(); ++i) {
            const Rect& r = bnds[i];
            if (r.max.x + 3 < w0.x || r.min.x - 3 > w1.x || r.max.y + 3 < w0.y || r.min.y - 3 > w1.y) continue;
            draw_component_overlay(ws, v, i, cs[i], lays[i], r);
        }
        // connection markers: hollow rings on free pins, orange dots on wire ends that go nowhere
        if (ed.drag != Editor::Drag::Move) {
            auto visible = [&](Vec2i p) { return p.x >= w0.x - 1 && p.x <= w1.x + 1 && p.y >= w0.y - 1 && p.y <= w1.y + 1; };
            const float r = float(std::clamp(0.17 * v.zoom, 2.5, 7.0));
            const bool wiring = ed.drag == Editor::Drag::Wire;
            const ImU32 ring = wiring ? g_col.accent : (g_col.text_dim & 0x00ffffff) | 0xc0000000;
            for (Vec2i p : ed.open_ports())
                if (visible(p)) dl->AddCircle(v.to_screen(p), wiring ? r * 1.3f : r, ring, 0, wiring ? 2.f : 1.5f);
            for (Vec2i p : ed.dangling_ends())
                if (visible(p)) dl->AddCircleFilled(v.to_screen(p), r, IM_COL32(255, 160, 48, 255));
        }
    }

    // compile errors in this circuit
    if (ws.nl)
        for (auto& e : ws.nl->errors) {
            if (e.circuit != ed.view) continue;
            ImVec2 p = v.to_screen(e.pos);
            dl->AddCircle(p, 9, g_col.err, 0, 2.f);
            if (ImGui::IsMouseHoveringRect({p.x - 9, p.y - 9}, {p.x + 9, p.y + 9})) ImGui::SetTooltip("%s", e.msg.c_str());
        }

    // selection
    const Editor::Preview* pv = ed.preview();
    // without a preview (huge selections) the move is shown as an offset outline
    const Vec2i md = ed.drag == Editor::Drag::Move && !pv ? ed.move_delta : Vec2i{};
    for (u32 i : ed.sel.comps) if (i < cs.size()) draw_layout_outline(v, cs[i], lays[i], g_col.sel, md);
    const float sel_w = float(std::max(4.0, 0.55 * v.zoom));
    if (pv) {
        for (std::size_t i = 0; i < pv->circ.wires.size(); ++i)
            if (pv->wire_src[i] >= 0 && ed.sel.has_wire(u32(pv->wire_src[i])))
                dl->AddLine(v.to_screen(pv->circ.wires[i].a), v.to_screen(pv->circ.wires[i].b), g_col.hover, sel_w);
    } else {
        for (u32 i : ed.sel.wires) {
            if (i >= ed.circ().wires.size()) continue;
            const Wire& w = ed.circ().wires[i];
            dl->AddLine(v.to_screen(w.a + md), v.to_screen(w.b + md), g_col.hover, sel_w);
        }
    }
    // hover
    const bool canvas_hovered = ImGui::IsItemHovered();
    if (ed.drag == Editor::Drag::None && canvas_hovered) {
        const bool wiring_tool = ed.tool == Tool::Select || ed.tool == Tool::Wire;
        if (ed.hover_port && wiring_tool) {
            dl->AddCircle(v.to_screen(ed.hover_point), float(std::max(6.0, 0.45 * v.zoom)), g_col.accent, 0, 2.f);
            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
        }
        else if (ed.tool == Tool::Select && ed.hover_comp >= 0 && !ed.sel.has_comp(u32(ed.hover_comp))) {
            const Rect& r = bnds[ed.hover_comp];
            ImVec2 a = v.to_screen(r.min), q = v.to_screen(r.max);
            dl->AddRect({a.x - 4, a.y - 4}, {q.x + 4, q.y + 4}, g_col.hover, 4, 0, 1.f);
        }
        if (ed.hover_comp >= 0 && !ed.hover_port) {
            const Component& k = cs[ed.hover_comp];
            const bool toggles = ed.tool == Tool::Poke || (ed.tool == Tool::Select && k.type == CompType::PinIn && k.p.width == 1);
            if (toggles) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            else if (ed.tool == Tool::Select) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
        }
    }
    if (ed.drag == Editor::Drag::Move) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
    // marquee
    if (ed.drag == Editor::Drag::Marquee) {
        ImVec2 a = v.to_screen(float(ed.press.x), float(ed.press.y)), q = v.to_screen(float(ed.cur.x), float(ed.cur.y));
        ImVec2 mn{std::min(a.x, q.x), std::min(a.y, q.y)}, mx{std::max(a.x, q.x), std::max(a.y, q.y)};
        dl->AddRectFilled(mn, mx, (g_col.accent & 0x00ffffff) | 0x22000000);
        dl->AddRect(mn, mx, g_col.accent, 0, 0, 1.f);
    }
    // wire preview
    if (ed.drag == Editor::Drag::Wire) {
        for (auto& w : ed.wire_preview())
            dl->AddLine(v.to_screen(w.a), v.to_screen(w.b), g_col.accent, float(std::max(2.0, 0.2 * v.zoom)));
        dl->AddCircleFilled(v.to_screen(ed.wire_from), float(std::max(3.0, 0.25 * v.zoom)), g_col.accent);
        if (ed.wire_snapped) { // the drop lands on this pin / wire end
            dl->AddCircleFilled(v.to_screen(ed.wire_to), float(std::max(4.0, 0.3 * v.zoom)), g_col.accent);
            dl->AddCircle(v.to_screen(ed.wire_to), float(std::max(8.0, 0.6 * v.zoom)), g_col.accent, 0, 2.f);
        }
    }
    // placement ghost
    if (ed.tool == Tool::Place && ImGui::IsItemHovered()) {
        Component g = ed.proto;
        g.pos = ed.hover_grid;
        draw_layout_outline(v, g, layout_of(g, &ed.proj), g_col.ghost);
        text_world(v, g_font_ui, 0.9f, Pt{float(g.pos.x), float(g.pos.y) - 0.7f}, 0.5f, 1.f, g_col.ghost, info(g.type).name, 6);
    }
}

// ---------------------------------------------------------------------------
// canvas window

void fit_view(Workspace& ws, ImVec2 size) {
    const auto& bnds = ws.ed.bounds();
    const auto& wires = ws.ed.circ().wires;
    if (bnds.empty() && wires.empty()) { ws.cam.zoom = 14; ws.cam.x = -size.x / 2 / 14; ws.cam.y = -size.y / 2 / 14; return; }
    double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18;
    for (auto& r : bnds) { x0 = std::min<double>(x0, r.min.x); y0 = std::min<double>(y0, r.min.y); x1 = std::max<double>(x1, r.max.x); y1 = std::max<double>(y1, r.max.y); }
    for (auto& w : wires) { x0 = std::min<double>(x0, w.a.x); y0 = std::min<double>(y0, w.a.y); x1 = std::max<double>(x1, w.b.x); y1 = std::max<double>(y1, w.b.y); }
    x0 -= 3; y0 -= 3; x1 += 3; y1 += 3;
    double z = std::min(size.x / (x1 - x0), size.y / (y1 - y0));
    ws.cam.zoom = std::clamp(z, 0.5, 40.0);
    ws.cam.x = (x0 + x1) / 2 - size.x / 2 / ws.cam.zoom;
    ws.cam.y = (y0 + y1) / 2 - size.y / 2 / ws.cam.zoom;
}

// Zoom levels the canvas zoom buttons step through, in percent (100% = 14 points per unit).
constexpr double kZoomSteps[] = {25, 50, 75, 100, 150, 200, 300, 400};

// Return the zoom step, in percent, next above (dir > 0) or below (dir < 0) `pct`; 0 when there is none.
double zoom_step(double pct, int dir) {
    if (dir > 0) {
        for (double s : kZoomSteps) if (s > pct) return s;
    } else {
        for (double s : kZoomSteps | std::views::reverse) if (s < pct) return s;
    }
    return 0;
}

// Screen rectangle of the canvas zoom control `[-] 100% [+]` and the widths of its parts.
struct ZoomControlLayout {
    ImVec2 min, max;
    float btn_w, text_w, gap;
};

// Lay the zoom control out in the bottom-right corner of the canvas (needs ws.canvas_max).
ZoomControlLayout zoom_control_layout(const Workspace& ws) {
    ZoomControlLayout l;
    l.btn_w = ImGui::GetFrameHeight();
    // fixed width, so the buttons do not move as the number of digits changes
    l.text_w = ImGui::CalcTextSize("000%").x + 12 * ws.ui_scale;
    l.gap = 2 * ws.ui_scale;
    const float margin = 8 * ws.ui_scale;
    l.max = {ws.canvas_max.x - margin, ws.canvas_max.y - margin};
    l.min = {l.max.x - 2 * l.btn_w - l.text_w - 2 * l.gap, l.max.y - l.btn_w};
    return l;
}

// Draw the zoom control and apply its clicks: -/+ go to the neighbouring zoom step, the
// percentage resets to 100%. Zooms about the canvas centre. `canvas_hovered` is the hover
// state of the canvas item, so popups and other windows on top block the control too.
void zoom_control(Workspace& ws, const ZoomControlLayout& l, bool canvas_hovered) {
    // Steps are compared against the rounded percentage, the number the user reads.
    const double pct = std::round(ws.cam.zoom / 14 * 100);
    const double lower = zoom_step(pct, -1), upper = zoom_step(pct, +1);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const float rounding = ImGui::GetStyle().FrameRounding;
    // The control is hit-tested by hand instead of using ImGui buttons: the canvas
    // InvisibleButton covers this area and would win the hover.
    auto button = [&](const char* target, float x, float w, bool enabled, const char* tip) {
        const ImVec2 a{x, l.min.y}, b{x + w, l.max.y};
        mark_target(ws, target, a, b);
        const bool hov = canvas_hovered && ImGui::IsMouseHoveringRect(a, b);
        const ImGuiCol bg = !(hov && enabled) ? ImGuiCol_Button
                          : ImGui::IsMouseDown(ImGuiMouseButton_Left) ? ImGuiCol_ButtonActive : ImGuiCol_ButtonHovered;
        dl->AddRectFilled(a, b, ImGui::GetColorU32(bg), rounding);
        if (hov) ImGui::SetTooltip("%s", tip);
        return hov && enabled && ImGui::IsMouseClicked(ImGuiMouseButton_Left);
    };
    auto glyph = [&](float x, bool enabled, bool plus) {
        const ImVec2 c{x + l.btn_w / 2, (l.min.y + l.max.y) / 2};
        const float r = l.btn_w * 0.22f, th = std::max(1.f, 1.5f * ws.ui_scale);
        const ImU32 col = ImGui::GetColorU32(enabled ? ImGuiCol_Text : ImGuiCol_TextDisabled);
        dl->AddLine({c.x - r, c.y}, {c.x + r, c.y}, col, th);
        if (plus) dl->AddLine({c.x, c.y - r}, {c.x, c.y + r}, col, th);
    };

    double target = 0; // percent; 0 = no click
    const float x_text = l.min.x + l.btn_w + l.gap, x_plus = x_text + l.text_w + l.gap;
    if (button("zoom.out", l.min.x, l.btn_w, lower > 0, "Zoom out")) target = lower;
    glyph(l.min.x, lower > 0, false);
    if (button("zoom.label", x_text, l.text_w, true, "Reset zoom to 100%")) target = 100;
    const auto s = std::format("{:.0f}%", pct);
    const ImVec2 ts = ImGui::CalcTextSize(s.c_str());
    dl->AddText({x_text + (l.text_w - ts.x) / 2, (l.min.y + l.max.y - ts.y) / 2}, ImGui::GetColorU32(ImGuiCol_Text), s.c_str());
    if (button("zoom.in", x_plus, l.btn_w, upper > 0, "Zoom in")) target = upper;
    glyph(x_plus, upper > 0, true);

    if (target > 0) {
        const double nz = target * 14 / 100;
        const double half_w = (ws.canvas_max.x - ws.canvas_min.x) / 2, half_h = (ws.canvas_max.y - ws.canvas_min.y) / 2;
        ws.cam.x += half_w / ws.cam.zoom - half_w / nz;
        ws.cam.y += half_h / ws.cam.zoom - half_h / nz;
        ws.cam.zoom = nz;
    }
}

void breadcrumb(Workspace& ws) {
    Editor& ed = ws.ed;
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {6, 2});
    // main > child > ...
    int ci = ed.proj.main;
    std::vector<std::pair<int, std::vector<u32>>> crumbs{{ci, {}}};
    std::vector<u32> path;
    for (u32 k : ed.view_path) {
        const Circuit& c = ed.proj.circuits[ci];
        if (k >= c.comps.size() || c.comps[k].type != CompType::SubCircuit) break;
        ci = ed.proj.find(c.comps[k].p.sub);
        if (ci < 0) break;
        path.push_back(k);
        crumbs.push_back({ci, path});
    }
    bool viewing_hierarchy = crumbs.back().first == ed.view;
    if (!viewing_hierarchy) crumbs = {{ed.view, {}}};
    for (std::size_t i = 0; i < crumbs.size(); ++i) {
        if (i) { ImGui::SameLine(0, 4); ImGui::TextDisabled(">"); ImGui::SameLine(0, 4); }
        ImGui::PushID(int(i));
        bool last = i + 1 == crumbs.size();
        if (last) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_Header));
        if (ImGui::SmallButton(ed.proj.circuits[crumbs[i].first].name.c_str()) && !last) ed.set_view(crumbs[i].first, crumbs[i].second);
        if (last) ImGui::PopStyleColor();
        ImGui::PopID();
    }
    ImGui::SameLine();
    if (ws.view_inst >= 0) ImGui::TextColored(hex(0x3fae5c), "  live");
    else ImGui::TextDisabled("  not simulated (not reachable from the main circuit)");
    ImGui::PopStyleVar();
}

void canvas_window(Workspace& ws) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {0, 0});
    ImGui::Begin("Canvas", nullptr, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoCollapse);
    ImGui::PopStyleVar();
    Editor& ed = ws.ed;
    ImGuiIO& io = ImGui::GetIO();

    ImGui::SetCursorPos({8, 6});
    breadcrumb(ws);
    ImGui::SetCursorPos({0, ImGui::GetCursorPosY() + 2});

    ImVec2 origin = ImGui::GetCursorScreenPos();
    ImVec2 size = ImGui::GetContentRegionAvail();
    size.x = std::max(size.x, 32.f);
    size.y = std::max(size.y, 32.f);
    ws.canvas_min = origin;
    ws.canvas_max = {origin.x + size.x, origin.y + size.y};
    if (ws.fit_request || ws.fit_frames > 0) {
        fit_view(ws, size);
        ws.fit_request = false;
        if (ws.fit_frames > 0) --ws.fit_frames;
    }

    ImGui::InvisibleButton("##canvas", size, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight | ImGuiButtonFlags_MouseButtonMiddle);
    const bool hovered = ImGui::IsItemHovered(), active = ImGui::IsItemActive();
    ImGui::GetWindowDrawList()->PushClipRect(ws.canvas_min, ws.canvas_max, true);

    View v{ws, origin, ws.cam.zoom};
    Vec2d mw = v.to_world(io.MousePos);

    // pan & zoom
    const bool space = ImGui::IsKeyDown(ImGuiKey_Space) && !io.WantTextInput;
    if (active && (ImGui::IsMouseDragging(ImGuiMouseButton_Middle, 0) || ImGui::IsMouseDragging(ImGuiMouseButton_Right, 2) ||
                   (space && ImGui::IsMouseDown(ImGuiMouseButton_Left)))) {
        ws.cam.x -= io.MouseDelta.x / ws.cam.zoom;
        ws.cam.y -= io.MouseDelta.y / ws.cam.zoom;
        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
    }
    // Wheel: a mouse wheel zooms at the cursor, a touchpad's two-finger scroll pans,
    // Ctrl+scroll always zooms (that is also how most platforms deliver pinch), pinch zooms.
    auto zoom_at_cursor = [&](double factor) {
        double nz = std::clamp(ws.cam.zoom * factor, 0.5, 90.0);
        ws.cam.x = mw.x - (io.MousePos.x - origin.x) / nz;
        ws.cam.y = mw.y - (io.MousePos.y - origin.y) / nz;
        ws.cam.zoom = nz;
    };
    if (hovered && (io.MouseWheel != 0 || io.MouseWheelH != 0)) {
        const bool pan = !io.KeyCtrl && (ws.scroll_mode == Workspace::ScrollPans ||
                                         (ws.scroll_mode == Workspace::ScrollAuto && ws.touchpad_scroll));
        if (pan) {
            const double step = 40.0 * ws.ui_scale; // pixels per scroll unit
            ws.cam.x -= io.MouseWheelH * step / ws.cam.zoom;
            ws.cam.y -= io.MouseWheel * step / ws.cam.zoom;
        } else if (io.MouseWheel != 0) {
            // touchpads under Ctrl send small smooth deltas: scale continuously
            zoom_at_cursor(std::pow(1.18, double(io.MouseWheel)));
        }
    }
    if (hovered && ws.pinch != 1.0f) zoom_at_cursor(ws.pinch);
    v.zoom = ws.cam.zoom;
    mw = v.to_world(io.MousePos);

    // GPU pass into the canvas texture (pixel-exact on HiDPI). It runs after pan/zoom so the
    // geometry and the ImDrawList overlays use the same camera and never drift apart.
    const float fb = io.DisplayFramebufferScale.x;
    Camera px_cam = ws.cam;
    px_cam.zoom = ws.cam.zoom * fb;
    ws.canvas.render(int(size.x * fb), int(size.y * fb), px_cam, g_canvas_pal, ws.grid);
    ImGui::GetWindowDrawList()->AddImage(ImTextureRef(ImTextureID(ws.canvas.texture())), origin, ws.canvas_max, {0, 1}, {1, 0});

    // editor input (Alt while drawing = plain L-shaped wire, no routing)
    ed.force_simple = io.KeyAlt;
    ed.pick_radius = std::clamp(11.0 * ws.ui_scale / ws.cam.zoom, 0.45, 1.5); // ~11 px targets
    ed.click_slop = 4.0 * ws.ui_scale / ws.cam.zoom;
    // clicks on the zoom control belong to it, not to the editor
    const ZoomControlLayout zoom_ctl = zoom_control_layout(ws);
    const bool on_zoom_ctl = hovered && ImGui::IsMouseHoveringRect(zoom_ctl.min, zoom_ctl.max);
    if (hovered || ed.drag != Editor::Drag::None) ed.mouse_move(mw);
    if (hovered && !on_zoom_ctl && !space && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        ed.mouse_down(mw, io.KeyShift, io.KeyCtrl, ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left));
    if (ed.drag != Editor::Drag::None && ImGui::IsMouseReleased(ImGuiMouseButton_Left)) ed.mouse_up(mw);
    if (hovered && !on_zoom_ctl && ImGui::IsMouseReleased(ImGuiMouseButton_Right) && !ImGui::IsMouseDragging(ImGuiMouseButton_Right, 2) &&
        io.MouseDragMaxDistanceSqr[ImGuiMouseButton_Right] < 16) {
        i32 c = ed.hit_comp(mw);
        if (c >= 0 && !ed.sel.has_comp(u32(c))) { ed.sel.clear(); ed.sel.comps.push_back(u32(c)); }
        ImGui::OpenPopup("canvas_ctx");
    }
    if (ImGui::BeginPopup("canvas_ctx")) {
        bool any = !ed.sel.empty();
        if (ImGui::MenuItem("Cut", "Ctrl+X", false, any)) { ImGui::SetClipboardText(ed.copy_text().c_str()); ed.delete_selection(); }
        if (ImGui::MenuItem("Copy", "Ctrl+C", false, any)) ImGui::SetClipboardText(ed.copy_text().c_str());
        if (ImGui::MenuItem("Paste", "Ctrl+V")) if (auto t = ImGui::GetClipboardText()) ed.paste_text(t, ed.hover_grid);
        if (ImGui::MenuItem("Duplicate", "Ctrl+D", false, any)) ed.duplicate();
        ImGui::Separator();
        if (ImGui::MenuItem("Rotate", "R", false, !ed.sel.comps.empty())) ed.rotate_selection();
        if (ImGui::MenuItem("Delete", "Del", false, any)) ed.delete_selection();
        if (ed.sel.comps.size() == 1) {
            const Component& k = ed.circ().comps[ed.sel.comps[0]];
            if (k.type == CompType::SubCircuit && ImGui::MenuItem("Open subcircuit")) ed.events.push_back({EditorEvent::Drill, ed.sel.comps[0]});
            if ((k.type == CompType::RAM || k.type == CompType::ROM) && ImGui::MenuItem("Edit contents..."))
                ed.events.push_back({EditorEvent::OpenMemory, ed.sel.comps[0]});
        }
        ImGui::EndPopup();
    }

    draw_overlays(ws, v);

    // multi-bit pin value editor
    if (ws.open_value_popup) { ImGui::OpenPopup("pin_value"); ws.open_value_popup = false; }
    if (ImGui::BeginPopup("pin_value")) {
        ImGui::TextDisabled("Value (hex)");
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        bool enter = ImGui::InputText("##v", ws.edit_buf, sizeof ws.edit_buf, ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_EnterReturnsTrue);
        if (enter && ws.edit_value_comp >= 0 && ws.edit_value_comp < int(ed.circ().comps.size())) {
            Component& k = ed.circ().comps[ws.edit_value_comp];
            k.p.value = std::strtoull(ws.edit_buf, nullptr, 16) & width_mask(k.p.width);
            ed.events.push_back({EditorEvent::Poke, u32(ws.edit_value_comp), k.p.value});
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    zoom_control(ws, zoom_ctl, hovered);
    ImGui::GetWindowDrawList()->PopClipRect();
    ImGui::End();
}

// ---------------------------------------------------------------------------
// palette & circuits

// Side of a palette icon in pixels at UI scale 1.
constexpr float kPaletteIconPx = 18.f;

// Resolve an icon colour role against the current theme.
ImU32 icon_color(IconRole role) {
    switch (role) {
    case IconRole::Green: return g_col.val[1];
    case IconRole::Red: return g_col.err;
    case IconRole::Amber: return g_col.val[5];
    case IconRole::Fill: return ImGui::GetColorU32(ImGuiCol_FrameBg);
    default: return g_col.text;
    }
}

// Draw an icon (see vs.icons) into `dl`. `pos` is the top-left corner and `size` the side
// of the square it fills, both in pixels; the stroke width grows with `size`.
void draw_icon(ImDrawList* dl, std::span<const IconPrim> prims, ImVec2 pos, float size) {
    const float u = size / kIconGrid; // pixels per grid unit
    const float th = std::max(1.f, 1.25f * u);
    auto at = [&](float x, float y) { return ImVec2{pos.x + x * u, pos.y + y * u}; };
    for (const IconPrim& p : prims) {
        const ImU32 col = icon_color(p.role);
        const auto& v = p.v;
        switch (p.shape) {
        case IconShape::Line:
            dl->AddLine(at(v[0], v[1]), at(v[2], v[3]), col, th);
            break;
        case IconShape::Polyline: {
            ImVec2 pts[IconPrim::kMaxValues / 2];
            const int n = p.n / 2;
            for (int i = 0; i < n; ++i) pts[i] = at(v[2 * i], v[2 * i + 1]);
            // every filled icon polygon is convex (triangles, trapezoids)
            if (p.filled) dl->AddConvexPolyFilled(pts, n, col);
            else dl->AddPolyline(pts, n, col, p.closed ? ImDrawFlags_Closed : ImDrawFlags_None, th);
            break;
        }
        case IconShape::Rect:
            if (p.filled) dl->AddRectFilled(at(v[0], v[1]), at(v[2], v[3]), col, v[4] * u);
            else dl->AddRect(at(v[0], v[1]), at(v[2], v[3]), col, v[4] * u, 0, th);
            break;
        case IconShape::Circle:
            if (p.filled) dl->AddCircleFilled(at(v[0], v[1]), v[2] * u, col);
            else dl->AddCircle(at(v[0], v[1]), v[2] * u, col, 0, th);
            break;
        case IconShape::Arc: {
            const float rad = std::numbers::pi_v<float> / 180.f;
            dl->PathArcTo(at(v[0], v[1]), v[2] * u, v[3] * rad, v[4] * rad);
            dl->PathStroke(col, ImDrawFlags_None, th);
            break;
        }
        case IconShape::Text: {
            const float px = v[2] * u;
            // measured on the font itself: PushFont would also apply the global UI scale,
            // which AddText with an explicit size does not, and the text would be off-centre
            const ImVec2 ts = g_font_bold->CalcTextSizeA(px, FLT_MAX, 0.f, p.text);
            const ImVec2 c = at(v[0], v[1]);
            dl->AddText(g_font_bold, px, {c.x - ts.x / 2, c.y - ts.y / 2}, col, p.text);
            break;
        }
        }
    }
}

// Draw the icon of `type` and `name` over a palette row whose Selectable starts at `p`
// (screen pixels). Shared by the component types and the project's subcircuits.
void palette_item_label(Workspace& ws, ImVec2 p, CompType type, const char* name) {
    const float s = ws.ui_scale, px = kPaletteIconPx * s;
    draw_icon(ImGui::GetWindowDrawList(), icon_of(type), {p.x + 17 * s - px / 2, p.y + (ImGui::GetFrameHeight() - 4 - px) / 2}, px);
    ImGui::SetCursorScreenPos({p.x + 42 * s, p.y + 1});
    ImGui::TextUnformatted(name);
}

void palette_window(Workspace& ws) {
    ImGui::Begin("Components");
    Editor& ed = ws.ed;
    static char filter[64] = "";
    ImGui::SetNextItemWidth(-1);
    ImGui::InputTextWithHint("##filter", "Search components...", filter, sizeof filter);
    std::string f = filter;
    std::ranges::transform(f, f.begin(), [](unsigned char ch) { return char(std::tolower(ch)); });
    auto matches = [&](std::string_view name) {
        if (f.empty()) return true;
        std::string n(name);
        std::ranges::transform(n, n.begin(), [](unsigned char ch) { return char(std::tolower(ch)); });
        return n.find(f) != std::string::npos;
    };
    const char* cats[] = {"Wiring", "Gates", "Plexers", "Arithmetic", "Memory", "I/O", "Misc"};
    ImGui::BeginChild("##pal");
    for (const char* cat : cats) {
        bool any = false;
        for (std::size_t t = 0; t < std::size_t(CompType::Count); ++t)
            if (std::string_view(kTypes[t].category) == cat && CompType(t) != CompType::SubCircuit && matches(kTypes[t].name)) any = true;
        if (!any) continue;
        ImGui::PushFont(g_font_bold, 0);
        bool open = ImGui::TreeNodeEx(cat, ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanFullWidth | ImGuiTreeNodeFlags_NoTreePushOnOpen);
        ImGui::PopFont();
        if (!open) continue;
        for (std::size_t t = 0; t < std::size_t(CompType::Count); ++t) {
            const TypeInfo& ti = kTypes[t];
            if (std::string_view(ti.category) != cat || CompType(t) == CompType::SubCircuit || !matches(ti.name)) continue;
            bool selected = ed.tool == Tool::Place && ed.proto.type == CompType(t);
            ImGui::PushID(int(t));
            ImGui::Indent(6);
            ImVec2 p = ImGui::GetCursorScreenPos();
            if (ImGui::Selectable("##item", selected, ImGuiSelectableFlags_SpanAllColumns, {0, ImGui::GetFrameHeight() - 4})) ed.begin_place(CompType(t));
            mark_target(ws, std::format("palette.{}", ti.name));
            ImGui::SameLine();
            ImGui::SetCursorScreenPos(p);
            palette_item_label(ws, p, CompType(t), ti.name);
            ImGui::Unindent(6);
            ImGui::PopID();
        }
    }
    // subcircuits
    ImGui::PushFont(g_font_bold, 0);
    bool open = ImGui::TreeNodeEx("Subcircuits", ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanFullWidth | ImGuiTreeNodeFlags_NoTreePushOnOpen);
    ImGui::PopFont();
    if (open) {
        int shown = 0;
        for (int i = 0; i < int(ed.proj.circuits.size()); ++i) {
            if (i == ed.view || !matches(ed.proj.circuits[i].name)) continue;
            ++shown;
            ImGui::PushID(1000 + i);
            ImGui::Indent(6);
            bool selected = ed.tool == Tool::Place && ed.proto.type == CompType::SubCircuit && ed.proto.p.sub == ed.proj.circuits[i].name;
            ImVec2 p = ImGui::GetCursorScreenPos();
            if (ImGui::Selectable("##item", selected, ImGuiSelectableFlags_SpanAllColumns, {0, ImGui::GetFrameHeight() - 4}))
                ed.begin_place(CompType::SubCircuit, ed.proj.circuits[i].name);
            ImGui::SameLine();
            ImGui::SetCursorScreenPos(p);
            palette_item_label(ws, p, CompType::SubCircuit, ed.proj.circuits[i].name.c_str());
            ImGui::Unindent(6);
            ImGui::PopID();
        }
        if (!shown) { ImGui::Indent(6); ImGui::TextDisabled("Add circuits in the Circuits panel"); ImGui::Unindent(6); }
    }
    ImGui::EndChild();
    ImGui::End();
}

// Add an empty circuit named with the first free `circuitN` and show it.
void add_numbered_circuit(Editor& ed) {
    int n = 1;
    while (ed.proj.find(std::format("circuit{}", n)) >= 0) ++n;
    ed.add_circuit(std::format("circuit{}", n));
}

// Make the viewed circuit the project's main circuit.
void set_view_as_main(Editor& ed) {
    ed.checkpoint();
    ed.proj.main = ed.view;
    ed.view_path.clear();
    ed.touch();
}

void circuits_window(Workspace& ws) {
    ImGui::Begin("Circuits");
    Editor& ed = ws.ed;
    const bool add = ImGui::Button("+ Add");
    mark_target(ws, "circuits.add");
    if (add) add_numbered_circuit(ed);
    ImGui::SameLine();
    ImGui::BeginDisabled(ed.view == ed.proj.main);
    const bool set_main = ImGui::Button("Set as main");
    mark_target(ws, "circuits.setmain");
    if (set_main) set_view_as_main(ed);
    ImGui::EndDisabled();
    ImGui::Separator();
    for (int i = 0; i < int(ed.proj.circuits.size()); ++i) {
        ImGui::PushID(i);
        auto& c = ed.proj.circuits[i];
        std::string label = std::format("{}{}  ", i == ed.proj.main ? "▶ " : "   ", c.name);
        const bool picked = ImGui::Selectable(label.c_str(), i == ed.view);
        mark_target(ws, std::format("circuit.{}", c.name));
        if (picked) ed.set_view(i);
        const bool ctx = ImGui::BeginPopupContextItem("circuit_ctx");
        if (ctx) {
            if (ImGui::MenuItem("Rename...")) {
                ws.rename_open = true; ws.rename_index = i;
                std::snprintf(ws.rename_buf, sizeof ws.rename_buf, "%s", c.name.c_str());
            }
            if (ImGui::MenuItem("Set as main", nullptr, false, i != ed.proj.main)) { ed.checkpoint(); ed.proj.main = i; ed.touch(); }
            if (ImGui::MenuItem("Delete", nullptr, false, ed.proj.circuits.size() > 1)) ed.delete_circuit(i);
            ImGui::EndPopup();
        }
        ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - 40);
        ImGui::TextDisabled("%zu", c.comps.size());
        ImGui::PopID();
    }
    if (ws.rename_open) { ImGui::OpenPopup("Rename circuit"); ws.rename_open = false; }
    if (ImGui::BeginPopupModal("Rename circuit", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        bool ok = ImGui::InputText("Name", ws.rename_buf, sizeof ws.rename_buf, ImGuiInputTextFlags_EnterReturnsTrue);
        if (ImGui::Button("OK") || ok) { ed.rename_circuit(ws.rename_index, ws.rename_buf); ImGui::CloseCurrentPopup(); }
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
    ImGui::End();
}

// ---------------------------------------------------------------------------
// properties

// Edits `c` in place; returns a setter that applies the changed field to other components.
std::function<void(Component&)> prop_editor(Workspace& ws, Component& c, bool multi) {
    const TypeInfo& ti = info(c.type);
    std::function<void(Component&)> set;
    auto& p = c.p;
    ImGui::PushItemWidth(-110);
    auto int_prop = [&](const char* label, u8& field, int lo, int hi, auto apply) {
        int v = field;
        if (ImGui::InputInt(label, &v, 1, 4)) {
            v = std::clamp(v, lo, hi);
            if (v != field) { field = u8(v); set = [v, apply](Component& k) { apply(k, u8(v)); }; }
        }
    };
    if (ti.flags & PF_LABEL) {
        static char buf[128];
        std::snprintf(buf, sizeof buf, "%s", p.label.c_str());
        ImGui::InputText("Label", buf, sizeof buf);
        if (ImGui::IsItemDeactivatedAfterEdit()) { std::string s = buf; p.label = s; set = [s](Component& k) { k.p.label = s; }; }
    }
    if (ti.flags & PF_FACING) {
        int f = c.facing;
        if (ImGui::Combo("Facing", &f, kFacingNames, 4)) { c.facing = u8(f); set = [f](Component& k) { k.facing = u8(f); }; }
    }
    if (ti.flags & PF_WIDTH) {
        const char* lbl = c.type == CompType::LedMatrix ? "Columns" : "Data bits";
        int hi = c.type == CompType::LedMatrix ? 32 : 64;
        int_prop(lbl, p.width, 1, hi, [](Component& k, u8 v) { k.p.width = v; if (k.type == CompType::Splitter) default_bitmap(k.p); });
        if (c.type == CompType::Splitter && set) default_bitmap(p);
    }
    if (ti.flags & PF_INPUTS) {
        int lo = is_gate(c.type) ? 2 : 1;
        int hi = c.type == CompType::Splitter ? 64 : 32;
        int_prop(ti.inputs_label, p.inputs, lo, hi, [](Component& k, u8 v) { k.p.inputs = v; if (k.type == CompType::Splitter) default_bitmap(k.p); });
        if (c.type == CompType::Splitter && set) default_bitmap(p);
    }
    if (ti.flags & PF_SEL) {
        int hi = (c.type == CompType::RAM || c.type == CompType::ROM) ? 20 : c.type == CompType::Splitter ? 8 : 6;
        int_prop(ti.sel_label, p.sel, 1, hi, [](Component& k, u8 v) { k.p.sel = v; });
    }
    if (ti.flags & PF_WIDTH2) int_prop(ti.width2_label, p.width2, 1, 64, [](Component& k, u8 v) { k.p.width2 = v; });
    if ((ti.flags & PF_MODE) && !ti.modes.empty()) {
        int m = std::min<int>(p.mode, int(ti.modes.size()) - 1);
        if (ImGui::Combo(ti.mode_label, &m, ti.modes.data(), int(ti.modes.size()))) { p.mode = u8(m); set = [m](Component& k) { k.p.mode = u8(m); }; }
    }
    if (ti.flags & PF_VALUE) {
        static char buf[24];
        std::snprintf(buf, sizeof buf, "%llx", (unsigned long long)p.value);
        ImGui::InputText(c.type == CompType::Counter ? "Max value (hex)" : c.type == CompType::RandomGenerator ? "Seed (hex)" : "Value (hex)", buf, sizeof buf, ImGuiInputTextFlags_CharsHexadecimal);
        if (ImGui::IsItemDeactivatedAfterEdit()) { u64 v = std::strtoull(buf, nullptr, 16); p.value = v; set = [v](Component& k) { k.p.value = v; }; }
    }
    if (ti.flags & PF_CLOCK) {
        int hi = int(p.hi), lo = int(p.lo);
        if (ImGui::InputInt("High ticks", &hi)) { hi = std::clamp(hi, 1, 1000000); p.hi = u32(hi); set = [hi](Component& k) { k.p.hi = u32(hi); }; }
        if (ImGui::InputInt("Low ticks", &lo)) { lo = std::clamp(lo, 1, 1000000); p.lo = u32(lo); set = [lo](Component& k) { k.p.lo = u32(lo); }; }
    }
    if (ti.flags & PF_COLOR) {
        float col[3] = {float((p.color >> 24) & 255) / 255.f, float((p.color >> 16) & 255) / 255.f, float((p.color >> 8) & 255) / 255.f};
        if (ImGui::ColorEdit3("Color", col, ImGuiColorEditFlags_NoInputs)) {
            u32 v = u32(col[0] * 255 + 0.5f) << 24 | u32(col[1] * 255 + 0.5f) << 16 | u32(col[2] * 255 + 0.5f) << 8 | 255u;
            p.color = v;
            set = [v](Component& k) { k.p.color = v; };
        }
    }
    ImGui::PopItemWidth();
    if ((ti.flags & PF_NEGATE) && !multi) {
        int n = std::clamp<int>(p.inputs, 2, 32);
        ImGui::TextDisabled("Negate inputs");
        for (int i = 0; i < n; ++i) {
            if (i % 8) ImGui::SameLine();
            bool b = (p.negate >> i) & 1;
            ImGui::PushID(i);
            if (ImGui::Checkbox("##neg", &b)) { p.negate ^= 1u << i; u32 v = p.negate; set = [v](Component& k) { k.p.negate = v; }; }
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("Input %d", i);
            ImGui::PopID();
        }
    }
    if ((ti.flags & PF_BITMAP) && !multi) {
        ImGui::TextDisabled("Bit -> end");
        int f = std::max<int>(1, p.inputs);
        if (p.bitmap.size() != p.width) default_bitmap(p);
        if (ImGui::BeginTable("bitmap", 2, ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg)) {
            for (int b = 0; b < int(p.width); ++b) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::Text("bit %d", b);
                ImGui::TableNextColumn();
                ImGui::PushID(b);
                int e = p.bitmap[b] == 255 ? f : p.bitmap[b];
                ImGui::SetNextItemWidth(110);
                std::string preview = e == f ? "none" : std::to_string(e);
                if (ImGui::BeginCombo("##end", preview.c_str())) {
                    for (int k = 0; k <= f; ++k)
                        if (ImGui::Selectable(k == f ? "none" : std::to_string(k).c_str(), k == e)) {
                            p.bitmap[b] = k == f ? 255 : u8(k);
                            auto bm = p.bitmap;
                            set = [bm](Component& kk) { kk.p.bitmap = bm; };
                        }
                    ImGui::EndCombo();
                }
                ImGui::PopID();
            }
            ImGui::EndTable();
        }
    }
    if ((ti.flags & PF_DATA) && !multi && ImGui::Button("Edit contents...")) {
        if (ws.ed.sel.comps.size() == 1) ws.mem_comp = int(ws.ed.sel.comps[0]);
    }
    return set;
}

void properties_window(Workspace& ws) {
    ImGui::Begin("Properties");
    Editor& ed = ws.ed;
    if (ed.tool == Tool::Place) {
        ImGui::PushFont(g_font_bold, 0);
        ImGui::Text("New %s", info(ed.proto.type).name);
        ImGui::PopFont();
        ImGui::TextDisabled("Click on the canvas to place. R rotates, Esc cancels.");
        ImGui::Separator();
        prop_editor(ws, ed.proto, false);
    } else if (!ed.sel.comps.empty()) {
        auto& cs = ed.circ().comps;
        CompType t = cs[ed.sel.comps[0]].type;
        bool same = std::ranges::all_of(ed.sel.comps, [&](u32 i) { return cs[i].type == t; });
        ImGui::PushFont(g_font_bold, 0);
        if (ed.sel.comps.size() == 1) ImGui::Text("%s", info(t).name);
        else ImGui::Text("%zu components%s", ed.sel.comps.size(), same ? "" : " (mixed)");
        ImGui::PopFont();
        if (ed.sel.comps.size() == 1) {
            const auto& k = cs[ed.sel.comps[0]];
            ImGui::TextDisabled("at (%d, %d)", k.pos.x, k.pos.y);
        }
        ImGui::Separator();
        if (same) {
            Component tmp = cs[ed.sel.comps[0]];
            if (auto set = prop_editor(ws, tmp, ed.sel.comps.size() > 1)) ed.edit_props(set);
        }
        // live port values
        if (ed.sel.comps.size() == 1 && live(ws)) {
            const u32 ci = ed.sel.comps[0];
            const auto& L = ed.layouts()[ci];
            if (!L.ports.empty() && ImGui::CollapsingHeader("Port values", ImGuiTreeNodeFlags_DefaultOpen)) {
                if (ImGui::BeginTable("ports", 3, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
                    for (u32 i = 0; i < L.ports.size(); ++i) {
                        ImGui::TableNextRow();
                        ImGui::TableNextColumn();
                        ImGui::TextDisabled("%s", L.ports[i].dir == PortDir::In ? "in" : L.ports[i].dir == PortDir::Out ? "out" : "io");
                        ImGui::TableNextColumn();
                        ImGui::TextUnformatted(L.ports[i].name.empty() ? std::to_string(i).c_str() : L.ports[i].name.c_str());
                        ImGui::TableNextColumn();
                        if (auto v = port_value(ws, ci, i)) {
                            ImGui::PushFont(g_font_mono, 0);
                            ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(value_color(*v) | 0xff000000), "%s", format_value(*v).c_str());
                            ImGui::PopFont();
                        }
                    }
                    ImGui::EndTable();
                }
            }
        }
    } else if (!ed.sel.wires.empty()) {
        ImGui::Text("%zu wire segment(s)", ed.sel.wires.size());
    } else {
        ImGui::TextDisabled("Nothing selected.");
        ImGui::Spacing();
        ImGui::TextWrapped("Pick a component on the left and click to place it. Drag from a pin or anywhere on a wire to draw a wire "
                           "(it routes around parts; hold Alt for a plain L). Click an input pin to toggle it. "
                           "Free pins show as rings, wire ends that connect to nothing as orange dots.");
    }
    ImGui::End();
}

// ---------------------------------------------------------------------------
// memory (hex) editor

void memory_window(Workspace& ws) {
    Editor& ed = ws.ed;
    if (ws.mem_comp < 0 || ws.mem_comp >= int(ed.circ().comps.size())) { ws.mem_comp = -1; return; }
    Component& c = ed.circ().comps[ws.mem_comp];
    if (c.type != CompType::RAM && c.type != CompType::ROM) { ws.mem_comp = -1; return; }
    bool open = true;
    ImGui::SetNextWindowSize({560, 420}, ImGuiCond_FirstUseEver);
    std::string title = std::format("{} contents{}###memwin", info(c.type).name, c.p.label.empty() ? "" : " - " + c.p.label);
    if (!ImGui::Begin(title.c_str(), &open)) { ImGui::End(); if (!open) ws.mem_comp = -1; return; }
    const u64 size = 1ull << c.p.sel;
    const int w = c.p.width, digits = std::max(1, (w + 3) / 4);
    const i32 si = sim_index(ws, u32(ws.mem_comp));
    const bool is_ram = c.type == CompType::RAM, ram_live = is_ram && si >= 0 && live(ws);

    if (ImGui::Button("Load...")) ws.requests.push_back(Request::LoadMemory);
    ImGui::SameLine();
    if (ImGui::Button("Save...")) ws.requests.push_back(Request::SaveMemory);
    ImGui::SameLine();
    if (ImGui::Button("Clear")) {
        ed.edit_props([](Component& k) { k.p.data.clear(); });
        if (ram_live) for (u64 a = 0; a < size; ++a) ws.sim.send({.kind = SimCommand::MemWrite, .comp = u32(si), .a = a, .b = 0});
    }
    ImGui::SameLine();
    ImGui::TextDisabled(ram_live ? "live RAM contents (edits go to the running simulation)" : is_ram ? "initial contents" : "ROM contents");

    const int cols = digits <= 2 ? 16 : 8;
    const u64 rows = (size + cols - 1) / cols;
    ImGui::PushFont(g_font_mono, 0);
    ImGui::BeginChild("##hex", {0, 0}, ImGuiChildFlags_Borders);
    ImGuiListClipper clip;
    clip.Begin(int(std::min<u64>(rows, 1u << 24)));
    const float cell = ImGui::CalcTextSize("0").x * float(digits) + 10;
    while (clip.Step()) {
        u64 first = u64(clip.DisplayStart) * cols, count = u64(clip.DisplayEnd - clip.DisplayStart) * cols;
        if (ram_live) ws.sim.send({.kind = SimCommand::MemView, .comp = u32(si), .a = first, .b = count});
        for (int r = clip.DisplayStart; r < clip.DisplayEnd; ++r) {
            u64 base = u64(r) * cols;
            ImGui::TextDisabled("%0*llx:", std::max(4, (c.p.sel + 3) / 4), (unsigned long long)base);
            for (int k = 0; k < cols && base + k < size; ++k) {
                u64 addr = base + k;
                u64 val = 0;
                if (ram_live) {
                    const auto& m = ws.snap->mem;
                    if (ws.snap->mem_comp == u32(si) && addr >= ws.snap->mem_offset && addr - ws.snap->mem_offset < m.size()) val = m[addr - ws.snap->mem_offset];
                } else if (addr < c.p.data.size()) val = c.p.data[addr];
                ImGui::SameLine(0, k == cols / 2 ? 14 : 6);
                ImGui::PushID(int(addr & 0x7fffffff));
                if (ws.mem_edit_addr == i64(addr)) {
                    ImGui::SetNextItemWidth(cell);
                    if (ImGui::IsWindowFocused() && !ImGui::IsAnyItemActive()) ImGui::SetKeyboardFocusHere();
                    if (ImGui::InputText("##e", ws.mem_edit_buf, sizeof ws.mem_edit_buf,
                                         ImGuiInputTextFlags_CharsHexadecimal | ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll)) {
                        u64 nv = std::strtoull(ws.mem_edit_buf, nullptr, 16) & width_mask(w);
                        if (ram_live) ws.sim.send({.kind = SimCommand::MemWrite, .comp = u32(si), .a = addr, .b = nv});
                        else ed.edit_props([&](Component& kk) { if (kk.p.data.size() <= addr) kk.p.data.resize(addr + 1); kk.p.data[addr] = nv; });
                        ws.mem_edit_addr = addr + 1 < size ? i64(addr + 1) : -1;
                        u64 next = 0;
                        if (!ram_live && addr + 1 < c.p.data.size()) next = c.p.data[addr + 1];
                        std::snprintf(ws.mem_edit_buf, sizeof ws.mem_edit_buf, "%0*llx", digits, (unsigned long long)next);
                    }
                    if (ImGui::IsKeyPressed(ImGuiKey_Escape)) ws.mem_edit_addr = -1;
                } else {
                    auto s = std::format("{:0{}x}", val, digits);
                    if (ImGui::Selectable(s.c_str(), false, 0, {cell - 8, 0})) {
                        ws.mem_edit_addr = i64(addr);
                        std::snprintf(ws.mem_edit_buf, sizeof ws.mem_edit_buf, "%s", s.c_str());
                    }
                    if (val == 0) { /* zeros are drawn dimmer via style below */ }
                }
                ImGui::PopID();
            }
        }
    }
    ImGui::EndChild();
    ImGui::PopFont();
    ImGui::End();
    if (!open) ws.mem_comp = -1;
}

// ---------------------------------------------------------------------------
// timing view

void timing_window(Workspace& ws) {
    if (!ws.show_timing) return;
    if (!ImGui::Begin("Timing", &ws.show_timing)) { ImGui::End(); return; }
    const Snapshot* s = ws.snap;
    ImGui::Checkbox("Follow", &ws.timing_follow);
    ImGui::SameLine();
    ImGui::SetNextItemWidth(140);
    ImGui::SliderFloat("##zoom", &ws.timing_px, 2.f, 60.f, "%.0f px/tick", ImGuiSliderFlags_Logarithmic);
    ImGui::SameLine();
    if (!s || s->trace_nports == 0 || s->trace_ticks.empty()) {
        ImGui::TextDisabled("Pins, probes and clocks in the main circuit are recorded here.");
        ImGui::End();
        return;
    }
    const u32 np = s->trace_nports;
    const std::size_t ns = s->trace_ticks.size();
    ImGui::TextDisabled("%zu samples, ticks %llu..%llu", ns, (unsigned long long)s->trace_ticks.front(), (unsigned long long)s->trace_ticks.back());

    const float row_h = ImGui::GetFrameHeight() + 6, name_w = 130;
    ImGui::BeginChild("##wave", {0, 0}, ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 o = ImGui::GetCursorScreenPos();
    const u64 t0 = s->trace_ticks.front(), t1 = s->trace_ticks.back();
    const float px = ws.timing_px;
    const float total_w = float(t1 - t0 + 1) * px + name_w + 20;
    ImGui::Dummy({total_w, row_h * float(np) + 8});
    if (ws.timing_follow) ImGui::SetScrollX(ImGui::GetScrollMaxX());
    const float sx = ImGui::GetScrollX();
    const float view_w = ImGui::GetWindowWidth();
    auto xpos = [&](u64 t) { return o.x + name_w + float(t - t0) * px; };

    // tick grid
    u64 step = px >= 10 ? 1 : px >= 2 ? 10 : 100;
    for (u64 t = t0 - t0 % step; t <= t1 + 1; t += step) {
        float x = xpos(t);
        if (x < o.x + sx + name_w || x > o.x + sx + view_w) continue;
        dl->AddLine({x, o.y}, {x, o.y + row_h * float(np)}, ImGui::GetColorU32(ImGuiCol_TableBorderLight));
    }
    for (u32 r = 0; r < np && r < ws.trace.size(); ++r) {
        const float y0 = o.y + float(r) * row_h + 4, y1 = y0 + row_h - 8, ym = 0.5f * (y0 + y1);
        const int w = ws.trace[r].width;
        for (std::size_t i = 0; i < ns; ++i) {
            const u64 ta = s->trace_ticks[i], tb = i + 1 < ns ? s->trace_ticks[i + 1] : t1 + 1;
            float xa = xpos(ta), xb = xpos(tb);
            if (xb < o.x + sx + name_w || xa > o.x + sx + view_w) continue;
            const WordVal wv = s->trace_vals[i * np + r];
            Value v{wv.v, wv.x, u8(w)};
            ImU32 col = value_color(v);
            if (w == 1) {
                int b = v.bit(0);
                float y = b == 1 ? y0 : b == 0 ? y1 : ym;
                if (b == 3) dl->AddRectFilled({xa, y0}, {xb, y1}, (col & 0x00ffffff) | 0x40000000);
                dl->AddLine({xa, y}, {xb, y}, col, 2.f);
                if (i > 0) {
                    const WordVal pw = s->trace_vals[(i - 1) * np + r];
                    int pb = Value{pw.v, pw.x, 1}.bit(0);
                    float py = pb == 1 ? y0 : pb == 0 ? y1 : ym;
                    if (py != y) dl->AddLine({xa, py}, {xa, y}, col, 2.f);
                }
            } else {
                const float bev = std::min(3.f, (xb - xa) * 0.3f);
                ImVec2 pts[6] = {{xa, ym}, {xa + bev, y0}, {xb - bev, y0}, {xb, ym}, {xb - bev, y1}, {xa + bev, y1}};
                dl->AddPolyline(pts, 6, v.x ? col : g_col.val[1], ImDrawFlags_Closed, 1.5f);
                auto txt = format_value(v);
                ImVec2 ts = ImGui::CalcTextSize(txt.c_str());
                if (ts.x + 8 < xb - xa) dl->AddText({0.5f * (xa + xb) - ts.x / 2, ym - ts.y / 2}, g_col.text, txt.c_str());
            }
        }
        // name column (pinned while scrolling)
        float nx = o.x + sx;
        dl->AddRectFilled({nx, y0 - 4}, {nx + name_w - 6, y1 + 4}, ImGui::GetColorU32(ImGuiCol_WindowBg));
        dl->AddText({nx + 6, ym - ImGui::GetFontSize() / 2}, g_col.text, ws.trace[r].name.c_str());
    }
    ImGui::EndChild();
    ImGui::End();
}

// ---------------------------------------------------------------------------
// menus, toolbar, status

// Draw a toolbar button, highlighted when `on`, and register it as the click target `target`
// (the label can change, as in Run / Pause; the target name does not).
bool tool_button(Workspace& ws, const char* target, const char* label, bool on, const char* tip, ImVec2 size = {0, 0}) {
    if (on) ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_HeaderActive));
    bool r = ImGui::Button(label, size);
    mark_target(ws, target);
    if (on) ImGui::PopStyleColor();
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) ImGui::SetTooltip("%s", tip);
    return r;
}

export void set_running(Workspace& ws, bool run) {
    ws.running = run;
    ws.sim.send({.kind = SimCommand::Run, .a = run ? 1u : 0u});
}

export void set_freq(Workspace& ws, double f) {
    ws.freq = f;
    ws.sim.send({.kind = SimCommand::Freq, .f = f});
}

constexpr double kFreqs[] = {0.5, 1, 2, 4, 8, 16, 32, 64, 128, 256, 1000, 4000, 16000, 64000, 256000, 1e6, 0};
std::string freq_label(double f) {
    if (f <= 0) return "Max";
    if (f >= 1e6) return std::format("{:g} MHz", f / 1e6);
    if (f >= 1e3) return std::format("{:g} kHz", f / 1e3);
    return std::format("{:g} Hz", f);
}

// Begin a top-level menu of the menu bar and register its title as the click target
// `menu.<label>`. The rectangle is computed before BeginMenu: once the menu is open, the
// last ImGui item is its popup window, not the title.
bool bar_menu(Workspace& ws, const char* label) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    mark_target(ws, std::format("menu.{}", label), p,
                {p.x + ImGui::CalcTextSize(label).x + ImGui::GetStyle().ItemSpacing.x, p.y + ImGui::GetFontSize()});
    return ImGui::BeginMenu(label);
}

// Draw an item of the top-level menu `menu` and register it as the click target
// `menu.<menu>.<label>`. Returns true when the item was picked.
bool bar_item(Workspace& ws, const char* menu, const char* label, const char* shortcut = nullptr, bool enabled = true) {
    const bool picked = ImGui::MenuItem(label, shortcut, false, enabled);
    mark_target(ws, std::format("menu.{}.{}", menu, label));
    return picked;
}

// Draw the modal `About VibeSim` dialog, opening it when Help > About... was picked.
// Call it in the host window, outside the menu bar: a popup opened inside a menu would
// belong to that menu's ID stack and close with it.
void about_dialog(Workspace& ws) {
    if (ws.about_open) { ImGui::OpenPopup("About VibeSim"); ws.about_open = false; }
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, {0.5f, 0.5f});
    if (!ImGui::BeginPopupModal("About VibeSim", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
    ImGui::PushFont(g_font_bold);
    ImGui::TextUnformatted("VibeSim");
    ImGui::PopFont();
    ImGui::TextUnformatted("A Logisim-style digital logic simulator");
    ImGui::TextUnformatted("https://github.com/cadu-unb/vibesim");
    ImGui::Spacing();
    const bool ok = ImGui::Button("OK");
    mark_target(ws, "about.ok");
    if (ok) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}

void menu_bar(Workspace& ws) {
    Editor& ed = ws.ed;
    if (!ImGui::BeginMenuBar()) return;
    if (bar_menu(ws, "File")) {
        if (ImGui::MenuItem("New", "Ctrl+N")) ws.requests.push_back(Request::New);
        if (ImGui::MenuItem("Open...", "Ctrl+O")) ws.requests.push_back(Request::Open);
        if (ImGui::MenuItem("Save", "Ctrl+S")) ws.requests.push_back(Request::Save);
        if (ImGui::MenuItem("Save As...", "Ctrl+Shift+S")) ws.requests.push_back(Request::SaveAs);
        ImGui::Separator();
        if (ImGui::MenuItem("Export view as PNG...")) ws.requests.push_back(Request::ExportPng);
        ImGui::Separator();
        if (ImGui::MenuItem("Quit", "Ctrl+Q")) ws.requests.push_back(Request::Quit);
        ImGui::EndMenu();
    }
    if (bar_menu(ws, "Edit")) {
        if (ImGui::MenuItem("Undo", "Ctrl+Z", false, ed.can_undo())) ed.undo();
        if (ImGui::MenuItem("Redo", "Ctrl+Y", false, ed.can_redo())) ed.redo();
        ImGui::Separator();
        bool any = !ed.sel.empty();
        if (ImGui::MenuItem("Cut", "Ctrl+X", false, any)) { ImGui::SetClipboardText(ed.copy_text().c_str()); ed.delete_selection(); }
        if (ImGui::MenuItem("Copy", "Ctrl+C", false, any)) ImGui::SetClipboardText(ed.copy_text().c_str());
        if (ImGui::MenuItem("Paste", "Ctrl+V")) if (auto t = ImGui::GetClipboardText()) ed.paste_text(t, std::nullopt);
        if (ImGui::MenuItem("Duplicate", "Ctrl+D", false, any)) ed.duplicate();
        if (ImGui::MenuItem("Delete", "Del", false, any)) ed.delete_selection();
        ImGui::Separator();
        if (ImGui::MenuItem("Select all", "Ctrl+A")) ed.select_all();
        if (ImGui::MenuItem("Rotate", "R", false, !ed.sel.comps.empty() || ed.tool == Tool::Place)) ed.rotate_selection();
        if (ImGui::MenuItem(ed.sel.empty() ? "Tidy all wires" : "Tidy selected wires", "Ctrl+L")) ed.tidy_wires();
        if (ImGui::MenuItem(ed.sel.comps.size() >= 2 ? "Auto-arrange selection" : "Auto-arrange circuit", "Ctrl+Shift+L")) { ed.arrange(); ws.fit_request = ed.sel.comps.size() < 2; }
        ImGui::EndMenu();
    }
    if (bar_menu(ws, "Project")) {
        const int n = int(ed.proj.circuits.size());
        if (bar_item(ws, "Project", "Add Circuit...")) {
            add_numbered_circuit(ed);
            ws.rename_open = true; ws.rename_index = ed.view;
            std::snprintf(ws.rename_buf, sizeof ws.rename_buf, "%s", ed.proj.circuits[ed.view].name.c_str());
        }
        // Logisim items VibeSim has no function for yet stay in their Logisim position,
        // disabled, in this menu and in Window and Help.
        if (ImGui::BeginMenu("Load Library", false)) ImGui::EndMenu();
        ImGui::MenuItem("Unload Libraries...", nullptr, false, false);
        ImGui::Separator();
        if (bar_item(ws, "Project", "Move Circuit Up", nullptr, ed.view > 0)) ed.move_circuit(ed.view, -1);
        if (bar_item(ws, "Project", "Move Circuit Down", nullptr, ed.view < n - 1)) ed.move_circuit(ed.view, +1);
        if (bar_item(ws, "Project", "Set As Main Circuit", nullptr, ed.view != ed.proj.main)) set_view_as_main(ed);
        if (bar_item(ws, "Project", "Remove Circuit", nullptr, n > 1)) ed.delete_circuit(ed.view);
        ImGui::MenuItem("Revert to Default Appearance", nullptr, false, false);
        ImGui::Separator();
        ImGui::MenuItem("View Toolbox", nullptr, false, false);
        ImGui::MenuItem("View Simulation Tree", nullptr, false, false);
        ImGui::MenuItem("Edit Circuit Layout", nullptr, false, false);
        ImGui::MenuItem("Edit Circuit Appearance", nullptr, false, false);
        ImGui::Separator();
        ImGui::MenuItem("Analyze Circuit", nullptr, false, false);
        ImGui::MenuItem("Get Circuit Statistics", nullptr, false, false);
        ImGui::Separator();
        ImGui::MenuItem("Options...", nullptr, false, false);
        ImGui::EndMenu();
    }
    if (bar_menu(ws, "Simulate")) {
        if (ImGui::MenuItem(ws.running ? "Pause clock" : "Run clock", "Ctrl+K")) set_running(ws, !ws.running);
        if (ImGui::MenuItem("Tick once", "Ctrl+T")) ws.sim.send({.kind = SimCommand::Tick, .a = 1});
        if (ImGui::MenuItem("Full cycle", "Ctrl+Shift+T")) ws.sim.send({.kind = SimCommand::Tick, .a = 2});
        if (ImGui::MenuItem("Propagation step", "Ctrl+I")) ws.sim.send({.kind = SimCommand::Step});
        if (ImGui::MenuItem("Reset", "Ctrl+R")) ws.sim.send({.kind = SimCommand::Reset});
        if (ImGui::BeginMenu("Tick frequency")) {
            for (double f : kFreqs)
                if (ImGui::MenuItem(freq_label(f).c_str(), nullptr, ws.freq == f)) set_freq(ws, f);
            ImGui::EndMenu();
        }
        ImGui::EndMenu();
    }
    if (bar_menu(ws, "Window")) {
        if (bar_item(ws, "Window", "Minimize", "Ctrl+M")) ws.requests.push_back(Request::Minimize);
        if (bar_item(ws, "Window", "Maximize")) ws.requests.push_back(Request::Maximize);
        if (bar_item(ws, "Window", "Close", "Ctrl+W")) ws.requests.push_back(Request::Quit);
        ImGui::Separator();
        ImGui::MenuItem("Combinational Analysis", nullptr, false, false);
        ImGui::MenuItem("Preferences", nullptr, false, false);
        ImGui::Separator();
        // The list of open project windows: there is only one, so it is always the selected
        // entry and picking it does nothing.
        const auto slash = ed.path.find_last_of('/');
        const std::string project = ed.path.empty() ? "Untitled" : ed.path.substr(slash == std::string::npos ? 0 : slash + 1);
        ImGui::MenuItem((project + "##project").c_str(), nullptr, true);
        mark_target(ws, "menu.Window.project");
        ImGui::EndMenu();
    }
    if (bar_menu(ws, "Help")) {
        ImGui::MenuItem("Tutorial", nullptr, false, false);
        ImGui::MenuItem("User's Guide", nullptr, false, false);
        ImGui::MenuItem("Library Reference", nullptr, false, false);
        ImGui::Separator();
        if (bar_item(ws, "Help", "About...")) ws.about_open = true;
        ImGui::EndMenu();
    }
    if (bar_menu(ws, "View")) {
        if (ImGui::MenuItem("Dark theme", nullptr, ws.dark)) { ws.dark = !ws.dark; apply_theme(ws.dark, ws.ui_scale); ws.scene_dirty = true; }
        ImGui::MenuItem("Grid", "G", &ws.grid);
        ImGui::MenuItem("Smart wire routing", nullptr, &ws.ed.smart_wires);
        if (ImGui::MenuItem("Zoom to fit", "F")) ws.fit_request = true;
        if (ImGui::MenuItem("Reset zoom", "0")) ws.cam.zoom = 14;
        if (ImGui::BeginMenu("Scrolling")) {
            if (ImGui::MenuItem("Auto (touchpad pans, wheel zooms)", nullptr, ws.scroll_mode == Workspace::ScrollAuto)) ws.scroll_mode = Workspace::ScrollAuto;
            if (ImGui::MenuItem("Always zoom", nullptr, ws.scroll_mode == Workspace::ScrollZooms)) ws.scroll_mode = Workspace::ScrollZooms;
            if (ImGui::MenuItem("Always pan (Ctrl+scroll zooms)", nullptr, ws.scroll_mode == Workspace::ScrollPans)) ws.scroll_mode = Workspace::ScrollPans;
            ImGui::EndMenu();
        }
        ImGui::MenuItem("Timing diagram", nullptr, &ws.show_timing);
        ImGui::MenuItem("Performance overlay", "F3", &ws.stats);
        ImGui::MenuItem("ImGui demo", nullptr, &ws.show_demo);
        ImGui::EndMenu();
    }
    ImGui::EndMenuBar();
    about_dialog(ws);
}

void toolbar(Workspace& ws) {
    Editor& ed = ws.ed;
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {10, 5});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {4, 4});
    if (tool_button(ws, "tool.select", "Select", ed.tool == Tool::Select, "Select, move, draw wires from pins or wires, click inputs to toggle (1)")) ed.select_tool(Tool::Select);
    ImGui::SameLine();
    if (tool_button(ws, "tool.wire", "Wire", ed.tool == Tool::Wire, "Draw wires from anywhere (2)")) ed.select_tool(Tool::Wire);
    ImGui::SameLine();
    if (tool_button(ws, "tool.poke", "Poke", ed.tool == Tool::Poke, "Poke: toggle inputs, press buttons, open memories (3)")) ed.select_tool(Tool::Poke);
    ImGui::SameLine(0, 18);
    if (tool_button(ws, "tool.run", ws.running ? "Pause" : "Run", ws.running, "Run / pause the clock (Ctrl+K)", {70, 0})) set_running(ws, !ws.running);
    ImGui::SameLine();
    if (tool_button(ws, "tool.tick", "Tick", false, "Advance clocks by one tick (Ctrl+T)")) ws.sim.send({.kind = SimCommand::Tick, .a = 1});
    ImGui::SameLine();
    if (tool_button(ws, "tool.reset", "Reset", false, "Reset simulation state (Ctrl+R)")) ws.sim.send({.kind = SimCommand::Reset});
    ImGui::SameLine();
    ImGui::SetNextItemWidth(110);
    if (ImGui::BeginCombo("##freq", freq_label(ws.freq).c_str())) {
        for (double f : kFreqs) if (ImGui::Selectable(freq_label(f).c_str(), ws.freq == f)) set_freq(ws, f);
        ImGui::EndCombo();
    }
    if (ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) ImGui::SetTooltip("Tick frequency (each tick toggles 1:1 clocks)");
    ImGui::SameLine(0, 18);
    if (tool_button(ws, "tool.undo", "Undo", false, "Ctrl+Z")) ed.undo();
    ImGui::SameLine();
    if (tool_button(ws, "tool.redo", "Redo", false, "Ctrl+Y")) ed.redo();
    ImGui::SameLine();
    if (tool_button(ws, "tool.rotate", "Rotate", false, "R")) ed.rotate_selection();
    ImGui::SameLine();
    if (tool_button(ws, "tool.tidy", "Tidy", false, "Re-route wiring cleanly: the selected nets, or every net if nothing is selected (Ctrl+L)")) ed.tidy_wires();
    ImGui::SameLine();
    if (tool_button(ws, "tool.arrange", "Arrange", false, "Auto-arrange components left-to-right by signal flow and re-route their wires: "
                                      "the selection (2+ parts) or the whole circuit (Ctrl+Shift+L)")) {
        ws.fit_request = ed.sel.comps.size() < 2;
        ed.arrange();
    }
    ImGui::SameLine();
    if (tool_button(ws, "tool.fit", "Fit", false, "Zoom to fit (F)")) ws.fit_request = true;
    ImGui::PopStyleVar(2);
}

void status_bar(Workspace& ws) {
    const Snapshot* s = ws.snap;
    Editor& ed = ws.ed;
    std::string sim;
    if (!s || !s->nl) sim = "idle";
    else if (s->oscillating) sim = "OSCILLATION - stopped";
    else if (s->running) sim = std::format("running {:.0f} ticks/s", s->tick_rate);
    else sim = "stopped";
    ImU32 sc = s && s->oscillating ? g_col.err : s && s->running ? g_col.val[1] : g_col.text_dim;
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(sc | 0xff000000));
    ImGui::TextUnformatted(sim.c_str());
    ImGui::PopStyleColor();
    ImGui::SameLine(0, 24);
    ImGui::TextDisabled("tick %llu", s ? (unsigned long long)s->ticks : 0ull);
    ImGui::SameLine(0, 24);
    ImGui::TextDisabled("%zu components, %zu wires", ed.circ().comps.size(), ed.circ().wires.size());
    if (ws.nl && !ws.nl->errors.empty()) {
        ImGui::SameLine(0, 24);
        ImGui::TextColored(ImGui::ColorConvertU32ToFloat4(g_col.err | 0xff000000), "%zu error(s)", ws.nl->errors.size());
        if (ImGui::IsItemHovered()) {
            ImGui::BeginTooltip();
            for (auto& e : ws.nl->errors) ImGui::Text("%s: %s", ed.proj.circuits[e.circuit].name.c_str(), e.msg.c_str());
            ImGui::EndTooltip();
        }
    }
    if (!ed.status.empty()) { ImGui::SameLine(0, 24); ImGui::TextDisabled("%s", ed.status.c_str()); }
    std::string right = std::format("{:.0f} fps", ws.fps);
    ImGui::SameLine(ImGui::GetWindowWidth() - ImGui::CalcTextSize(right.c_str()).x - 16);
    ImGui::TextDisabled("%s", right.c_str());
}

void stats_overlay(Workspace& ws) {
    if (!ws.stats) return;
    ImGui::SetNextWindowPos({ws.canvas_max.x - 12, ws.canvas_min.y + 40}, ImGuiCond_Always, {1, 0});
    ImGui::SetNextWindowBgAlpha(0.85f);
    ImGui::Begin("##stats", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoInputs |
                                         ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav);
    ImGui::PushFont(g_font_mono, 0);
    ImGui::Text("frame   %6.2f ms  (%.0f fps)", ws.frame_ms, ws.fps);
    ImGui::Text("shapes  %zu  lines %zu", ws.scene.shapes.size(), ws.scene.lines.size());
    if (ws.nl) ImGui::Text("netlist %zu comps, %u words", ws.nl->comps.size(), ws.nl->nwords);
    if (ws.snap) {
        static u64 last_evals = 0;
        static double last_t = 0, rate = 0;
        double t = ImGui::GetTime();
        if (t - last_t > 0.5) { rate = double(ws.snap->evals - last_evals) / (t - last_t); last_evals = ws.snap->evals; last_t = t; }
        ImGui::Text("sim     %.0f ticks/s", ws.snap->tick_rate);
        ImGui::Text("evals   %.2f M/s", rate / 1e6);
    }
    ImGui::PopFont();
    ImGui::End();
}

void shortcuts(Workspace& ws) {
    ImGuiIO& io = ImGui::GetIO();
    Editor& ed = ws.ed;
    if (io.WantTextInput) return;
    auto chord = [](ImGuiKeyChord k) { return ImGui::IsKeyChordPressed(k, ImGuiInputFlags_RouteGlobal); };
    if (chord(ImGuiMod_Ctrl | ImGuiKey_N)) ws.requests.push_back(Request::New);
    if (chord(ImGuiMod_Ctrl | ImGuiKey_O)) ws.requests.push_back(Request::Open);
    if (chord(ImGuiMod_Ctrl | ImGuiKey_S)) ws.requests.push_back(Request::Save);
    if (chord(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S)) ws.requests.push_back(Request::SaveAs);
    if (chord(ImGuiMod_Ctrl | ImGuiKey_Q) || chord(ImGuiMod_Ctrl | ImGuiKey_W)) ws.requests.push_back(Request::Quit);
    if (chord(ImGuiMod_Ctrl | ImGuiKey_M)) ws.requests.push_back(Request::Minimize);
    if (chord(ImGuiMod_Ctrl | ImGuiKey_Z)) ed.undo();
    if (chord(ImGuiMod_Ctrl | ImGuiKey_Y) || chord(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z)) ed.redo();
    if (chord(ImGuiMod_Ctrl | ImGuiKey_C) && !ed.sel.empty()) ImGui::SetClipboardText(ed.copy_text().c_str());
    if (chord(ImGuiMod_Ctrl | ImGuiKey_X) && !ed.sel.empty()) { ImGui::SetClipboardText(ed.copy_text().c_str()); ed.delete_selection(); }
    if (chord(ImGuiMod_Ctrl | ImGuiKey_V)) {
        if (auto t = ImGui::GetClipboardText()) {
            bool over = ImGui::IsMouseHoveringRect(ws.canvas_min, ws.canvas_max);
            ed.paste_text(t, over ? std::optional(ed.hover_grid) : std::nullopt);
        }
    }
    if (chord(ImGuiMod_Ctrl | ImGuiKey_D)) ed.duplicate();
    if (chord(ImGuiMod_Ctrl | ImGuiKey_A)) ed.select_all();
    if (chord(ImGuiMod_Ctrl | ImGuiKey_L)) ed.tidy_wires();
    if (chord(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_L)) { ws.fit_request = ed.sel.comps.size() < 2; ed.arrange(); }
    if (chord(ImGuiMod_Ctrl | ImGuiKey_K)) set_running(ws, !ws.running);
    if (chord(ImGuiMod_Ctrl | ImGuiKey_T)) ws.sim.send({.kind = SimCommand::Tick, .a = 1});
    if (chord(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_T)) ws.sim.send({.kind = SimCommand::Tick, .a = 2});
    if (chord(ImGuiMod_Ctrl | ImGuiKey_I)) ws.sim.send({.kind = SimCommand::Step});
    if (chord(ImGuiMod_Ctrl | ImGuiKey_R)) ws.sim.send({.kind = SimCommand::Reset});
    if (io.KeyCtrl || io.KeyAlt || io.KeySuper) return;
    if (ImGui::IsKeyPressed(ImGuiKey_Delete) || ImGui::IsKeyPressed(ImGuiKey_Backspace)) ed.delete_selection();
    if (ImGui::IsKeyPressed(ImGuiKey_R)) ed.rotate_selection(io.KeyShift ? 3 : 1);
    if (ImGui::IsKeyPressed(ImGuiKey_Escape)) ed.cancel();
    if (ImGui::IsKeyPressed(ImGuiKey_1)) ed.select_tool(Tool::Select);
    if (ImGui::IsKeyPressed(ImGuiKey_2)) ed.select_tool(Tool::Wire);
    if (ImGui::IsKeyPressed(ImGuiKey_3)) ed.select_tool(Tool::Poke);
    if (ImGui::IsKeyPressed(ImGuiKey_F)) ws.fit_request = true;
    if (ImGui::IsKeyPressed(ImGuiKey_G)) ws.grid = !ws.grid;
    if (ImGui::IsKeyPressed(ImGuiKey_0)) ws.cam.zoom = 14;
    if (ImGui::IsKeyPressed(ImGuiKey_F3)) ws.stats = !ws.stats;
    Vec2i nudge{};
    if (ImGui::IsKeyPressed(ImGuiKey_LeftArrow)) nudge.x = -1;
    if (ImGui::IsKeyPressed(ImGuiKey_RightArrow)) nudge.x = 1;
    if (ImGui::IsKeyPressed(ImGuiKey_UpArrow)) nudge.y = -1;
    if (ImGui::IsKeyPressed(ImGuiKey_DownArrow)) nudge.y = 1;
    if (nudge != Vec2i{} && !ed.sel.empty()) ed.move_selection(nudge);
}

void default_layout(ImGuiID dock) {
    ImGui::DockBuilderRemoveNode(dock);
    ImGui::DockBuilderAddNode(dock, ImGuiDockNodeFlags_DockSpace);
    ImGui::DockBuilderSetNodeSize(dock, ImGui::GetMainViewport()->Size);
    ImGuiID left, rest, right, center, bottom, left_bottom;
    ImGui::DockBuilderSplitNode(dock, ImGuiDir_Left, 0.17f, &left, &rest);
    ImGui::DockBuilderSplitNode(rest, ImGuiDir_Right, 0.22f, &right, &center);
    ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, 0.24f, &bottom, &center);
    ImGui::DockBuilderSplitNode(left, ImGuiDir_Down, 0.25f, &left_bottom, &left);
    ImGui::DockBuilderDockWindow("Components", left);
    ImGui::DockBuilderDockWindow("Circuits", left_bottom);
    ImGui::DockBuilderDockWindow("Properties", right);
    ImGui::DockBuilderDockWindow("Timing", bottom);
    ImGui::DockBuilderDockWindow("Canvas", center);
    if (ImGuiDockNode* n = ImGui::DockBuilderGetNode(center)) n->LocalFlags |= ImGuiDockNodeFlags_NoTabBar;
    ImGui::DockBuilderFinish(dock);
}

} // namespace vs

export namespace vs {

void draw_ui(Workspace& ws) {
    ws.targets.clear();
    shortcuts(ws);

    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);
    ImGui::SetNextWindowViewport(vp->ID);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {8, 4});
    ImGui::Begin("##host", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoDocking |
                                        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNavFocus | ImGuiWindowFlags_NoSavedSettings);
    ImGui::PopStyleVar(3);
    menu_bar(ws);
    toolbar(ws);
    const float status_h = ImGui::GetFrameHeight() + 4;
    ImGuiID dock = ImGui::GetID("##dock");
    if (ws.first_frame) {
        ws.first_frame = false;
        if (!ImGui::DockBuilderGetNode(dock) || ImGui::DockBuilderGetNode(dock)->IsLeafNode()) default_layout(dock);
    }
    ImVec2 avail = ImGui::GetContentRegionAvail();
    ImGui::DockSpace(dock, {avail.x, avail.y - status_h}, ImGuiDockNodeFlags_PassthruCentralNode * 0);
    ImGui::Separator();
    status_bar(ws);
    ImGui::End();

    palette_window(ws);
    circuits_window(ws);
    properties_window(ws);
    timing_window(ws);
    canvas_window(ws);
    memory_window(ws);
    stats_overlay(ws);
    if (ws.show_demo) ImGui::ShowDemoWindow(&ws.show_demo);
}

// Draw the icon sheet (`--icon-sheet`): a window over the whole work area with one cell per
// component type, in kTypes order, 10 per row. Each cell shows the icon large, the icon at
// palette size and the type name; a type without an icon shows MISSING in red.
// Call after draw_ui so it ends up on top.
void icon_sheet_window(Workspace& ws) {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);
    ImGui::SetNextWindowViewport(vp->ID);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0);
    ImGui::Begin("##icon_sheet", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings |
                                              ImGuiWindowFlags_NoMove);
    ImGui::PopStyleVar();
    // the docked panels are focused after this window appears and would cover it
    ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());

    constexpr int kCols = 10;
    const int count = int(CompType::Count), rows = (count + kCols - 1) / kCols;
    const float s = ws.ui_scale;
    const float big = 48 * s, small = kPaletteIconPx * s, gap = 10 * s;
    const ImVec2 origin = ImGui::GetCursorScreenPos(), avail = ImGui::GetContentRegionAvail();
    const float cw = avail.x / kCols, ch = avail.y / float(rows);
    ImDrawList* dl = ImGui::GetWindowDrawList();
    for (int t = 0; t < count; ++t) {
        const ImVec2 a{origin.x + cw * float(t % kCols), origin.y + ch * float(t / kCols)};
        dl->AddRect(a, {a.x + cw, a.y + ch}, ImGui::GetColorU32(ImGuiCol_Border));
        const float name_h = ImGui::GetFontSize();
        const float y = a.y + (ch - big - gap - name_h) / 2; // top of the drawing
        const auto icon = icon_of(CompType(t));
        if (!icon.empty()) {
            const float x = a.x + (cw - big - gap - small) / 2;
            draw_icon(dl, icon, {x, y}, big);
            draw_icon(dl, icon, {x + big + gap, y + (big - small) / 2}, small);
        } else {
            const ImVec2 ts = ImGui::CalcTextSize("MISSING");
            dl->AddText({a.x + (cw - ts.x) / 2, y + (big - ts.y) / 2}, g_col.err, "MISSING");
        }
        const char* name = kTypes[t].name;
        const ImVec2 ns = ImGui::CalcTextSize(name);
        dl->AddText({a.x + (cw - ns.x) / 2, y + big + gap}, g_col.text, name);
    }
    ImGui::End();
}

} // namespace vs
