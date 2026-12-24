// Application: main loop, compile-on-edit, file I/O, screenshots, demo circuit.
module;
#include <cstdio>  // snprintf/memcpy/atoi/atof: declaring them here avoids GCC 15.2 ICE
#include <cstdlib> // (nonnull_arg_p) when they are only reached via import std
#include <cstring>
#include <imgui.h>
export module vs.app;
import std;
import vs.model;
import vs.sim;
import vs.editor;
import vs.io;
import vs.render;
import vs.scene;
import vs.platform;
import vs.ui;

namespace vs {

// ---- minimal PNG writer (stored deflate blocks; no external deps) -------------
u32 crc32(const u8* d, std::size_t n, u32 c = 0) {
    static u32 table[256] = {};
    if (!table[1])
        for (u32 i = 0; i < 256; ++i) {
            u32 k = i;
            for (int j = 0; j < 8; ++j) k = (k & 1) ? 0xedb88320u ^ (k >> 1) : k >> 1;
            table[i] = k;
        }
    c = ~c;
    for (std::size_t i = 0; i < n; ++i) c = table[(c ^ d[i]) & 255] ^ (c >> 8);
    return ~c;
}

bool write_png(const std::string& path, const std::vector<u8>& rgba, int w, int h) {
    std::vector<u8> raw;
    raw.reserve(std::size_t(w * 4 + 1) * h);
    for (int y = 0; y < h; ++y) {
        raw.push_back(0);
        raw.insert(raw.end(), rgba.begin() + std::ptrdiff_t(y) * w * 4, rgba.begin() + std::ptrdiff_t(y + 1) * w * 4);
    }
    std::vector<u8> z = {0x78, 0x01};
    u32 a = 1, b = 0;
    for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
    for (std::size_t off = 0; off < raw.size() || off == 0;) {
        std::size_t n = std::min<std::size_t>(65535, raw.size() - off);
        bool last = off + n >= raw.size();
        z.push_back(last ? 1 : 0);
        z.push_back(u8(n)); z.push_back(u8(n >> 8)); z.push_back(u8(~n)); z.push_back(u8(~n >> 8));
        z.insert(z.end(), raw.begin() + std::ptrdiff_t(off), raw.begin() + std::ptrdiff_t(off + n));
        off += n;
        if (last) break;
    }
    u32 adler = (b << 16) | a;
    for (int i = 3; i >= 0; --i) z.push_back(u8(adler >> (8 * i)));

    std::ofstream f(path, std::ios::binary);
    if (!f) return false;
    auto be32 = [&](u32 v) { u8 t[4] = {u8(v >> 24), u8(v >> 16), u8(v >> 8), u8(v)}; f.write(reinterpret_cast<char*>(t), 4); };
    auto chunk = [&](const char* type, const std::vector<u8>& data) {
        be32(u32(data.size()));
        std::vector<u8> td(type, type + 4);
        td.insert(td.end(), data.begin(), data.end());
        f.write(reinterpret_cast<const char*>(td.data()), std::streamsize(td.size()));
        be32(crc32(td.data(), td.size()));
    };
    const u8 sig[8] = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1a, '\n'};
    f.write(reinterpret_cast<const char*>(sig), 8);
    std::vector<u8> ihdr = {u8(w >> 24), u8(w >> 16), u8(w >> 8), u8(w), u8(h >> 24), u8(h >> 16), u8(h >> 8), u8(h), 8, 6, 0, 0, 0};
    chunk("IHDR", ihdr);
    chunk("IDAT", z);
    chunk("IEND", {});
    return bool(f);
}

// ---- demo circuit ------------------------------------------------------------------
Project demo_project() {
    Project p;
    p.circuits.push_back({.name = "main"});
    Circuit& c = p.circuits[0];
    auto add = [&](CompType t, int x, int y, auto&& f) { Component k = make_component(t); k.pos = {x, y}; f(k); c.add(k); };
    auto none = [](Component&) {};
    auto wire = [&](int x0, int y0, int x1, int y1) { c.wires.push_back(Wire::make({x0, y0}, {x1, y1})); };

    add(CompType::Text, 6, 4, [](Component& k) { k.p.label = "Half adder"; });
    add(CompType::PinIn, 10, 10, [](Component& k) { k.p.label = "A"; k.p.value = 1; });
    add(CompType::PinIn, 10, 16, [](Component& k) { k.p.label = "B"; });
    add(CompType::Xor, 24, 11, none);
    add(CompType::And, 24, 19, none);
    add(CompType::PinOut, 30, 11, [](Component& k) { k.p.label = "Sum"; });
    add(CompType::LED, 30, 19, [](Component& k) { k.p.label = "Carry"; });
    wire(10, 10, 20, 10);
    wire(14, 10, 14, 18); wire(14, 18, 20, 18);
    wire(10, 16, 17, 16); wire(17, 12, 17, 16); wire(17, 16, 17, 20); wire(17, 12, 20, 12); wire(17, 20, 20, 20);
    wire(24, 11, 30, 11);
    wire(24, 19, 30, 19);

    add(CompType::Text, 6, 25, [](Component& k) { k.p.label = "Counter + display"; });
    add(CompType::Clock, 10, 32, none);
    add(CompType::Counter, 16, 28, [](Component& k) { k.p.width = 4; k.p.value = 15; });
    add(CompType::HexDisplay, 28, 24, none);
    add(CompType::LED, 22, 31, [](Component& k) { k.p.label = "carry"; k.p.color = 0xffb020ff; });
    wire(10, 32, 13, 32); wire(13, 32, 13, 35); wire(13, 35, 16, 35);
    wire(21, 29, 26, 29); wire(26, 29, 26, 34); wire(26, 34, 30, 34); wire(30, 31, 30, 34);
    wire(21, 31, 22, 31);

    add(CompType::Text, 40, 4, [](Component& k) { k.p.label = "8-bit adder"; });
    add(CompType::PinIn, 44, 10, [](Component& k) { k.p.label = "X"; k.p.width = 8; k.p.value = 0x2a; });
    add(CompType::PinIn, 44, 14, [](Component& k) { k.p.label = "Y"; k.p.width = 8; k.p.value = 0x17; });
    add(CompType::Adder, 56, 12, [](Component& k) { k.p.width = 8; });
    add(CompType::PinOut, 62, 12, [](Component& k) { k.p.label = "X+Y"; k.p.width = 8; });
    add(CompType::LED, 54, 18, [](Component& k) { k.p.label = "carry"; });
    wire(44, 10, 48, 10); wire(48, 10, 48, 11); wire(48, 11, 52, 11);
    wire(44, 14, 48, 14); wire(48, 13, 48, 14); wire(48, 13, 52, 13);
    wire(56, 12, 62, 12);
    wire(54, 14, 54, 18);
    return p;
}

// One of every component type, laid out on a grid (visual QA / screenshots).
Project gallery_project() {
    Project p;
    p.circuits.push_back({.name = "gallery"});
    p.circuits.push_back({.name = "half adder"});
    {
        Circuit& h = p.circuits[1];
        auto add = [&](CompType t, int x, int y, std::string label) { Component k = make_component(t); k.pos = {x, y}; k.p.label = label; h.add(k); };
        add(CompType::PinIn, 0, 0, "a");
        add(CompType::PinIn, 0, 4, "b");
        add(CompType::PinOut, 10, 0, "s");
        add(CompType::PinOut, 10, 4, "c");
    }
    Circuit& c = p.circuits[0];
    int col = 0, row = 0;
    for (std::size_t t = 0; t < std::size_t(CompType::Count); ++t) {
        Component k = make_component(CompType(t));
        Layout L = layout_of(k, &p);
        k.pos = {6 + col * 13 - L.body.min.x, 6 + row * 15 - L.body.min.y};
        if (k.type == CompType::SubCircuit) k.p.sub = "half adder";
        if (k.type == CompType::Text) k.p.label = "Text label";
        if (k.type == CompType::Tunnel) k.p.label = "net";
        if (k.type == CompType::Nand) k.p.negate = 1;
        c.add(k);
        Component lbl = make_component(CompType::Text);
        lbl.pos = {6 + col * 13, 4 + row * 15};
        lbl.p.label = info(CompType(t)).name;
        c.add(lbl);
        if (++col == 10) { col = 0; ++row; }
    }
    return p;
}

std::string base_name(const std::string& path) {
    auto s = path.find_last_of('/');
    return s == std::string::npos ? path : path.substr(s + 1);
}

struct Args {
    std::string load, screenshot;
    int frames = 6, width = 1500, height = 900;
    bool demo = false, gallery = false, light = false, run = false, hidden = false, stats = false;
    std::string save_demo;
    double zoom = 0, cx = 0, cy = 0; // screenshot camera override (zoom > 0)
    double freq = -1;                // initial tick frequency (-1 = default)
    std::string script;              // UI automation script (see run_script)
    double scale = 0;                // UI scale override (<= 0 = use the monitor's content scale)
    bool empty = false;
    bool icon_sheet = false;         // cover the window with the icon sheet (visual check of the icons)
};

enum DialogTag { TagOpen = 1, TagSaveAs, TagExport, TagLoadMem, TagSaveMem };

class App {
public:
    explicit App(Args a) : args_(std::move(a)) {}

    int run() {
        if (!platform::init("VibeSim", args_.width, args_.height, args_.hidden, args_.screenshot.empty())) return 1;
        ws_ = std::make_unique<Workspace>();
        Workspace& ws = *ws_;
        if (!ws.canvas.init(platform::gl_proc)) return 1;
        // --scale pins the UI scale so screenshots look the same on any monitor
        ws.ui_scale = args_.scale > 0 ? float(args_.scale) : platform::content_scale();
        ws.dark = !args_.light;
        load_fonts(ws.ui_scale);
        apply_theme(ws.dark, ws.ui_scale);
        if (!args_.screenshot.empty()) ImGui::GetIO().IniFilename = nullptr;

        if (!args_.load.empty()) open_file(args_.load);
        else if (args_.gallery) ws.ed.set_project(gallery_project(), "");
        else if (args_.empty) ws.ed.new_project();
        else if (args_.demo || !args_.screenshot.empty()) ws.ed.set_project(demo_project(), "");
        if (args_.freq >= 0) ws.freq = args_.freq;
        ws.sim.send({.kind = SimCommand::Freq, .f = ws.freq});
        if (args_.run) set_running(ws, true);
        ws.stats = args_.stats;

        int frame = 0;
        double last = platform::now();
        for (;;) {
            if (!platform::pump_events(false)) {
                // closing the window with unsaved work asks first
                if (ws.ed.dirty && args_.screenshot.empty() && !quit_confirmed_) { platform::cancel_quit(); ask(Pending::Quit); }
                else break;
            }
            {
                auto g = platform::gestures();
                ws.pinch = g.pinch;
                ws.touchpad_scroll = g.touchpad_scroll;
            }
            double now = platform::now();
            ws.frame_ms = float((now - last) * 1000);
            ws.fps = ws.fps * 0.9f + 0.1f * float(1.0 / std::max(now - last, 1e-6));
            if (frame > 10) worst_frame_ms_ = std::max(worst_frame_ms_, ws.frame_ms);
            last = now;

            handle_dialogs();
            sync_compile();
            ws.snap = &ws.sim.snapshot();
            resolve_view();
            sync_scene();
            update_wire_states();

            if (args_.zoom > 0 && frame == 3) {
                ws.fit_frames = 0;
                ws.cam.zoom = args_.zoom;
                ws.cam.x = args_.cx - (ws.canvas_max.x - ws.canvas_min.x) / 2 / args_.zoom;
                ws.cam.y = args_.cy - (ws.canvas_max.y - ws.canvas_min.y) / 2 / args_.zoom;
            }
            run_script(frame);
            platform::new_frame();
            ImGui::NewFrame();
            const double tu = platform::now();
            draw_ui(ws);
            if (args_.icon_sheet) icon_sheet_window(ws);
            if (args_.stats && platform::now() - tu > 0.02) std::println("ui {:.1f} ms", (platform::now() - tu) * 1e3);
            handle_events();
            handle_requests();
            confirm_modal();
            ImGui::Render();

            auto [w, h] = platform::drawable_size();
            CanvasRenderer::bind_default_framebuffer();
            CanvasRenderer::viewport(w, h);
            CanvasRenderer::clear_screen(0.1f, 0.1f, 0.11f);
            platform::render_draw_data();

            if (!export_path_.empty()) { export_canvas(export_path_, w, h); export_path_.clear(); }
            if (args_.screenshot.empty()) ++frame;
            if (!args_.screenshot.empty() && ++frame >= args_.frames) {
                auto px = CanvasRenderer::read_pixels(w, h);
                bool ok = write_png(args_.screenshot, px, w, h);
                if (args_.stats) {
                    std::string hwm;
                    std::ifstream st("/proc/self/status");
                    for (std::string l; std::getline(st, l);) if (l.starts_with("VmHWM")) hwm = l;
                    std::println("last frame {:.2f} ms, avg fps {:.0f}, worst frame {:.1f} ms, ticks/s {:.0f}, ticks {}, {}",
                                 ws.frame_ms, ws.fps, worst_frame_ms_, ws.snap ? ws.snap->tick_rate : 0.0,
                                 ws.snap ? ws.snap->ticks : 0, hwm);
                }
                std::println("{} {} ({}x{})", ok ? "wrote" : "FAILED to write", args_.screenshot, w, h);
                break;
            }
            platform::swap();
            update_title();
        }
        ws_.reset();
        platform::shutdown();
        return 0;
    }

private:
    Args args_;
    std::unique_ptr<Workspace> ws_;
    std::string export_path_;
    std::string title_;
    float worst_frame_ms_ = 0;
    enum class Pending { None, New, Open, Quit } pending_ = Pending::None;
    bool confirm_open_ = false, quit_confirmed_ = false;

    // UI automation for end-to-end checks. One command per line, executed in order,
    // one command per frame (so ImGui sees separate events):
    //   move <wx> <wy>   mouse to a world position on the canvas
    //   down | up        left button
    //   click <wx> <wy>  move + down + up      dblclick <wx> <wy>
    //   uiclick <px> <py>  click at a window pixel (reaches panels and the toolbar,
    //                      which world coordinates cannot address)
    //   uiclick @<name>  click the centre of a named target of the last frame (see
    //                    Workspace::targets); the name runs to the end of the line
    //   key <A-Z|0-9|Escape|Delete>
    //   place <Type Name>  start placing a component type
    //   wait <frames>    tidy  (tidy all wires)
    std::vector<std::string> script_;
    std::size_t script_pc_ = 0;
    int script_wait_ = 0;
    std::vector<std::function<void()>> script_queue_;
    void run_script(int frame) {
        if (args_.script.empty()) return;
        if (frame == 0) {
            std::ifstream f(args_.script);
            for (std::string line; std::getline(f, line);) if (!line.empty() && line[0] != '#') script_.push_back(line);
        }
        if (frame < 5) return; // let the layout settle
        ImGuiIO& io = ImGui::GetIO();
        Workspace& ws = *ws_;
        auto screen = [&](double wx, double wy) {
            return ImVec2(ws.canvas_min.x + float((wx - ws.cam.x) * ws.cam.zoom), ws.canvas_min.y + float((wy - ws.cam.y) * ws.cam.zoom));
        };
        if (!script_queue_.empty()) { script_queue_.front()(); script_queue_.erase(script_queue_.begin()); return; }
        if (script_wait_ > 0) { --script_wait_; return; }
        if (script_pc_ >= script_.size()) return;
        std::istringstream in(script_[script_pc_++]);
        std::string cmd;
        in >> cmd;
        if (cmd == "move" || cmd == "click" || cmd == "dblclick") {
            double x, y;
            in >> x >> y;
            ImVec2 p = screen(x, y);
            io.AddMousePosEvent(p.x, p.y);
            for (int n = cmd == "click" ? 1 : cmd == "dblclick" ? 2 : 0; n > 0; --n) {
                script_queue_.push_back([&io] { io.AddMouseButtonEvent(0, true); });
                script_queue_.push_back([&io] { io.AddMouseButtonEvent(0, false); });
            }
        } else if (cmd == "uiclick") {
            float px = 0, py = 0;
            if ((in >> std::ws).peek() == '@') {
                in.get();
                std::string name;
                std::getline(in, name);
                while (!name.empty() && std::isspace(static_cast<unsigned char>(name.back()))) name.pop_back(); // CRLF files
                auto it = ws.targets.find(name);
                if (it == ws.targets.end()) { std::println(std::cerr, "script: unknown target '{}'", name); return; }
                px = (it->second.min.x + it->second.max.x) / 2;
                py = (it->second.min.y + it->second.max.y) / 2;
            } else in >> px >> py;
            io.AddMousePosEvent(px, py);
            script_queue_.push_back([&io] { io.AddMouseButtonEvent(0, true); });
            script_queue_.push_back([&io] { io.AddMouseButtonEvent(0, false); });
        } else if (cmd == "down") io.AddMouseButtonEvent(0, true);
        else if (cmd == "up") io.AddMouseButtonEvent(0, false);
        else if (cmd == "wait") in >> script_wait_;
        else if (cmd == "scroll") { // touchpad two-finger scroll
            float dx = 0, dy = 0;
            in >> dx >> dy;
            io.AddMouseWheelEvent(-dx, dy);
            ws.touchpad_scroll = true;
        } else if (cmd == "wheel") { // mouse wheel notches
            float dy = 0;
            in >> dy;
            io.AddMouseWheelEvent(0, dy);
        } else if (cmd == "pinch") in >> ws.pinch;
        else if (cmd == "tidy") { ws.ed.sel.clear(); ws.ed.tidy_wires(); }
        else if (cmd == "arrange") { ws.ed.sel.clear(); ws.ed.arrange(); ws.fit_request = true; }
        else if (cmd == "place") {
            std::string rest;
            std::getline(in >> std::ws, rest);
            if (auto t = type_from_name(rest)) ws.ed.begin_place(*t);
            else std::println(std::cerr, "script: unknown type '{}'", rest);
        } else if (cmd == "key") {
            std::string k;
            in >> k;
            ImGuiKey key = ImGuiKey_None;
            if (k.size() == 1 && k[0] >= 'A' && k[0] <= 'Z') key = ImGuiKey(ImGuiKey_A + (k[0] - 'A'));
            else if (k.size() == 1 && k[0] >= '0' && k[0] <= '9') key = ImGuiKey(ImGuiKey_0 + (k[0] - '0'));
            else if (k == "Escape") key = ImGuiKey_Escape;
            else if (k == "Delete") key = ImGuiKey_Delete;
            io.AddKeyEvent(key, true);
            script_queue_.push_back([&io, key] { io.AddKeyEvent(key, false); });
        } else std::println(std::cerr, "script: unknown command '{}'", cmd);
    }

    void open_file(const std::string& path) {
        auto p = load_file(path);
        if (!p) { ws_->ed.status = "Open failed: " + p.error(); std::println(std::cerr, "{}", p.error()); return; }
        ws_->ed.set_project(std::move(*p), path);
        ws_->fit_request = true;
        ws_->ed.status = "Opened " + base_name(path);
    }

    void save_to(const std::string& path) {
        std::string p = path;
        if (!p.ends_with(".vsim")) p += ".vsim";
        if (save_file(ws_->ed.proj, p)) { ws_->ed.path = p; ws_->ed.dirty = false; ws_->ed.status = "Saved " + base_name(p); }
        else ws_->ed.status = "Save failed: " + p;
    }

    void sync_compile() {
        Workspace& ws = *ws_;
        if (ws.compiled_rev == ws.ed.proj.rev) return;
        ws.compiled_rev = ws.ed.proj.rev;
        const double t0 = platform::now();
        ws.nl = compile(ws.ed.proj, ++ws.generation);
        if (args_.stats) std::println("compile {:.1f} ms", (platform::now() - t0) * 1e3);
        ws.sim.send({.kind = SimCommand::Load, .nl = ws.nl});
        // trace pins, probes and clocks of the top-level instance
        ws.trace.clear();
        std::vector<u32> ports;
        if (!ws.nl->instances.empty()) {
            const Instance& top = ws.nl->instances[0];
            const Circuit& c = ws.ed.proj.circuits[top.circuit];
            std::array<int, std::size_t(CompType::Count)> counter{};
            for (u32 k = 0; k < c.comps.size() && ws.trace.size() < 64; ++k) {
                const auto& comp = c.comps[k];
                if (comp.type != CompType::PinIn && comp.type != CompType::PinOut && comp.type != CompType::Probe && comp.type != CompType::Clock) continue;
                int n = counter[std::size_t(comp.type)]++;
                std::string name = comp.p.label.empty() ? std::format("{} {}", info(comp.type).name, n) : comp.p.label;
                u32 port = top.comp_port[k];
                ws.trace.push_back({name, port, ws.nl->ports[port].width});
                ports.push_back(port);
            }
        }
        ws.sim.send({.kind = SimCommand::Trace, .ports = std::move(ports)});
        ws.scene_dirty = true;
    }

    int last_view_ = -1, last_inst_ = -2;
    u64 last_display_rev_ = 0;
    void resolve_view() {
        Workspace& ws = *ws_;
        Editor& ed = ws.ed;
        int inst = -1;
        if (ws.nl && !ws.nl->instances.empty()) {
            inst = 0;
            for (u32 k : ed.view_path) {
                const Instance& I = ws.nl->instances[inst];
                if (k >= I.comp_child.size() || I.comp_child[k] < 0) { inst = -1; break; }
                inst = I.comp_child[k];
            }
            if (inst >= 0 && ws.nl->instances[inst].circuit != ed.view) inst = -1;
        }
        ws.view_inst = inst;
        if (ed.view != last_view_ || inst != last_inst_ || ed.display_rev() != last_display_rev_) {
            ws.scene_dirty = true;
            last_view_ = ed.view;
            last_inst_ = inst;
            last_display_rev_ = ed.display_rev();
        }
    }

    void sync_scene() {
        Workspace& ws = *ws_;
        if (!ws.scene_dirty) return;
        ws.scene_dirty = false;
        Editor& ed = ws.ed;
        const CircuitView* view = nullptr;
        std::vector<u8> widths;
        if (ws.nl && ed.view < int(ws.nl->views.size()) && ws.nl->views[ed.view].valid) {
            view = &ws.nl->views[ed.view];
            int inst = ws.view_inst;
            if (inst < 0)
                for (int i = 0; i < int(ws.nl->instances.size()); ++i)
                    if (ws.nl->instances[i].circuit == ed.view) { inst = i; break; }
            if (inst >= 0) widths = group_widths(*ws.nl, ws.nl->instances[inst]);
        }
        const double t0 = platform::now();
        const auto& lays = ed.layouts();
        const double t1 = platform::now();
        const auto* pv = ed.preview();
        build_scene(ws.scene, ed.display_circ(), lays, view, view ? &widths : nullptr, g_scene_pal, pv ? &pv->wire_src : nullptr);
        if (args_.stats) std::println("layouts {:.1f} ms, scene {:.1f} ms", (t1 - t0) * 1e3, (platform::now() - t1) * 1e3);
        ws.canvas.set_geometry(ws.scene.shapes, ws.scene.lines, ws.scene.deco);
        ws.wire_states.clear();
        ws.canvas.set_wire_states(ws.wire_states);
    }

    void update_wire_states() {
        Workspace& ws = *ws_;
        if (ws.view_inst < 0 || !ws.snap || ws.snap->nl != ws.nl) return;
        compute_wire_states(ws.wire_states, *ws.nl, ws.nl->views[ws.ed.view], ws.nl->instances[ws.view_inst], ws.snap->words);
        ws.canvas.set_wire_states(ws.wire_states);
    }

    void handle_events() {
        Workspace& ws = *ws_;
        Editor& ed = ws.ed;
        auto events = std::move(ed.events);
        ed.events.clear();
        for (auto& e : events) {
            if (e.comp >= ed.circ().comps.size()) continue;
            const Component& k = ed.circ().comps[e.comp];
            const i32 si = sim_index(ws, e.comp);
            switch (e.kind) {
            case EditorEvent::Poke:
                if (si >= 0) ws.sim.send({.kind = SimCommand::Poke, .comp = u32(si), .val = Value::known(e.value, k.p.width)});
                else ed.status = ws.view_inst > 0 ? "Pins inside a subcircuit are driven by its parent" : "Circuit is not being simulated";
                break;
            case EditorEvent::Button:
                if (si >= 0) ws.sim.send({.kind = SimCommand::Button, .comp = u32(si), .a = e.value});
                break;
            case EditorEvent::EditValue:
                ws.edit_value_comp = int(e.comp);
                std::snprintf(ws.edit_buf, sizeof ws.edit_buf, "%llx", (unsigned long long)k.p.value);
                ws.open_value_popup = true;
                break;
            case EditorEvent::OpenMemory: ws.mem_comp = int(e.comp); break;
            case EditorEvent::Drill: {
                int sub = ed.proj.find(k.p.sub);
                if (sub < 0) break;
                std::vector<u32> path;
                if (ws.view_inst >= 0) { path = ed.view_path; path.push_back(e.comp); }
                ed.set_view(sub, std::move(path));
                ws.fit_request = true;
                break;
            }
            }
        }
    }

    void handle_requests() {
        Workspace& ws = *ws_;
        auto reqs = std::move(ws.requests);
        ws.requests.clear();
        for (auto r : reqs) {
            switch (r) {
            case Request::New: if (ws.ed.dirty) ask(Pending::New); else do_new(); break;
            case Request::Open: if (ws.ed.dirty) ask(Pending::Open); else platform::open_dialog(TagOpen, platform::FilterCircuit, ""); break;
            case Request::Save:
                if (ws.ed.path.empty()) platform::save_dialog(TagSaveAs, platform::FilterCircuit, "circuit.vsim");
                else save_to(ws.ed.path);
                break;
            case Request::SaveAs: platform::save_dialog(TagSaveAs, platform::FilterCircuit, ws.ed.path.empty() ? "circuit.vsim" : ws.ed.path); break;
            case Request::ExportPng: platform::save_dialog(TagExport, platform::FilterPng, "circuit.png"); break;
            case Request::LoadMemory: platform::open_dialog(TagLoadMem, platform::FilterAny, ""); break;
            case Request::SaveMemory: platform::save_dialog(TagSaveMem, platform::FilterAny, "memory.hex"); break;
            case Request::Minimize: platform::minimize_window(); break;
            case Request::Maximize: platform::maximize_window(); break;
            case Request::Quit: if (ws.ed.dirty) ask(Pending::Quit); else { quit_confirmed_ = true; platform::request_quit(); } break;
            }
        }
    }

    void do_new() {
        ws_->ed.new_project();
        ws_->fit_request = true;
        ws_->mem_comp = -1;
    }

    void ask(Pending p) { pending_ = p; confirm_open_ = true; }

    void confirm_modal() {
        if (confirm_open_) { ImGui::OpenPopup("Unsaved changes"); confirm_open_ = false; }
        if (!ImGui::BeginPopupModal("Unsaved changes", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) return;
        ImGui::Text("The current project has unsaved changes.");
        ImGui::Text("Discard them?");
        ImGui::Spacing();
        if (ImGui::Button("Discard", {110, 0})) {
            switch (pending_) {
            case Pending::New: do_new(); break;
            case Pending::Open: platform::open_dialog(TagOpen, platform::FilterCircuit, ""); break;
            case Pending::Quit: quit_confirmed_ = true; platform::request_quit(); break;
            case Pending::None: break;
            }
            pending_ = Pending::None;
            ImGui::CloseCurrentPopup();
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", {110, 0})) { pending_ = Pending::None; ImGui::CloseCurrentPopup(); }
        ImGui::EndPopup();
    }

    void handle_dialogs() {
        while (auto r = platform::poll_dialog()) {
            auto& [tag, path] = *r;
            switch (tag) {
            case TagOpen: open_file(path); break;
            case TagSaveAs: save_to(path); break;
            case TagExport: export_path_ = path.ends_with(".png") ? path : path + ".png"; break;
            case TagLoadMem: load_memory(path); break;
            case TagSaveMem: save_memory(path); break;
            }
        }
    }

    void load_memory(const std::string& path) {
        Workspace& ws = *ws_;
        if (ws.mem_comp < 0) return;
        std::ifstream f(path);
        if (!f) { ws.ed.status = "Cannot read " + path; return; }
        std::vector<u64> data;
        std::string tok;
        while (f >> tok) {
            if (tok.starts_with("v2.0") || tok == "raw") continue; // Logisim image header
            if (auto star = tok.find('*'); star != std::string::npos) { // run-length "N*value"
                u64 n = std::strtoull(tok.substr(0, star).c_str(), nullptr, 10), v = std::strtoull(tok.c_str() + star + 1, nullptr, 16);
                data.insert(data.end(), std::min<u64>(n, 1u << 24), v);
            } else data.push_back(std::strtoull(tok.c_str(), nullptr, 16));
        }
        Component& k = ws.ed.circ().comps[ws.mem_comp];
        u64 size = 1ull << k.p.sel;
        if (data.size() > size) data.resize(size);
        for (auto& d : data) d &= width_mask(k.p.width);
        ws.ed.edit_props([&](Component& c) { c.p.data = data; });
        const i32 si = sim_index(ws, u32(ws.mem_comp));
        if (k.type == CompType::RAM && si >= 0)
            for (u64 a = 0; a < size; ++a) ws.sim.send({.kind = SimCommand::MemWrite, .comp = u32(si), .a = a, .b = a < data.size() ? data[a] : 0});
        ws.ed.status = std::format("Loaded {} words", data.size());
    }

    void save_memory(const std::string& path) {
        Workspace& ws = *ws_;
        if (ws.mem_comp < 0) return;
        const Component& k = ws.ed.circ().comps[ws.mem_comp];
        std::ofstream f(path);
        f << "v2.0 raw\n";
        for (std::size_t i = 0; i < k.p.data.size(); ++i) f << std::format("{:x}{}", k.p.data[i], (i % 8 == 7) ? "\n" : " ");
        f << "\n";
        ws.ed.status = "Saved memory image";
    }

    void export_canvas(const std::string& path, int fbw, int fbh) {
        Workspace& ws = *ws_;
        auto px = CanvasRenderer::read_pixels(fbw, fbh);
        const float s = ImGui::GetIO().DisplayFramebufferScale.x;
        int x0 = std::clamp(int(ws.canvas_min.x * s), 0, fbw), y0 = std::clamp(int(ws.canvas_min.y * s), 0, fbh);
        int x1 = std::clamp(int(ws.canvas_max.x * s), 0, fbw), y1 = std::clamp(int(ws.canvas_max.y * s), 0, fbh);
        int w = x1 - x0, h = y1 - y0;
        if (w <= 0 || h <= 0) return;
        std::vector<u8> crop(std::size_t(w) * h * 4);
        for (int y = 0; y < h; ++y)
            std::memcpy(crop.data() + std::size_t(y) * w * 4, px.data() + (std::size_t(y0 + y) * fbw + x0) * 4, std::size_t(w) * 4);
        ws.ed.status = write_png(path, crop, w, h) ? "Exported " + base_name(path) : "Export failed";
    }

    void update_title() {
        const Editor& ed = ws_->ed;
        std::string t = std::format("{}{} - VibeSim", ed.dirty ? "* " : "", ed.path.empty() ? "untitled" : base_name(ed.path));
        if (t != title_) { title_ = t; platform::set_title(t); }
    }
};

} // namespace vs

export namespace vs {

int run_app(int argc, char** argv) {
    Args a;
    for (int i = 1; i < argc; ++i) {
        std::string_view s = argv[i];
        auto next = [&]() -> std::string { return i + 1 < argc ? argv[++i] : ""; };
        if (s == "--screenshot") a.screenshot = next();
        else if (s == "--frames") a.frames = std::max(1, std::atoi(next().c_str()));
        else if (s == "--size") { auto v = next(); std::sscanf(v.c_str(), "%dx%d", &a.width, &a.height); }
        else if (s == "--demo") a.demo = true;
        else if (s == "--gallery") a.gallery = true;
        else if (s == "--zoom") a.zoom = std::atof(next().c_str());
        else if (s == "--center") { auto v = next(); std::sscanf(v.c_str(), "%lf,%lf", &a.cx, &a.cy); }
        else if (s == "--light") a.light = true;
        else if (s == "--run") a.run = true;
        else if (s == "--freq") a.freq = std::atof(next().c_str());
        else if (s == "--hidden") a.hidden = true;
        else if (s == "--stats") a.stats = true;
        else if (s == "--script") a.script = next();
        else if (s == "--scale") a.scale = std::atof(next().c_str()); // non-numeric parses as 0 = ignored
        else if (s == "--empty") a.empty = true;
        else if (s == "--icon-sheet") a.icon_sheet = true;
        else if (s == "--save-demo") {
            auto path = next();
            bool ok = save_file(demo_project(), path);
            std::println("{} {}", ok ? "wrote" : "failed to write", path);
            return ok ? 0 : 1;
        } else if (s == "-h" || s == "--help") {
            std::println("usage: vibesim [file.vsim] [--demo] [--light] [--run] [--scale S] [--icon-sheet]\n"
                         "               [--screenshot out.png [--frames N] [--size WxH] [--hidden]]\n"
                         "               [--save-demo out.vsim]");
            return 0;
        } else if (!s.starts_with("-")) a.load = std::string(s);
    }
    App app(std::move(a));
    return app.run();
}

} // namespace vs
