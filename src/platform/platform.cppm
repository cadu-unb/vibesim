// SDL3 window + OpenGL context + ImGui backends + native file dialogs.
// SDL and the ImGui backends are confined to this module's global fragment.
module;
#include <SDL3/SDL.h>
#include <imgui.h>
#include <imgui_impl_sdl3.h>
#include <imgui_impl_opengl3.h>
export module vs.platform;
import std;

namespace vs::platform {

SDL_Window* g_window = nullptr;
SDL_GLContext g_gl = nullptr;
bool g_quit = false;

struct DialogResult {
    int tag;
    std::string path;
};
std::mutex g_dialog_mutex;
std::vector<DialogResult> g_dialog_results;

void SDLCALL dialog_callback(void* userdata, const char* const* files, int) {
    // May run on another thread: only hand the path to the main loop.
    int tag = int(reinterpret_cast<std::intptr_t>(userdata));
    if (!files || !files[0]) return;
    std::lock_guard l(g_dialog_mutex);
    g_dialog_results.push_back({tag, files[0]});
}

const SDL_DialogFileFilter kFilters[] = {{"VibeSim circuit", "vsim"}, {"All files", "*"}};
const SDL_DialogFileFilter kPngFilter[] = {{"PNG image", "png"}};
const SDL_DialogFileFilter kAnyFilter[] = {{"All files", "*"}};

} // namespace vs::platform

export namespace vs::platform {

enum DialogFilter { FilterCircuit, FilterPng, FilterAny };

bool init(const char* title, int w, int h, bool hidden) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::println(std::cerr, "SDL_Init failed: {}", SDL_GetError());
        return false;
    }
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);
    SDL_WindowFlags flags = SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (hidden) flags |= SDL_WINDOW_HIDDEN;
    g_window = SDL_CreateWindow(title, w, h, flags);
    if (!g_window) {
        std::println(std::cerr, "SDL_CreateWindow failed: {}", SDL_GetError());
        return false;
    }
    g_gl = SDL_GL_CreateContext(g_window);
    if (!g_gl) {
        std::println(std::cerr, "SDL_GL_CreateContext failed: {}", SDL_GetError());
        return false;
    }
    SDL_GL_MakeCurrent(g_window, g_gl);
    SDL_GL_SetSwapInterval(1);
    if (!hidden) SDL_ShowWindow(g_window);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard | ImGuiConfigFlags_DockingEnable;
    io.IniFilename = "vibesim.ini";
    ImGui_ImplSDL3_InitForOpenGL(g_window, g_gl);
    ImGui_ImplOpenGL3_Init("#version 330 core");
    return true;
}

float content_scale() {
    float s = SDL_GetDisplayContentScale(SDL_GetDisplayForWindow(g_window));
    return s > 0 ? s : 1.0f;
}

void shutdown() {
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    if (g_gl) SDL_GL_DestroyContext(g_gl);
    if (g_window) SDL_DestroyWindow(g_window);
    SDL_Quit();
}

// Returns false once the user asked to quit.
bool pump_events(bool wait) {
    SDL_Event e;
    if (wait && SDL_WaitEventTimeout(&e, 100)) {
        ImGui_ImplSDL3_ProcessEvent(&e);
        if (e.type == SDL_EVENT_QUIT) g_quit = true;
        if (e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && e.window.windowID == SDL_GetWindowID(g_window)) g_quit = true;
    }
    while (SDL_PollEvent(&e)) {
        ImGui_ImplSDL3_ProcessEvent(&e);
        if (e.type == SDL_EVENT_QUIT) g_quit = true;
        if (e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && e.window.windowID == SDL_GetWindowID(g_window)) g_quit = true;
    }
    return !g_quit;
}

void cancel_quit() { g_quit = false; }
void request_quit() { g_quit = true; }

void new_frame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplSDL3_NewFrame();
}

void render_draw_data() { ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData()); }

void swap() { SDL_GL_SwapWindow(g_window); }

std::pair<int, int> drawable_size() {
    int w = 0, h = 0;
    SDL_GetWindowSizeInPixels(g_window, &w, &h);
    return {w, h};
}

void* gl_proc(const char* name) { return reinterpret_cast<void*>(SDL_GL_GetProcAddress(name)); }

void set_title(const std::string& t) { SDL_SetWindowTitle(g_window, t.c_str()); }

void set_vsync(bool on) { SDL_GL_SetSwapInterval(on ? 1 : 0); }

double now() { return double(SDL_GetTicksNS()) * 1e-9; }

// Async native dialogs. Results come back through poll_dialog() on the main thread.
void open_dialog(int tag, DialogFilter filter, const std::string& default_path) {
    const SDL_DialogFileFilter* f = filter == FilterPng ? kPngFilter : filter == FilterAny ? kAnyFilter : kFilters;
    int n = filter == FilterCircuit ? 2 : 1;
    SDL_ShowOpenFileDialog(dialog_callback, reinterpret_cast<void*>(std::intptr_t(tag)), g_window, f, n,
                           default_path.empty() ? nullptr : default_path.c_str(), false);
}

void save_dialog(int tag, DialogFilter filter, const std::string& default_path) {
    const SDL_DialogFileFilter* f = filter == FilterPng ? kPngFilter : filter == FilterAny ? kAnyFilter : kFilters;
    int n = filter == FilterCircuit ? 2 : 1;
    SDL_ShowSaveFileDialog(dialog_callback, reinterpret_cast<void*>(std::intptr_t(tag)), g_window, f, n,
                           default_path.empty() ? nullptr : default_path.c_str());
}

std::optional<std::pair<int, std::string>> poll_dialog() {
    std::lock_guard l(g_dialog_mutex);
    if (g_dialog_results.empty()) return std::nullopt;
    auto r = std::move(g_dialog_results.front());
    g_dialog_results.erase(g_dialog_results.begin());
    return std::pair(r.tag, std::move(r.path));
}

} // namespace vs::platform
