// GPU canvas renderer.
//
// Static geometry (component bodies, wires) is uploaded once per edit as
// instance buffers. Component bodies are SDF-shaded quads (crisp at any zoom),
// wires are capsule-shaded quads. Wire colours come from a texture buffer
// holding one state byte per connection group, so the per-frame cost of the
// simulation's colouring is a single small buffer upload.
//
// GL is loaded here (constants are macros and can't cross module boundaries).
module;
#include <cstddef> // offsetof (a macro: not provided by import std)
#ifdef __MINGW32__
// SDL_opengl.h includes windows.h inside extern "C", which would give these intrinsics
// C linkage, clashing with the same declarations imported from module std.
#include <x86intrin.h>
#endif
#include <SDL3/SDL_opengl.h>
export module vs.render;
import std;
import vs.model;

namespace vs::gl {
#define VS_GL_FUNCS(X)                                                                                         \
    X(PFNGLCREATESHADERPROC, CreateShader) X(PFNGLSHADERSOURCEPROC, ShaderSource)                              \
    X(PFNGLCOMPILESHADERPROC, CompileShader) X(PFNGLGETSHADERIVPROC, GetShaderiv)                              \
    X(PFNGLGETSHADERINFOLOGPROC, GetShaderInfoLog) X(PFNGLCREATEPROGRAMPROC, CreateProgram)                    \
    X(PFNGLATTACHSHADERPROC, AttachShader) X(PFNGLLINKPROGRAMPROC, LinkProgram)                                \
    X(PFNGLGETPROGRAMIVPROC, GetProgramiv) X(PFNGLGETPROGRAMINFOLOGPROC, GetProgramInfoLog)                    \
    X(PFNGLDELETESHADERPROC, DeleteShader) X(PFNGLUSEPROGRAMPROC, UseProgram)                                  \
    X(PFNGLGETUNIFORMLOCATIONPROC, GetUniformLocation) X(PFNGLUNIFORM1FPROC, Uniform1f)                        \
    X(PFNGLUNIFORM2FPROC, Uniform2f) X(PFNGLUNIFORM4FVPROC, Uniform4fv) X(PFNGLUNIFORM1IPROC, Uniform1i)        \
    X(PFNGLGENVERTEXARRAYSPROC, GenVertexArrays) X(PFNGLBINDVERTEXARRAYPROC, BindVertexArray)                  \
    X(PFNGLGENBUFFERSPROC, GenBuffers) X(PFNGLBINDBUFFERPROC, BindBuffer) X(PFNGLBUFFERDATAPROC, BufferData)    \
    X(PFNGLBUFFERSUBDATAPROC, BufferSubData) X(PFNGLENABLEVERTEXATTRIBARRAYPROC, EnableVertexAttribArray)      \
    X(PFNGLVERTEXATTRIBPOINTERPROC, VertexAttribPointer) X(PFNGLVERTEXATTRIBIPOINTERPROC, VertexAttribIPointer) \
    X(PFNGLVERTEXATTRIBDIVISORPROC, VertexAttribDivisor) X(PFNGLDRAWARRAYSINSTANCEDPROC, DrawArraysInstanced)  \
    X(PFNGLGENFRAMEBUFFERSPROC, GenFramebuffers) X(PFNGLBINDFRAMEBUFFERPROC, BindFramebuffer)                  \
    X(PFNGLFRAMEBUFFERTEXTURE2DPROC, FramebufferTexture2D) X(PFNGLCHECKFRAMEBUFFERSTATUSPROC, CheckFramebufferStatus) \
    X(PFNGLTEXBUFFERPROC, TexBuffer) X(PFNGLACTIVETEXTUREPROC, ActiveTexture)                                  \
    X(PFNGLBLENDFUNCSEPARATEPROC, BlendFuncSeparate)

#define VS_DECL(type, name) type name = nullptr;
VS_GL_FUNCS(VS_DECL)
#undef VS_DECL

bool load(void* (*proc)(const char*)) {
    bool ok = true;
#define VS_LOAD(type, name)                                              \
    name = reinterpret_cast<type>(proc("gl" #name));                     \
    if (!name) { std::println(std::cerr, "missing GL function gl{}", #name); ok = false; }
    VS_GL_FUNCS(VS_LOAD)
#undef VS_LOAD
    return ok;
}

GLuint compile(GLenum type, const char* src) {
    GLuint s = CreateShader(type);
    ShaderSource(s, 1, &src, nullptr);
    CompileShader(s);
    GLint ok = 0;
    GetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[4096];
        GetShaderInfoLog(s, sizeof log, nullptr, log);
        std::println(std::cerr, "shader compile error:\n{}", log);
    }
    return s;
}

GLuint program(const char* vs, const char* fs) {
    GLuint p = CreateProgram();
    GLuint a = compile(GL_VERTEX_SHADER, vs), b = compile(GL_FRAGMENT_SHADER, fs);
    AttachShader(p, a);
    AttachShader(p, b);
    LinkProgram(p);
    GLint ok = 0;
    GetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[4096];
        GetProgramInfoLog(p, sizeof log, nullptr, log);
        std::println(std::cerr, "program link error:\n{}", log);
    }
    DeleteShader(a);
    DeleteShader(b);
    return p;
}
} // namespace vs::gl

namespace vs {

constexpr const char* kCommonVS = R"(
uniform vec2 u_cam;   // world coordinate at the viewport's top-left
uniform float u_zoom; // pixels per grid unit
uniform vec2 u_vp;    // viewport size in pixels
vec4 to_clip(vec2 world) {
    vec2 px = (world - u_cam) * u_zoom;
    vec2 ndc = px / u_vp * 2.0 - 1.0;
    return vec4(ndc.x, -ndc.y, 0.0, 1.0);
}
vec2 rot(vec2 p, uint f) {
    if (f == 1u) return vec2(-p.y, p.x);
    if (f == 2u) return -p;
    if (f == 3u) return vec2(p.y, -p.x);
    return p;
}
)";

constexpr const char* kShapeVS = R"(
layout(location = 0) in vec2 a_corner;
layout(location = 1) in vec4 a_rect;
layout(location = 2) in vec2 a_pos;
layout(location = 3) in uint a_flags;
layout(location = 4) in vec4 a_fill;
out vec2 v_local;
flat out vec4 v_rect;
flat out uint v_flags;
out vec4 v_fill;
void main() {
    float pad = 2.0 / u_zoom + 0.15;
    vec2 lo = a_rect.xy - pad, hi = a_rect.zw + pad;
    vec2 local = mix(lo, hi, a_corner);
    gl_Position = to_clip(a_pos + rot(local, (a_flags >> 8u) & 3u));
    v_local = local;
    v_rect = a_rect;
    v_flags = a_flags;
    v_fill = a_fill;
}
)";

constexpr const char* kShapeFS = R"(
in vec2 v_local;
flat in vec4 v_rect;
flat in uint v_flags;
in vec4 v_fill;
uniform float u_zoom;
uniform vec4 u_outline;
out vec4 o_color;

float sd_box(vec2 p, vec2 c, vec2 h, float r) {
    vec2 q = abs(p - c) - h + r;
    return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - r;
}
float sd_ellipse(vec2 p, vec2 ab) { // approximate, good near the boundary
    float k0 = length(p / ab), k1 = length(p / (ab * ab));
    return k0 * (k0 - 1.0) / max(k1, 1e-6);
}
// convert an implicit function to approximate pixel distance
float px_of(float f) { return f / max(fwidth(f), 1e-6); }
float sd_line_side(vec2 p, vec2 a, vec2 b) { // positive on the right of a->b
    vec2 d = normalize(b - a);
    return (p - a).x * d.y - (p - a).y * d.x;
}

void main() {
    vec2 p = v_local;
    uint shape = v_flags & 255u;
    bool bubble = ((v_flags >> 10u) & 1u) != 0u;
    float x0 = v_rect.x, y0 = v_rect.y, x1 = v_rect.z, y1 = v_rect.w;
    float cy = 0.5 * (y0 + y1), h = 0.5 * (y1 - y0);
    float lwpx = max(1.15, 0.11 * u_zoom); // outline width in pixels
    float br = 0.4;
    float xe = bubble ? x1 - 2.0 * br : x1;  // body end (before bubble)
    float dpx;           // signed distance in pixels, negative inside
    float extra = 1e9;   // extra stroke (XOR back arc), in pixels

    if (shape == 1u) { // AND
        float L = xe - x0, a = min(0.5 * L, h);
        float dr = sd_box(p, vec2(0.5 * (x0 + xe - a), cy), vec2(0.5 * (xe - a - x0), h), 0.0);
        float de = sd_ellipse(p - vec2(xe - a, cy), vec2(a, h));
        dpx = min(dr, de) * u_zoom;
    } else if (shape == 2u || shape == 3u) { // OR / XOR
        float xs = shape == 3u ? x0 + 0.5 : x0;
        float L = xe - xs;
        float t = clamp((p.y - cy) / h, -1.0, 1.0);
        float xb = xs + 0.28 * L * (1.0 - t * t);
        float xf = xs + 0.3 * L + 0.7 * L * pow(max(1.0 - pow(abs(t), 1.7), 0.0), 0.65);
        float f1 = px_of(xb - p.x), f2 = px_of(p.x - xf), f3 = (abs(p.y - cy) - h) * u_zoom;
        dpx = max(max(f1, f2), f3);
        if (shape == 3u && abs(p.y - cy) <= h) {
            float xa = x0 + 0.28 * L * (1.0 - t * t);
            extra = abs(px_of(p.x - xa)) - 0.5 * lwpx;
        }
    } else if (shape == 4u) { // triangle (buffer / NOT)
        vec2 a = vec2(x0, y0), b = vec2(xe, cy), c = vec2(x0, y1);
        float f1 = sd_line_side(p, a, b), f2 = sd_line_side(p, b, c), f3 = x0 - p.x;
        dpx = max(max(f1, f2), f3) * u_zoom;
    } else if (shape == 5u || shape == 6u) { // MUX (narrow right) / DEMUX (narrow left)
        float inset = min(1.0, 0.3 * h);
        float il = shape == 6u ? inset : 0.0, ir = shape == 5u ? inset : 0.0;
        vec2 tl = vec2(x0, y0 + il), tr = vec2(x1, y0 + ir), bl = vec2(x0, y1 - il), br2 = vec2(x1, y1 - ir);
        float f1 = sd_line_side(p, tl, tr), f2 = sd_line_side(p, br2, bl), f3 = x0 - p.x, f4 = p.x - x1;
        dpx = max(max(f1, f2), max(f3, f4)) * u_zoom;
    } else if (shape == 7u) { // circle
        vec2 c = vec2(0.5 * (x0 + x1), cy);
        dpx = (length(p - c) - min(0.5 * (x1 - x0), h)) * u_zoom;
    } else if (shape == 8u) { // pill (output pin)
        dpx = sd_box(p, vec2(0.5 * (x0 + x1), cy), vec2(0.5 * (x1 - x0), h), 0.6 * min(h, 0.5 * (x1 - x0))) * u_zoom;
    } else { // rounded box
        dpx = sd_box(p, vec2(0.5 * (x0 + x1), cy), vec2(0.5 * (x1 - x0), h), 0.2) * u_zoom;
    }
    if (bubble) dpx = min(dpx, (length(p - vec2(x1 - br, cy)) - br) * u_zoom);

    float fill_a = clamp(0.5 - dpx, 0.0, 1.0);
    float line_a = clamp(0.5 * lwpx + 0.5 - abs(dpx + 0.5 * lwpx), 0.0, 1.0);
    line_a = max(line_a, clamp(0.5 - extra, 0.0, 1.0));
    vec4 fill = v_fill;
    vec3 col = mix(fill.rgb, u_outline.rgb, line_a);
    float a = max(fill_a * fill.a, line_a * u_outline.a);
    if (a <= 0.003) discard;
    o_color = vec4(col, a);
}
)";

constexpr const char* kLineVS = R"(
layout(location = 0) in vec2 a_corner;
layout(location = 1) in vec4 a_seg;
layout(location = 2) in float a_width;
layout(location = 3) in uint a_group;
layout(location = 4) in uint a_kind;
out vec2 v_world;
flat out vec4 v_seg;
flat out float v_hw;
flat out uint v_group;
flat out uint v_kind;
void main() {
    float hw = max(0.5 * a_width, 0.75 / u_zoom);
    float pad = hw + 1.5 / u_zoom;
    vec2 a = a_seg.xy, b = a_seg.zw;
    vec2 lo = min(a, b) - pad, hi = max(a, b) + pad;
    vec2 w = mix(lo, hi, a_corner);
    gl_Position = to_clip(w);
    v_world = w;
    v_seg = a_seg;
    v_hw = hw;
    v_group = a_group;
    v_kind = a_kind;
}
)";

constexpr const char* kLineFS = R"(
in vec2 v_world;
flat in vec4 v_seg;
flat in float v_hw;
flat in uint v_group;
flat in uint v_kind;
uniform float u_zoom;
uniform usamplerBuffer u_states;
uniform vec4 u_wire[8];
uniform vec4 u_outline;
out vec4 o_color;
void main() {
    vec2 a = v_seg.xy, b = v_seg.zw, pa = v_world - a, ba = b - a;
    float t = clamp(dot(pa, ba) / max(dot(ba, ba), 1e-9), 0.0, 1.0);
    float d = (length(pa - ba * t) - v_hw) * u_zoom;
    float alpha = clamp(0.5 - d, 0.0, 1.0);
    if (alpha <= 0.003) discard;
    vec4 c;
    if (v_kind == 0u) {
        uint s = 6u;
        if (int(v_group) < textureSize(u_states)) s = texelFetch(u_states, int(v_group)).r;
        c = u_wire[min(s, 7u)];
    } else if (v_kind == 1u) {
        c = u_outline;
    } else {
        c = vec4(float(v_group >> 24u), float((v_group >> 16u) & 255u), float((v_group >> 8u) & 255u), float(v_group & 255u)) / 255.0;
    }
    o_color = vec4(c.rgb, c.a * alpha);
}
)";

constexpr const char* kGridVS = R"(
const vec2 pts[3] = vec2[3](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));
void main() { gl_Position = vec4(pts[gl_VertexID], 0.0, 1.0); }
)";

constexpr const char* kGridFS = R"(
uniform vec2 u_cam;
uniform float u_zoom;
uniform vec2 u_vp;
uniform vec4 u_grid;
out vec4 o_color;
void main() {
    vec2 px = vec2(gl_FragCoord.x, u_vp.y - gl_FragCoord.y);
    vec2 world = u_cam + px / u_zoom;
    float step = u_zoom >= 7.0 ? 1.0 : (u_zoom >= 1.6 ? 5.0 : 25.0);
    vec2 g = world / step;
    vec2 nearest = floor(g + 0.5);
    float d = length((g - nearest) * step * u_zoom);
    float r = clamp(u_zoom * 0.07, 0.8, 1.6);
    float a = clamp(r + 0.5 - d, 0.0, 1.0);
    // major dots every 5 units are slightly stronger
    bool major = step == 1.0 && mod(nearest.x, 5.0) == 0.0 && mod(nearest.y, 5.0) == 0.0;
    float fade = step == 1.0 ? clamp((u_zoom - 7.0) / 6.0, 0.25, 1.0) : 0.6;
    a *= major ? 1.0 : fade;
    if (a <= 0.003) discard;
    o_color = vec4(u_grid.rgb, u_grid.a * a);
}
)";

} // namespace vs

export namespace vs {

// Shape codes (match the fragment shader)
enum Shape : u8 { SH_BOX = 0, SH_AND = 1, SH_OR = 2, SH_XOR = 3, SH_TRI = 4, SH_MUX = 5, SH_DEMUX = 6, SH_CIRCLE = 7, SH_PILL = 8, SH_NONE = 255 };
constexpr u32 SF_BUBBLE = 1u << 10;

struct ShapeInst {
    float x0, y0, x1, y1; // local bounds (facing east)
    float px, py;         // world anchor
    u32 flags;            // shape | facing << 8 | SF_*
    u32 fill;             // RGBA8 (memory order r,g,b,a)
};

// kind: 0 = wire coloured by group state, 1 = outline colour, 2 = explicit RGBA in `group`
struct LineInst {
    float ax, ay, bx, by;
    float width;
    u32 group;
    u32 kind;
};

struct Camera {
    double x = -20, y = -12; // world coord at viewport top-left
    double zoom = 14;        // pixels per grid unit
};

struct Rgba { float r, g, b, a; };

struct CanvasPalette {
    Rgba bg, grid, outline;
    Rgba wire[8]; // indexed by WireState
};

constexpr u32 pack_rgba(u8 r, u8 g, u8 b, u8 a = 255) { return u32(r) | u32(g) << 8 | u32(b) << 16 | u32(a) << 24; }

class CanvasRenderer {
public:
    bool init(void* (*proc)(const char*)) {
        if (!gl::load(proc)) return false;
        std::string pre = "#version 330 core\n";
        shape_prog_ = gl::program((pre + kCommonVS + kShapeVS).c_str(), (pre + kShapeFS).c_str());
        line_prog_ = gl::program((pre + kCommonVS + kLineVS).c_str(), (pre + kLineFS).c_str());
        grid_prog_ = gl::program((pre + kGridVS).c_str(), (pre + kGridFS).c_str());

        static const float quad[] = {0, 0, 1, 0, 0, 1, 1, 1};
        gl::GenBuffers(1, &quad_vbo_);
        gl::BindBuffer(GL_ARRAY_BUFFER, quad_vbo_);
        gl::BufferData(GL_ARRAY_BUFFER, sizeof quad, quad, GL_STATIC_DRAW);

        // shapes VAO
        gl::GenVertexArrays(1, &shape_vao_);
        gl::BindVertexArray(shape_vao_);
        bind_quad();
        gl::GenBuffers(1, &shape_vbo_);
        gl::BindBuffer(GL_ARRAY_BUFFER, shape_vbo_);
        const GLsizei ss = sizeof(ShapeInst);
        attrib(1, 4, GL_FLOAT, ss, offsetof(ShapeInst, x0));
        attrib(2, 2, GL_FLOAT, ss, offsetof(ShapeInst, px));
        attribi(3, 1, GL_UNSIGNED_INT, ss, offsetof(ShapeInst, flags));
        gl::EnableVertexAttribArray(4);
        gl::VertexAttribPointer(4, 4, GL_UNSIGNED_BYTE, GL_TRUE, ss, reinterpret_cast<void*>(offsetof(ShapeInst, fill)));
        gl::VertexAttribDivisor(4, 1);

        // lines VAO
        gl::GenVertexArrays(1, &line_vao_);
        gl::BindVertexArray(line_vao_);
        bind_quad();
        gl::GenBuffers(1, &line_vbo_);
        bind_line_instances(0);

        gl::GenVertexArrays(1, &grid_vao_);
        gl::BindVertexArray(0);

        // wire state texture buffer
        gl::GenBuffers(1, &state_buf_);
        gl::BindBuffer(GL_TEXTURE_BUFFER, state_buf_);
        gl::BufferData(GL_TEXTURE_BUFFER, 16, nullptr, GL_DYNAMIC_DRAW);
        glGenTextures(1, &state_tex_);
        glBindTexture(GL_TEXTURE_BUFFER, state_tex_);
        gl::TexBuffer(GL_TEXTURE_BUFFER, GL_R8UI, state_buf_);
        gl::BindBuffer(GL_TEXTURE_BUFFER, 0);

        gl::GenFramebuffers(1, &fbo_);
        glGenTextures(1, &color_tex_);
        return true;
    }

    // Upload static geometry (call when the circuit or its compiled view changes).
    // `lines` (wires, junctions) draw under component bodies, `deco` on top of them.
    void set_geometry(std::span<const ShapeInst> shapes, std::span<const LineInst> lines, std::span<const LineInst> deco) {
        upload(shape_vbo_, shapes.data(), shapes.size_bytes(), shape_cap_);
        std::vector<LineInst> all;
        all.reserve(lines.size() + deco.size());
        all.insert(all.end(), lines.begin(), lines.end());
        all.insert(all.end(), deco.begin(), deco.end());
        upload(line_vbo_, all.data(), all.size() * sizeof(LineInst), line_cap_);
        nshapes_ = GLsizei(shapes.size());
        nlines_ = GLsizei(lines.size());
        ndeco_ = GLsizei(deco.size());
    }

    void set_wire_states(std::span<const u8> states) {
        gl::BindBuffer(GL_TEXTURE_BUFFER, state_buf_);
        std::size_t bytes = std::max<std::size_t>(states.size(), 1);
        if (bytes > state_cap_) {
            state_cap_ = std::max(bytes, state_cap_ * 2);
            gl::BufferData(GL_TEXTURE_BUFFER, GLsizeiptr(state_cap_), nullptr, GL_DYNAMIC_DRAW);
        }
        if (!states.empty()) gl::BufferSubData(GL_TEXTURE_BUFFER, 0, GLsizeiptr(states.size()), states.data());
        gl::BindBuffer(GL_TEXTURE_BUFFER, 0);
        nstates_ = states.size();
    }

    // Renders into an offscreen texture of the given pixel size.
    void render(int w, int h, const Camera& cam, const CanvasPalette& pal, bool grid) {
        if (w <= 0 || h <= 0) return;
        ensure_target(w, h);
        GLint prev_fbo = 0;
        glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prev_fbo);
        GLint prev_vp[4];
        glGetIntegerv(GL_VIEWPORT, prev_vp);
        gl::BindFramebuffer(GL_FRAMEBUFFER, fbo_);
        glViewport(0, 0, w, h);
        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glClearColor(pal.bg.r, pal.bg.g, pal.bg.b, 1);
        glClear(GL_COLOR_BUFFER_BIT);
        glEnable(GL_BLEND);
        gl::BlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

        const float cx = float(cam.x), cy = float(cam.y), z = float(cam.zoom);
        auto common = [&](GLuint p) {
            gl::UseProgram(p);
            gl::Uniform2f(gl::GetUniformLocation(p, "u_cam"), cx, cy);
            gl::Uniform1f(gl::GetUniformLocation(p, "u_zoom"), z);
            gl::Uniform2f(gl::GetUniformLocation(p, "u_vp"), float(w), float(h));
        };
        if (grid) {
            common(grid_prog_);
            gl::Uniform4fv(gl::GetUniformLocation(grid_prog_, "u_grid"), 1, &pal.grid.r);
            gl::BindVertexArray(grid_vao_);
            glDrawArrays(GL_TRIANGLES, 0, 3);
        }
        auto draw_lines = [&](GLint first, GLsizei count) {
            if (!count) return;
            common(line_prog_);
            gl::Uniform4fv(gl::GetUniformLocation(line_prog_, "u_wire"), 8, &pal.wire[0].r);
            gl::Uniform4fv(gl::GetUniformLocation(line_prog_, "u_outline"), 1, &pal.outline.r);
            gl::ActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_BUFFER, state_tex_);
            gl::Uniform1i(gl::GetUniformLocation(line_prog_, "u_states"), 0);
            gl::BindVertexArray(line_vao_);
            bind_line_instances(first);
            gl::DrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, count);
        };
        draw_lines(0, nlines_);
        if (nshapes_) {
            common(shape_prog_);
            gl::Uniform4fv(gl::GetUniformLocation(shape_prog_, "u_outline"), 1, &pal.outline.r);
            gl::BindVertexArray(shape_vao_);
            gl::DrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, nshapes_);
        }
        draw_lines(nlines_, ndeco_);
        gl::BindVertexArray(0);
        gl::UseProgram(0);
        gl::BindFramebuffer(GL_FRAMEBUFFER, GLuint(prev_fbo));
        glViewport(prev_vp[0], prev_vp[1], prev_vp[2], prev_vp[3]);
    }

    unsigned texture() const { return color_tex_; }

    // Reads the currently bound framebuffer (top row first) as RGBA8.
    static std::vector<u8> read_pixels(int w, int h) {
        std::vector<u8> px(std::size_t(w) * h * 4), out(px.size());
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
        for (int y = 0; y < h; ++y)
            std::memcpy(out.data() + std::size_t(y) * w * 4, px.data() + std::size_t(h - 1 - y) * w * 4, std::size_t(w) * 4);
        return out;
    }
    static void bind_default_framebuffer() { gl::BindFramebuffer(GL_FRAMEBUFFER, 0); }
    static void clear_screen(float r, float g, float b) { glClearColor(r, g, b, 1); glClear(GL_COLOR_BUFFER_BIT); }
    static void viewport(int w, int h) { glViewport(0, 0, w, h); }

private:
    // (Re)points the line VAO's instance attributes at instance `first` (GL 3.3 has no base-instance draw).
    void bind_line_instances(GLint first) {
        gl::BindBuffer(GL_ARRAY_BUFFER, line_vbo_);
        const GLsizei ls = sizeof(LineInst);
        const std::size_t base = std::size_t(first) * sizeof(LineInst);
        attrib(1, 4, GL_FLOAT, ls, base + offsetof(LineInst, ax));
        attrib(2, 1, GL_FLOAT, ls, base + offsetof(LineInst, width));
        attribi(3, 1, GL_UNSIGNED_INT, ls, base + offsetof(LineInst, group));
        attribi(4, 1, GL_UNSIGNED_INT, ls, base + offsetof(LineInst, kind));
    }
    void bind_quad() {
        gl::BindBuffer(GL_ARRAY_BUFFER, quad_vbo_);
        gl::EnableVertexAttribArray(0);
        gl::VertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 8, nullptr);
    }
    static void attrib(GLuint i, GLint n, GLenum t, GLsizei stride, std::size_t off) {
        gl::EnableVertexAttribArray(i);
        gl::VertexAttribPointer(i, n, t, GL_FALSE, stride, reinterpret_cast<void*>(off));
        gl::VertexAttribDivisor(i, 1);
    }
    static void attribi(GLuint i, GLint n, GLenum t, GLsizei stride, std::size_t off) {
        gl::EnableVertexAttribArray(i);
        gl::VertexAttribIPointer(i, n, t, stride, reinterpret_cast<void*>(off));
        gl::VertexAttribDivisor(i, 1);
    }
    static void upload(GLuint vbo, const void* data, std::size_t bytes, std::size_t& cap) {
        gl::BindBuffer(GL_ARRAY_BUFFER, vbo);
        if (bytes > cap || bytes < cap / 4) {
            cap = std::max<std::size_t>(bytes, 64);
            gl::BufferData(GL_ARRAY_BUFFER, GLsizeiptr(cap), nullptr, GL_DYNAMIC_DRAW);
        }
        if (bytes) gl::BufferSubData(GL_ARRAY_BUFFER, 0, GLsizeiptr(bytes), data);
    }
    void ensure_target(int w, int h) {
        if (w == tw_ && h == th_) return;
        tw_ = w; th_ = h;
        glBindTexture(GL_TEXTURE_2D, color_tex_);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        gl::BindFramebuffer(GL_FRAMEBUFFER, fbo_);
        gl::FramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color_tex_, 0);
        if (gl::CheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) std::println(std::cerr, "canvas FBO incomplete");
        gl::BindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    GLuint shape_prog_ = 0, line_prog_ = 0, grid_prog_ = 0;
    GLuint quad_vbo_ = 0, shape_vao_ = 0, shape_vbo_ = 0, line_vao_ = 0, line_vbo_ = 0, grid_vao_ = 0;
    GLuint state_buf_ = 0, state_tex_ = 0, fbo_ = 0, color_tex_ = 0;
    std::size_t shape_cap_ = 0, line_cap_ = 0, state_cap_ = 16, nstates_ = 0;
    GLsizei nshapes_ = 0, nlines_ = 0, ndeco_ = 0;
    int tw_ = 0, th_ = 0;
};

} // namespace vs
