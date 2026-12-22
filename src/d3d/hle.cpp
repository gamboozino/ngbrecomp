// The title's Direct3D calls as state for the renderer (docs/renderer.md). Ported from
// SCDA-XBERecomp's xdk/d3d8.cpp (see NOTICE) to Ninja Gaiden Black's XDK 5849 D3D8LTCG build:
// its own calling conventions (src/d3d/d3d_funcs.h), vertex programs loaded into the GPU's
// program memory (LoadVertexShader / SelectVertexShader), and pre-recorded index push buffers
// (RunPushBuffer).
//
// NGB_RENDERER=mirror: every call still goes to the recompiled Direct3D (xemu draws and shows the
// game); this keeps a copy of the state and draws it with the renderer as well, for comparing.
#include <chrono>
#include <cmath>
#include <thread>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <mutex>
#include <unordered_map>

#define D3D_FUNCS_TABLE   // (the names and stack sizes: NGB_D3D_TAKE)
#include "gpu/vfr_pace.h"
#include "platform/vcpu.h"
#include "d3d_funcs.h"
#include "gpu/backend.h"
#include "gpu/state.h"
#include "gpu/texture.h"
#include "gpu/vertex.h"
#include "kernel/kernel.h"
#include "ingame_menu.h"

extern "C" uint32_t xbox_HeapAlloc(uint32_t size, uint32_t align);
extern "C" int ngb_render_threaded;  // src/pc_menu.c reads it: the Multithreaded Renderer is drawing
extern "C" { int ngb_render_threaded = 0; }

using kernel::HostPtr;
using kernel::R32;
using kernel::W32;

extern "C" float ngb_native_t_at(const float at[3], float t);   // src/native_fps.c

extern "C" int64_t nv2a_present_now_us(void);   // xboxrecomp present_sdl.c
extern "C" int nv2a_present_refresh_hz(void);
extern "C" int ngb_native_normals(const float* m, float* o);   // src/native_fps.c

namespace {
void InterpFollow();

enum Reg { EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI };

// the call: registers as the hook saw them, stack arguments above the return address
struct Call {
    uint32_t* r;
    uint32_t a(int i) const { return R32(r[ESP] + 4 + 4 * i); }
    float af(int i) const { uint32_t v = a(i); float f; std::memcpy(&f, &v, 4); return f; }
};

// Direct3D's globals in this build (XbSymbolDatabase's names)
constexpr uint32_t kRenderState = 0x3D83D8;      // D3D__RenderState[166]
constexpr uint32_t kTextureState = 0x3D5D10;     // D3D__TextureState[4][32]
constexpr uint32_t kDevicePtr = 0x3D83C8;       // D3D__pDevice
constexpr uint32_t kVsConstants = 0x3D8678;      // the device's copy of c[0..191], hardware order
constexpr uint32_t kSimpleEncode = 0x3E9278;     // D3D__SimpleRenderStateEncode[92]: each simple state's method

gpu::State g_state;
std::recursive_mutex g_lock;
std::unique_ptr<gpu::Backend> g_backend;
uint32_t g_vis_index;   // D3DDevice_EndVisibilityTest's index (in eax), for its report slot after the body ran
bool g_mirror = true;

std::unordered_map<uint32_t, std::shared_ptr<gpu::VertexShader>> g_vs;
std::unordered_map<uint32_t, std::shared_ptr<gpu::PixelShader>> g_ps;

// CreateVertexShader / CreatePixelShader: the arguments, until the recompiled body wrote the handle
uint32_t g_new_decl, g_new_func, g_new_out;

// the GPU's vertex program memory, 136 instructions of 4 dwords, as LoadVertexShader fills it
uint32_t g_program[136][4];
std::shared_ptr<gpu::VertexShader> g_selected;   // SelectVertexShader's program and declaration

bool g_mesh_walk = false;   // a picture's walk is on (NativeVertices), t of the way from the last tick to this one
float g_mesh_t = 1;
uint32_t g_worlds_due = 0;   // worlds whose normals are to be looked at again though the matrix is the same: another picture's

void SetTransform(uint32_t pc, const void* m) {
    auto& to = g_state.transforms[pc];
    const uint32_t k = pc - 256, bit = pc < 256 ? 0 : 1u << k;
    if (!(g_worlds_due & bit) && !std::memcmp(to.data(), m, 64)) return;
    std::memcpy(to.data(), m, 64);
    if (!bit) return;
    // a world, in a picture between the ticks: its normals' own (src/native_fps.c)
    g_worlds_due &= ~bit;
    g_state.normal_worlds &= ~bit;
    if (g_mesh_walk && g_mesh_t != 1 && ngb_native_normals(to.data(), g_state.normal_world[k].data())) g_state.normal_worlds |= bit;
}

void SyncDeferred() {
    // deferred states live in the title's memory, which the inline SetRenderState and
    // SetTextureStageState write; so do the vertex shader constants
    // deferred and complex alike: the XDK keeps every one in D3D__RenderState, and inlined code
    // writes there without any function of ours seeing it
    for (uint32_t i = gpu::kRsDeferredFirst; i < gpu::kRsMax; i++) g_state.rs[i] = R32(kRenderState + i * 4);
    // the simple states too, as SetRenderState keeps them (the device's defaults were set before
    // the hooks saw anything); not the pixel shader's, which SetPixelShader loads from its definition
    for (uint32_t i = 0; i < gpu::kRsDeferredFirst; i++) {
        uint32_t method = R32(kSimpleEncode + i * 4) & 0x1FFC;
        if ((method >= 0x300 && method < 0x400) || method == 0x1D78)
            g_state.simple[method >> 2] = R32(kRenderState + i * 4);
    }
    for (int s = 0; s < 4; s++)
        for (uint32_t i = 0; i < gpu::kTssBumpEnvMat00; i++) g_state.tss[s][i] = R32(kTextureState + (s * 32 + i) * 4);
    std::memcpy(g_state.vsc.data(), HostPtr(kVsConstants), sizeof(g_state.vsc));
    // fixed function: the transforms (view, projection, texture 0-3, world 0-3 at +0xC60) and the
    // material (+0xF00) are written into the device by inlined code
    uint32_t dev = R32(kDevicePtr);
    if (dev) {
        for (uint32_t t = 0; t < 10; t++) {
            uint32_t pc = t < 2 ? t + 2 : t < 6 ? t + 14 : t + 250;
            SetTransform(pc, HostPtr(dev + 0xC60 + t * 64));
        }
        std::memcpy(g_state.material.data(), HostPtr(dev + 0xF00), 17 * 4);
    }
}

void UpdateViewportConstants() {
    auto& v = g_state.viewport;
    float hw = v.w * 0.5f, hh = v.h * 0.5f;
    g_state.vsc[58] = {hw, -hh, (v.max_z - v.min_z) * g_state.zscale, 0};
    g_state.vsc[59] = {v.x + g_state.ss_offset_x + hw, v.y + g_state.ss_offset_y + hh, v.min_z * g_state.zscale, 0};
}

gpu::Surface SurfaceOf(uint32_t header) {
    gpu::Surface s;
    s.header = header;
    if (header) {
        s.data = R32(header + 4);
        s.format = R32(header + 12);
        s.size = R32(header + 16);
    }
    return s;
}

std::shared_ptr<gpu::VertexShader> ReadVertexShader(uint32_t decl, uint32_t func) {
    auto vs = std::make_shared<gpu::VertexShader>();
    if (decl)
        for (uint32_t i = 0; i < 1024; i++) {
            uint32_t t = R32(decl + i * 4);
            vs->decl.push_back(t);
            if (t == 0xFFFFFFFF) break;
        }
    if (func) {
        uint32_t hdr = R32(func);
        vs->program_type = hdr & 0xFFFF;
        uint32_t n = hdr >> 16;
        for (uint32_t i = 0; i < n * 4; i++) vs->program.push_back(R32(func + 4 + i * 4));
        static const bool vplog = std::getenv("NGB_D3D_VPLOG") != nullptr;   // debugging: where the vertex programs come from
        if (vplog)
            std::fprintf(stderr, "[VP] func %08X n %u first %08X %08X %08X %08X\n", func, n, n ? vs->program[0] : 0,
                         n ? vs->program[1] : 0, n ? vs->program[2] : 0, n ? vs->program[3] : 0);
    }
    gpu::ParseDeclaration(*vs);
    return vs;
}

// A mesh the title moves on the CPU (Ryu's cloth, his torso among it), in a picture between the ticks (src/native_fps.c):
// it writes the vertices each tick, into two buffers in turn, and no matrix has their shape (the replay's KeepVertices,
// src/d3d/gpu/threaded.cpp, has more on them). Each tick's are kept by the draw that uses them; drawn from part of the
// way on from the last tick's, as the things' matrices are.
struct NativeMesh {
    uint32_t vb = 0, lo = 0, hi = 0, stride = 0;
    std::vector<uint8_t> bytes;   // vertices [lo, hi); none of a buffer that stays the same one
};
std::unordered_map<uint64_t, NativeMesh> g_mesh_now, g_mesh_was;
std::unordered_map<uint64_t, uint32_t> g_mesh_nth;   // this walk's draws alike, counted
uint32_t g_mesh_moved = 0;

// a vertex buffer header of ours with such a draw's vertices; 0 the title's own are right
uint32_t NativeVertices(uint32_t prim, uint32_t start, uint32_t count, const uint8_t* idx) {
    const auto& st = g_state.streams[0];
    const uint32_t fvf = g_state.vs_handle;
    if ((fvf & 1) || !st.vb || (st.vb & 0x80000000u) || st.stride < 12 || st.stride > 96 || !count) return 0;
    if ((fvf & 0x00E) != 0x002 || (R32(st.vb) & 0x80000000u)) return 0;   // (a plain place; not a DrawVerticesUP's)
    uint64_t key = 1469598103934665603ull;
    auto mix = [&](uint64_t v) { key = (key ^ v) * 1099511628211ull; key ^= key >> 29; };
    mix(prim); mix(start); mix(count); mix(st.stride); mix(fvf); mix(g_state.textures[0]);
    if (idx) for (uint32_t i = 0; i < count; i += 1 + count / 16) mix(idx[i * 2] | idx[i * 2 + 1] << 8);
    mix(g_mesh_nth[key]++);
    auto was = g_mesh_was.find(key);
    NativeMesh& now = g_mesh_now[key];
    if (was == g_mesh_was.end() || was->second.vb == st.vb) {
        // (the first time seen, kept in case; the same buffer again, one that does not change)
        if (was != g_mesh_was.end()) { now.vb = st.vb; return 0; }
    }
    if (now.bytes.empty()) {
        uint32_t lo = start, hi = start + count;
        if (idx) {
            lo = 0xFFFFFFFFu, hi = 0;
            for (uint32_t i = 0; i < count; i++) {
                uint32_t v = idx[i * 2] | uint32_t(idx[i * 2 + 1]) << 8;
                lo = std::min(lo, v), hi = std::max(hi, v + 1);
            }
            lo += g_state.base_vertex, hi += g_state.base_vertex;
        }
        now.vb = st.vb;
        if (hi <= lo || hi - lo > 16384) return 0;
        const uint8_t* p = static_cast<const uint8_t*>(HostPtr(R32(st.vb + 4) | 0x80000000u));
        now.lo = lo, now.hi = hi, now.stride = st.stride;
        now.bytes.assign(p + size_t(lo) * st.stride, p + size_t(hi) * st.stride);
    }
    if (g_mesh_t == 1 || was == g_mesh_was.end()) return 0;
    const NativeMesh& a = was->second;
    if (a.bytes.size() != now.bytes.size() || a.stride != now.stride || a.hi - a.lo != now.hi - now.lo) return 0;
    const uint32_t n = now.hi - now.lo, s = now.stride;
    float mid[3] = {}, d[3] = {};
    for (uint32_t v = 0; v < n; v++) {
        float x[3], y[3];
        std::memcpy(x, a.bytes.data() + v * s, 12), std::memcpy(y, now.bytes.data() + v * s, 12);
        for (int i = 0; i < 3; i++) mid[i] += y[i] / n, d[i] += (y[i] - x[i]) / n;
    }
    if (!(d[0] * d[0] + d[1] * d[1] + d[2] * d[2] < 9)) return 0;
    const auto& w = g_state.transforms[256];   // (the world's)
    float at[3];
    for (int i = 0; i < 3; i++) at[i] = mid[0] * w[size_t(i)] + mid[1] * w[size_t(4 + i)] + mid[2] * w[size_t(8 + i)] + w[size_t(12 + i)];
    const float t = ngb_native_t_at(at, g_mesh_t);
    if (t == 1) return 0;   // (as the tick has it)
    static uint32_t head, ring, used;
    constexpr uint32_t kRing = 0x80000;
    if (!ring) ring = xbox_HeapAlloc(kRing, 16), head = xbox_HeapAlloc(20, 16);
    const uint32_t size = now.hi * s;   // (as if it began at its vertex 0)
    if (!ring || !head || size > kRing) return 0;
    if (used + size > kRing) used = 0;
    const uint32_t to = ring + used;
    used += (size + 15) & ~15u;
    uint8_t* out = static_cast<uint8_t*>(HostPtr(to)) + size_t(now.lo) * s;
    std::memcpy(out, now.bytes.data(), now.bytes.size());
    const uint32_t floats = (fvf & 0x010) && s >= 24 ? 6 : 3;
    for (uint32_t v = 0; v < n; v++) {
        float x[6], y[6];
        std::memcpy(x, a.bytes.data() + v * s, floats * 4), std::memcpy(y, now.bytes.data() + v * s, floats * 4);
        const float len = floats == 6 ? std::sqrt(y[3] * y[3] + y[4] * y[4] + y[5] * y[5]) : 0;
        for (uint32_t i = 0; i < floats; i++) y[i] = x[i] + (y[i] - x[i]) * t;
        if (floats == 6) {   // (the normal as long as it was: the highlights are a high power of it)
            const float now_len = std::sqrt(y[3] * y[3] + y[4] * y[4] + y[5] * y[5]);
            if (now_len > 1e-6f) for (int i = 3; i < 6; i++) y[i] *= len / now_len;
        }
        std::memcpy(out + v * s, y, floats * 4);
    }
    W32(head, 0x80000001u);
    W32(head + 4, to);
    gpu::g_up_vertices = now.hi;
    g_mesh_moved++;
    return head;
}

void Draw(uint32_t prim, uint32_t start, uint32_t count, const uint8_t* indices) {
    SyncDeferred();
    static bool nolight = std::getenv("NGB_D3D_NOLIGHT") != nullptr;   // debugging
    if (nolight) g_state.rs[gpu::kRsLighting] = 0;
    static bool nofog = std::getenv("NGB_D3D_NOFOG") != nullptr;       // debugging
    if (nofog) g_state.rs[gpu::kRsFogEnable] = 0;
    static int fogn = std::getenv("NGB_D3D_FOGLOG") ? 1 : 0;
    static uint32_t fog_last[5];
    uint32_t fog_now[5] = { g_state.rs[gpu::kRsFogEnable], g_state.rs[gpu::kRsFogStart], g_state.rs[gpu::kRsFogEnd],
                            g_state.rs[gpu::kRsFogColor], g_state.rs[gpu::kRsFogTableMode] };
    if (fogn > 0 && std::memcmp(fog_now, fog_last, sizeof fog_now)) {
        std::memcpy(fog_last, fog_now, sizeof fog_now);
        float st, en, de;
        std::memcpy(&st, &g_state.rs[gpu::kRsFogStart], 4);
        std::memcpy(&en, &g_state.rs[gpu::kRsFogEnd], 4);
        std::memcpy(&de, &g_state.rs[gpu::kRsFogDensity], 4);
        std::fprintf(stderr, "[D3D] fog table %u start %g end %g density %g color %08X range %u\n",
                     g_state.rs[gpu::kRsFogTableMode], st, en, de, g_state.rs[gpu::kRsFogColor],
                     g_state.rs[gpu::kRsRangeFogEnable]);
    }
    UpdateViewportConstants();
    if (!g_backend) return;
    const uint32_t vb = g_mesh_walk ? NativeVertices(prim, start, count, indices) : 0;
    const uint32_t own = g_state.streams[0].vb;
    if (vb) g_state.streams[0].vb = vb;
    g_backend->Draw(g_state, prim, start, count, indices);
    if (vb) g_state.streams[0].vb = own, gpu::g_up_vertices = 0;
}

// A pushed index list (RunPushBuffer): BEGIN (0x17FC) with the primitive, then 16-bit index
// pairs (0x1800) or 32-bit indices (0x1808), END (BEGIN 0). Anything else is reported once.
void RunPushBuffer(uint32_t pb) {
    uint32_t data = R32(pb + 4) | 0x80000000u, size = R32(pb + 0xC);
    // (kept from call to call: grown afresh each time, its allocations were a tenth of the title thread's time
    // on a phone; Draw copies the indices before it returns)
    static thread_local std::vector<uint16_t> idx;
    idx.clear();
    uint32_t prim = 0;
    for (uint32_t o = 0; o + 4 <= size;) {
        uint32_t h = R32(data + o), count = (h >> 18) & 0x7FF, method = h & 0x1FFC;
        if ((h & 0xE0000003) == 0x20000000 || (h & 3) == 1) break;   // jump or call: not expected
        const uint32_t* v = static_cast<const uint32_t*>(HostPtr(data + o + 4));
        if (method == 0x17FC) {
            if (v[0]) {
                prim = v[0];
                idx.clear();
            } else if (prim) {
                Draw(prim, 0, uint32_t(idx.size()), reinterpret_cast<const uint8_t*>(idx.data()));
                prim = 0;
            }
        } else if (method == 0x1800) {
            for (uint32_t i = 0; i < count; i++) {
                idx.push_back(uint16_t(v[i]));
                idx.push_back(uint16_t(v[i] >> 16));
            }
        } else if (method == 0x1808) {
            for (uint32_t i = 0; i < count; i++) idx.push_back(uint16_t(v[i]));
        } else {
            static uint32_t seen[64];
            static int n;
            bool known = false;
            for (int i = 0; i < n; i++) known |= seen[i] == method;
            if (!known && n < 64) {
                seen[n++] = method;
                std::fprintf(stderr, "[D3D] push buffer method %04X x%u not drawn\n", method, count);
            }
        }
        o += 4 + 4 * count;
    }
    // a buffer that ends without END still draws what it began
    if (prim && !idx.empty()) Draw(prim, 0, uint32_t(idx.size()), reinterpret_cast<const uint8_t*>(idx.data()));
}

// The hooked functions Before does nothing for, found at their first call: those skip g_lock. Taken and
// dropped some 400,000 times a second, it was a tenth of the game thread's time (#69).
std::atomic<bool> g_before_idle[D3DF_COUNT];

// Pictures between the game's ticks, by its own renderer (src/native_fps.c): the tick's render lists walked once for each.
// Here when each is shown and how far along it is (vfr_pace.h, the display's slots), and the renderer's side of them.
bool g_native = false;
gpu::VfrPace g_native_pace;
int g_native_mode = 0;              // 1 two a tick (120 FPS), 2 one for each refresh (Variable)
int64_t g_native_at[gpu::VfrPace::kMost];
int g_native_n = -1, g_native_made = 0;   // the tick's pictures (-1 none planned yet), the extra ones among them begun
bool g_native_paired = false;

int NativePlan(int64_t now, bool paired, int64_t* at, float* t) {
    gpu::VfrPace& pace = g_native_pace;
    const int hz = nv2a_present_refresh_hz();
    static const int env = [] { const char* e = std::getenv("NGB_VFR_CAP"); return e ? std::atoi(e) : 0; }();
    const int limit = env > 0 ? env : ngb_pc_setting(66) == 1 ? 120 : 0;
    const bool fixed = g_native_mode == 1;
    const double rate = fixed ? 120 : std::min(limit > 0 ? std::min(limit, hz) : hz, 60 * gpu::VfrPace::kMost);
    static const double ahead = [] { const char* e = std::getenv("NGB_VFR_AHEAD"); return e ? std::atof(e) : 0.7; }();
    pace.Ahead(ahead);
    pace.Own(true);
    gpu::VfrPace::Shot shots[gpu::VfrPace::kMost];
    int n = pace.Frame(now, rate, shots);
    if (fixed && pace.divide() == 1) {   // the tick's own as soon as it can be, the other half a tick after it and on
        n = 2;
        shots[0] = {int64_t(pace.open()), 1};
        shots[1] = {int64_t(pace.open() + pace.period() / 2), 1.5f};
    }
    for (int i = 0; i < n; i++) at[i] = shots[i].at, t[i] = paired ? shots[i].t : 1;
    return n;
}

// the title's Swap, its picture drawn: shown when it is due
void NativeSwapped() {
    if (g_native_n < 0) {     // no walk in this frame (a movie, loading): shown as often as the display does
        float t[gpu::VfrPace::kMost];
        g_native_n = NativePlan(nv2a_present_now_us(), false, g_native_at, t);
        g_native_paired = false;
        g_native_made = 0;
    }
    const int64_t end[2] = {g_native_made, g_native_paired ? std::max(g_native_pace.most() - 1, g_native_made) : -1};
    if (!g_native_made) g_backend->Native(gpu::Backend::kNativeShow, g_native_at, g_native_n);
    g_backend->Native(gpu::Backend::kNativeEnd, end, 2);
    g_native_n = -1;
    g_native_made = 0;
}

// Display > Frame Rate (setting 65), or NGB_NATIVE=1 (120 FPS) and 2 (Variable), followed at each Swap
void NativeFollow() {
    static const int env = [] { const char* e = std::getenv("NGB_NATIVE"); return e ? std::atoi(e) : -1; }();
    static const bool replay = std::getenv("NGB_FRAME_RATE_REPLAY") != nullptr;   // TEST: 1.2.0's, by drawing the frame again
    int want = env >= 0 ? env : replay ? 0 : ngb_pc_setting(65);
    if (!g_backend || g_mirror || nv2a_present_refresh_hz() < 70) want = 0;
    if (want == g_native_mode) return;
    g_native_mode = want;
    g_native = want != 0;
    g_native_pace.Reset();
    g_native_n = -1;
    const int64_t on = g_native;
    g_backend->Native(gpu::Backend::kNativeHold, &on, 1);
    std::fprintf(stderr, "[NATIVE] %s\n", want == 2 ? "Variable" : want ? "120 FPS" : "off");
}

// before the call: false to let the recompiled body run (always, mirroring)
bool Before(int fn, Call c) {
    if (unsigned(fn) < D3DF_COUNT && g_before_idle[fn].load(std::memory_order_relaxed)) return false;
    std::lock_guard<std::recursive_mutex> lock(g_lock);
    // a draw's guest stack: the code addresses on it, innermost first, and the map piece object being drawn when
    // the render list walk (sub_00308D50, returning to 0x308D6F) called it (the vertex dump, the section pull)
    if (fn == D3DF_D3DDevice_DrawIndexedVertices || fn == D3DF_D3DDevice_DrawVertices ||
        fn == D3DF_D3DDevice_DrawVerticesUP) {
        int n = 0;
        gpu::g_draw_node = 0;
        for (uint32_t o = 0; o < 0x400; o += 4) {
            uint32_t v = R32(c.r[ESP] + o);
            if (v == 0x00308D6Fu && !gpu::g_draw_node) gpu::g_draw_node = R32(c.r[ESP] + o + 4);
            if (v >= 0x11000 && v < 0x37A480 && n < 8) gpu::g_draw_stack[n++] = v;
            if (gpu::g_draw_node && n >= 8) break;
        }
        gpu::g_draw_stack_n = n;
    }
    switch (fn) {
    // render states
    case D3DF_D3DDevice_SetRenderState_Simple:
        g_state.simple[(c.r[ECX] & 0x1FFC) >> 2] = c.r[EDX];
        break;
#define COMPLEX(name, index) case D3DF_D3DDevice_SetRenderState_##name: g_state.rs[index] = c.a(0); break;
    COMPLEX(PSTextureModes, gpu::kRsPsTextureModes)
    COMPLEX(VertexBlend, gpu::kRsVertexBlend)
    COMPLEX(FogColor, gpu::kRsFogColor)
    COMPLEX(FillMode, gpu::kRsFillMode)
    COMPLEX(BackFillMode, gpu::kRsBackFillMode)
    COMPLEX(TwoSidedLighting, gpu::kRsTwoSidedLighting)
    COMPLEX(NormalizeNormals, gpu::kRsNormalizeNormals)
    COMPLEX(ZEnable, gpu::kRsZEnable)
    COMPLEX(StencilEnable, gpu::kRsStencilEnable)
    COMPLEX(StencilFail, gpu::kRsStencilFail)
    COMPLEX(FrontFace, gpu::kRsFrontFace)
    COMPLEX(CullMode, gpu::kRsCullMode)
    COMPLEX(TextureFactor, gpu::kRsTextureFactor)
    COMPLEX(LogicOp, gpu::kRsLogicOp)
    COMPLEX(EdgeAntiAlias, gpu::kRsEdgeAntiAlias)
    COMPLEX(MultiSampleAntiAlias, gpu::kRsMultiSampleAntiAlias)
    COMPLEX(MultiSampleMask, gpu::kRsMultiSampleMask)
    COMPLEX(MultiSampleMode, gpu::kRsMultiSampleMode)
    COMPLEX(MultiSampleRenderTargetMode, gpu::kRsMultiSampleRenderTargetMode)
    COMPLEX(ShadowFunc, gpu::kRsShadowFunc)
    COMPLEX(LineWidth, gpu::kRsLineWidth)
    COMPLEX(SampleAlpha, gpu::kRsSampleAlpha)
    COMPLEX(Dxt1NoiseEnable, gpu::kRsDxt1NoiseEnable)
    COMPLEX(YuvEnable, gpu::kRsYuvEnable)
    COMPLEX(OcclusionCullEnable, gpu::kRsOcclusionCullEnable)
    COMPLEX(StencilCullEnable, gpu::kRsStencilCullEnable)
    COMPLEX(RopZCmpAlwaysRead, gpu::kRsRopZCmpAlwaysRead)
    COMPLEX(RopZRead, gpu::kRsRopZRead)
    COMPLEX(DoNotCullUncompressed, gpu::kRsDoNotCullUncompressed)
#undef COMPLEX

    // texture stage states: (stage eax, type edx, value ecx), BumpEnv (stage eax; type, value),
    // TexCoordIndex (stage esi; value), BorderColor and ColorKeyColor (stage eax, value ebx)
    case D3DF_D3DDevice_SetTextureStageStateNotInline:
        if (c.r[EDX] < gpu::kTssCount) g_state.tss[c.r[EAX] & 3][c.r[EDX]] = c.r[ECX];
        break;
    case D3DF_D3DDevice_SetTextureState_BumpEnv:
        if (c.a(0) >= gpu::kTssBumpEnvMat00 && c.a(0) <= gpu::kTssBumpEnvLOffset)
            g_state.tss[c.r[EAX] & 3][c.a(0)] = c.a(1);
        break;
    case D3DF_D3DDevice_SetTextureState_TexCoordIndex:
        g_state.tss[c.r[ESI] & 3][gpu::kTssTexCoordIndex] = c.a(0);
        break;
    case D3DF_D3DDevice_SetTextureState_BorderColor:
        g_state.tss[c.r[EAX] & 3][gpu::kTssBorderColor] = c.r[EBX];
        break;
    case D3DF_D3DDevice_SetTextureState_ColorKeyColor:
        g_state.tss[c.r[EAX] & 3][gpu::kTssColorKeyColor] = c.r[EBX];
        break;

    // fixed function: SetTransform (type eax, matrix edx), SetLight (index, light), LightEnable
    // (index eax; on)
    case D3DF_D3DDevice_SetTransform: {
        uint32_t t = c.r[EAX];
        if (t < 10) {
            uint32_t pc = t < 2 ? t + 2 : t < 6 ? t + 14 : t + 250;
            SetTransform(pc, HostPtr(c.r[EDX]));
        }
        break;
    }
    case D3DF_D3DDevice_SetLight:
        if (c.a(0) < 8 && c.a(1)) std::memcpy(g_state.lights[c.a(0)].data(), HostPtr(c.a(1)), 26 * 4);
        break;
    case D3DF_D3DDevice_LightEnable:
        if (c.r[EAX] < 8)
            g_state.light_enable = c.a(0) ? g_state.light_enable | 1u << c.r[EAX] : g_state.light_enable & ~(1u << c.r[EAX]);
        break;

    // resources: SetTexture (stage eax; texture), SetPalette (stage eax; palette), SetStreamSource
    // (stream eax, buffer ebx; stride)
    case D3DF_D3DDevice_SetTexture:
        g_state.textures[c.r[EAX] & 3] = c.a(0);
        break;
    case D3DF_D3DDevice_SetPalette:
        g_state.palettes[c.r[EAX] & 3] = c.a(0);
        break;
    case D3DF_D3DDevice_SetStreamSource:
        g_state.streams[c.r[EAX] & 15] = {c.r[EBX], c.a(0)};
        break;

    // shaders
    case D3DF_D3DDevice_CreateVertexShader:
        g_new_decl = c.a(0);
        g_new_func = c.a(1);
        g_new_out = c.a(2);
        break;
    case D3DF_D3DDevice_CreatePixelShader:
        g_new_decl = c.a(0);
        g_new_out = c.a(1);
        break;
    case D3DF_D3DDevice_SetVertexShader: {
        uint32_t h = c.a(0);
        g_state.vs_handle = h;
        g_state.vs = nullptr;
        if (h & 1) {
            auto it = g_vs.find(h);
            if (it != g_vs.end()) g_state.vs = it->second;
        }
        break;
    }
    case D3DF_D3DDevice_LoadVertexShader: {          // (handle eax; address): its program into memory
        auto it = g_vs.find(c.r[EAX]);
        uint32_t at = c.a(0);
        if (it != g_vs.end())
            for (size_t i = 0; i < it->second->program.size() / 4 && at + i < 136; i++)
                std::memcpy(g_program[at + i], &it->second->program[i * 4], 16);
        break;
    }
    case D3DF_D3DDevice_SelectVertexShader: {        // (handle eax, address ebx): run from there
        uint32_t h = c.r[EAX], at = c.r[EBX];
        auto vs = std::make_shared<gpu::VertexShader>();
        auto it = g_vs.find(h);
        if (it != g_vs.end()) {
            vs->decl = it->second->decl;
            vs->inputs = it->second->inputs;
            vs->stream_stride = it->second->stream_stride;
        }
        vs->program_type = 0x2078;
        for (uint32_t i = at; i < 136; i++) {
            vs->program.insert(vs->program.end(), g_program[i], g_program[i] + 4);
            if (g_program[i][3] & 1) break;          // the final instruction
        }
        vs->handle = h;
        g_selected = vs;
        g_state.vs_handle = h | 1;
        g_state.vs = vs;
        break;
    }
    case D3DF_D3DDevice_SetPixelShader: {
        // the handle is the PixelShader object: 12 bytes of header, then its copy of the
        // definition (CreatePixelShader allocates 0xFC and copies 0x3C dwords to +0xC); the
        // game made most of its shaders before the hooks recorded any, so read it from there
        g_state.ps = nullptr;
        uint32_t h = c.r[EAX];
        if (!h) break;
        const uint32_t* def = static_cast<const uint32_t*>(HostPtr(h + 0xC));
        auto& ps = g_ps[h];
        if (!ps || std::memcmp(ps->def, def, sizeof(ps->def)) != 0) {
            ps = std::make_shared<gpu::PixelShader>();
            std::memcpy(ps->def, def, sizeof(ps->def));
            ps->handle = h;
        }
        g_state.ps = ps;
        const uint32_t* d = ps->def;
        auto put = [&](uint32_t method, uint32_t v) { g_state.simple[method >> 2] = v; };
        for (int i = 0; i < 8; i++) {
            put(gpu::kMPsAlphaInputs + i * 4, d[0 + i]);
            put(gpu::kMPsConstant0 + i * 4, d[10 + i]);
            put(gpu::kMPsConstant1 + i * 4, d[18 + i]);
            put(gpu::kMPsAlphaOutputs + i * 4, d[26 + i]);
            put(gpu::kMPsRgbInputs + i * 4, d[34 + i]);
            put(gpu::kMPsRgbOutputs + i * 4, d[45 + i]);
        }
        put(gpu::kMPsFinalAbcd, d[8]);
        put(gpu::kMPsFinalEfgh, d[9]);
        put(gpu::kMPsCompareMode, d[42]);
        put(gpu::kMPsFinalConstant0, d[43]);
        put(gpu::kMPsFinalConstant1, d[44]);
        put(gpu::kMPsCombinerCount, d[53]);
        put(gpu::kMPsDotMapping, d[55]);
        put(gpu::kMPsInputTexture, d[56]);
        g_state.rs[gpu::kRsPsTextureModes] = d[54];
        break;
    }
    case D3DF_D3DDevice_SetPixelShaderConstant: {    // (register ecx; source; count eax)
        uint32_t reg = c.r[ECX], src = c.a(0), n = c.r[EAX];
        for (uint32_t i = 0; i < n && reg + i < 16; i++) std::memcpy(g_state.psc[reg + i].data(), HostPtr(src + i * 16), 16);
        gpu::ApplyPixelConstants(g_state, reg, n);
        break;
    }

    // targets and the viewport
    case D3DF_D3DDevice_SetRenderTarget: {
        if (c.a(0)) g_state.rt = SurfaceOf(c.a(0));
        g_state.zs = SurfaceOf(c.a(1));
        uint32_t w, h;
        gpu::SurfaceSize(g_state.rt, w, h);
        static int rtlog = std::getenv("NGB_D3D_RTLOG") ? 400 : 0;   // debugging: the targets as they are set
        if (rtlog > 0) {
            uint32_t zw = 0, zh = 0;
            gpu::SurfaceSize(g_state.zs, zw, zh);
            if (!c.a(0) || zw != w || zh != h) {
                rtlog--;
                std::fprintf(stderr, "[RT] SetRenderTarget rt %08X (data %08X fmt %08X %ux%u) zs %08X (data %08X fmt %08X %ux%u)\n",
                             c.a(0), g_state.rt.data, g_state.rt.format, w, h, c.a(1), g_state.zs.data, g_state.zs.format, zw, zh);
            }
        }
        g_state.viewport = {0, 0, w, h, 0.0f, 1.0f};
        uint32_t f = g_state.zs.header ? (g_state.zs.format >> 8) & 0xFF : 0x2E;
        g_state.zscale = f == 0x2C || f == 0x30 ? 65535.0f : 16777215.0f;
        break;
    }
    case D3DF_D3DDevice_SetViewport: {
        uint32_t v = c.a(0);
        float mn, mx;
        std::memcpy(&mn, HostPtr(v + 16), 4);
        std::memcpy(&mx, HostPtr(v + 20), 4);
        g_state.viewport = {R32(v), R32(v + 4), R32(v + 8), R32(v + 12), mn, mx};
        static int vplog = std::getenv("NGB_D3D_RTLOG") ? 400 : 0;
        if (vplog > 0 && (g_state.viewport.w <= 256 || !g_state.rt.data)) {
            vplog--;
            std::fprintf(stderr, "[RT] SetViewport %u %u %u %u z %g..%g (rt data %08X)\n", g_state.viewport.x, g_state.viewport.y,
                         g_state.viewport.w, g_state.viewport.h, mn, mx, g_state.rt.data);
        }
        // clamped to the target, as the XDK does: SetRenderTarget sets a 0x7FFFFFFF square
        uint32_t w, h;
        gpu::SurfaceSize(g_state.rt, w, h);
        if (w && h) {
            g_state.viewport.x = std::min(g_state.viewport.x, w);
            g_state.viewport.y = std::min(g_state.viewport.y, h);
            g_state.viewport.w = std::min(g_state.viewport.w, w - g_state.viewport.x);
            g_state.viewport.h = std::min(g_state.viewport.h, h - g_state.viewport.y);
        }
        g_state.scissor_count = 0;
        break;
    }
    case D3DF_D3DDevice_SetScissors:
        g_state.scissor_count = std::min<uint32_t>(c.a(0), 8);
        for (uint32_t i = 0; i < g_state.scissor_count * 4; i++) g_state.scissors[i] = R32(c.a(2) + i * 4);
        break;
    case D3DF_D3DDevice_SetScreenSpaceOffset:
        g_state.ss_offset_x = c.af(0);
        g_state.ss_offset_y = c.af(1);
        static const bool sslog = std::getenv("NGB_D3D_SSLOG") != nullptr;
        if (sslog) {
            static float lx = -1e9f, ly = -1e9f;
            if (g_state.ss_offset_x != lx || g_state.ss_offset_y != ly)
                std::fprintf(stderr, "[D3D] screen space offset %g %g\n", g_state.ss_offset_x, g_state.ss_offset_y);
            lx = g_state.ss_offset_x;
            ly = g_state.ss_offset_y;
        }
        break;

    // drawing: DrawVerticesUP (prim, count, data, stride), DrawIndexedVertices (prim, count,
    // indices), DrawVertices (prim; start ecx, count eax), RunPushBuffer (buffer, fixups)
    case D3DF_D3DDevice_DrawVerticesUP: {
        uint32_t prim = c.a(0), count = c.a(1), data = c.a(2), stride = c.a(3);
        if (!count || !stride || !g_backend) break;
        // stream 0 points at the vertices through a vertex buffer header of ours, its data
        // address a virtual one (Common bit 31, mem::ResourceData)
        auto saved = g_state.streams[0];
        static uint32_t guest_header;
        if (!guest_header) guest_header = xbox_HeapAlloc(20, 16);
        W32(guest_header, 0x80000001u);
        W32(guest_header + 4, data);
        g_state.streams[0] = {guest_header, stride};
        Draw(prim, 0, count, nullptr);
        g_state.streams[0] = saved;
        break;
    }
    case D3DF_D3DDevice_DrawIndexedVertices:
        if (c.a(2)) Draw(c.a(0), 0, c.a(1), static_cast<const uint8_t*>(HostPtr(c.a(2))));
        break;
    case D3DF_D3DDevice_DrawVertices:
        Draw(c.a(0), c.r[ECX], c.r[EAX], nullptr);
        break;
    case D3DF_D3DDevice_RunPushBuffer:
        RunPushBuffer(c.a(0));
        break;

    case D3DF_D3DDevice_Clear: {                     // (count, rects, flags, color, z, stencil)
        if (!g_backend) break;
        const uint8_t* rects = c.a(0) && c.a(1) ? static_cast<const uint8_t*>(HostPtr(c.a(1))) : nullptr;
        g_backend->Clear(g_state, c.a(0), rects, c.a(2), c.a(3), c.af(4), c.a(5));
        break;
    }
    case D3DF_D3DDevice_CopyRects:                   // (source, rects, count, destination, points)
        if (g_backend)
            g_backend->Copy(SurfaceOf(c.a(0)), SurfaceOf(c.a(3)), c.a(2),
                            c.a(1) ? static_cast<const uint8_t*>(HostPtr(c.a(1))) : nullptr,
                            c.a(4) ? static_cast<const uint8_t*>(HostPtr(c.a(4))) : nullptr);
        break;
    case D3DF_D3DDevice_Swap:
        static const bool aspectlog = std::getenv("NGB_ASPECT_LOG") != nullptr;
        if (aspectlog) {   // debugging: the projection's aspect (m22 / m11)
            static unsigned n;
            const auto& m = g_state.transforms[3];
            float m11, m22;
            std::memcpy(&m11, &m[0], 4);
            std::memcpy(&m22, &m[5], 4);
            if (n++ % 120 == 0) std::fprintf(stderr, "[ASPECT] projection m11 %.4f m22 %.4f aspect %.4f\n", m11, m22, m22 / m11);
        }
        if (g_backend) g_backend->Present(g_state.rt);
        if (g_backend && g_native) NativeSwapped();
        NativeFollow();
        InterpFollow();
        break;
    case D3DF_D3DDevice_SetGammaRamp:
        if (g_backend) g_backend->SetGamma(static_cast<const uint8_t*>(HostPtr(c.a(1))));
        break;
    case D3DF_D3DDevice_EndVisibilityTest:
        g_vis_index = c.r[EAX];
        break;
    default:
        if (unsigned(fn) < D3DF_COUNT) g_before_idle[fn].store(true, std::memory_order_relaxed);
        break;
    }
    return false;
}

// after the recompiled body: what it made
bool g_interp_env = false;   // NGB_INTERP given: over the setting, for the whole run

// The pictures made between the game's frames (gpu::g_interp): Display > Frame Rate's (setting 65: 1 120 FPS (Fixed), one
// between frames; 2 Variable, up to its VFR FPS Limit, setting 66), else Frame Interpolation's (45). The menus let only
// one of the two be on.
int WantedInterp() {
    gpu::g_vfr_cap.store(ngb_pc_setting(66) == 1 ? 120 : 0, std::memory_order_relaxed);
    const int rate = ngb_pc_setting(65);
    static const bool replay = std::getenv("NGB_FRAME_RATE_REPLAY") != nullptr;   // (else Frame Rate is NativeFollow's)
    if (!replay) return rate ? 0 : ngb_pc_setting(45);
    return rate == 2 ? 4 : rate == 1 ? 3 : ngb_pc_setting(45);
}

// Graphics > Frame Interpolation, followed at each Swap (no restart): the recording (threaded.cpp) switches it at
// its frame's end. Without the Multithreaded Renderer there is no recording to replay: one is made here, at the
// frame's end, and kept for the run (turned off, the pictures between frames stop at once).
void InterpFollow() {
    if (g_interp_env) return;
    static const char* flip = std::getenv("NGB_DEBUG_INTERP_FLIP");   // test: the setting flipped when <file> appears
    if (flip && std::remove(flip) == 0) {
        static int at;   // (Off, Full Rate, Half Rate, 2x, then Frame Rate's 120 FPS and Variable, in turn)
        at = (at + 1) % 6;
        ngb_pc_set_setting(65, at > 3 ? at - 3 : 0);
        ngb_pc_set_setting(45, at > 3 ? 0 : at);
    }
    int want = WantedInterp();
    if (want == gpu::g_interp.load(std::memory_order_relaxed)) return;
    if (want != 0 && g_backend && !__atomic_load_n(&ngb_render_threaded, __ATOMIC_RELAXED)) {
        const char* thread = std::getenv("NGB_D3D_THREAD");
        if (thread && !std::strcmp(thread, "0")) return;   // (no recording asked for)
        g_backend = gpu::CreateThreadedBackend(std::move(g_backend));
        __atomic_store_n(&ngb_render_threaded, 1, __ATOMIC_RELAXED);
        std::fprintf(stderr, "[D3D] drawing from a recording of the calls (for Frame Interpolation)\n");
    }
    gpu::g_interp.store(want, std::memory_order_relaxed);
}

void After(int fn, Call c) {
    switch (fn) {   // only these do anything: the rest skip g_lock
    case D3DF_D3DDevice_CreateVertexShader:
    case D3DF_D3DDevice_CreatePixelShader:
    case D3DF_D3DDevice_EndVisibilityTest:
    case D3DF_D3DDevice_Swap:
        break;
    default:
        return;
    }
    std::lock_guard<std::recursive_mutex> lock(g_lock);
    switch (fn) {
    case D3DF_D3DDevice_CreateVertexShader: {
        uint32_t h = g_new_out ? R32(g_new_out) : 0;
        if (h) {
            auto vs = ReadVertexShader(g_new_decl, g_new_func);
            vs->handle = h;
            g_vs[h] = vs;
        }
        break;
    }
    case D3DF_D3DDevice_CreatePixelShader: {
        uint32_t h = g_new_out ? R32(g_new_out) : 0;
        if (h && g_new_decl) {
            auto ps = std::make_shared<gpu::PixelShader>();
            std::memcpy(ps->def, HostPtr(g_new_decl), sizeof(ps->def));
            ps->handle = h;
            g_ps[h] = ps;
        }
        break;
    }
    case D3DF_D3DDevice_SetRenderTarget:             // the default target when the argument was 0
        break;
    case D3DF_D3DDevice_EndVisibilityTest: {
        // its report slot: 16 bytes in the device's pages of them (allocated by the body as needed), where the
        // GPU writes the count; the renderer writes it there instead, once the frame's draws are done
        uint32_t dev = R32(kDevicePtr), page = dev ? R32(dev + 0x7D4 + (g_vis_index >> 8) * 4) : 0;
        if (g_backend && !g_mirror && page) g_backend->VisibilityEnd(page + (g_vis_index & 0xFF) * 16);
        break;
    }
    case D3DF_D3DDevice_Swap:
        // the swap turns the back buffer's surface to the other buffer's memory: the frame's first
        // clear (made before any SetRenderTarget) goes there, not into the picture just shown -- the
        // picture a cut's cross-fade copies at the next frame
        if (g_state.rt.header) g_state.rt = SurfaceOf(g_state.rt.header);
        break;
    default:
        break;
    }
}

bool g_started;

void Start() {
    g_started = true;
    const char* e = std::getenv("NGB_RENDERER");
    g_mirror = !e || std::strcmp(e, "d3d") != 0;
    g_state = gpu::State{};
    g_backend = gpu::CreateBackend();
    if (g_backend && !g_backend->Init(640, 480)) {
        g_backend.reset();
        if (gpu::g_init_retry) {   // the NV2A renderer's device is not up yet: at the next call
            gpu::g_init_retry = false;
            g_started = false;
            return;
        }
        std::fprintf(stderr, "[D3D] renderer init failed\n");
        if (!g_mirror) ngb_renderer_fatal("The renderer could not start on this GPU (details above in the log).");
    }
    // Graphics > Multithreaded Renderer (off by default: for slower CPUs), or NGB_D3D_THREAD=1 or 0 over it; NGB_D3D_THREAD=capture: the
    // renderer draws from a recording of the calls on the title's thread (src/d3d/gpu/threaded.cpp)
    // Graphics > Frame Interpolation (or NGB_INTERP=1 or 0 over it) needs the recording: it turns it on as well
    const char* thread = std::getenv("NGB_D3D_THREAD");
    const char* interp = std::getenv("NGB_INTERP");
    gpu::g_interp = interp ? std::clamp(std::atoi(interp), 0, 4) : WantedInterp();   // (NGB_INTERP=n: that mode, 4 Variable)
    g_interp_env = interp != nullptr;
    if (g_backend && (thread ? std::strcmp(thread, "0") != 0 : ngb_pc_setting(30) != 0 || gpu::g_interp != 0)) {
        g_backend = gpu::CreateThreadedBackend(std::move(g_backend));
        __atomic_store_n(&ngb_render_threaded, 1, __ATOMIC_RELAXED);
        std::fprintf(stderr, "[D3D] drawing from a recording of the calls\n");
    }
    std::fprintf(stderr, "[D3D] renderer on (%s)\n", g_mirror ? "mirroring the NV2A emulation" : "drawing to the window");
}

// Calls that end here, their library body skipped (stage B): what the body would add to the push buffer only feeds
// the NV2A emulation, which draws nothing while this renderer draws. Both below by default since 0.9.57 (8% less
// CPU on a desktop, the pictures as they were in five chapters and the shaders' scenes); NGB_D3D_TAKE=name,name...
// only those, NGB_D3D_TAKE=none none.
// Only these can be taken, each checked in the library's code: its arguments' bytes (its ret n), and why
// skipping it leaves nothing the title or the rest of the library reads
struct Takeable { int fn; uint32_t ret; };
constexpr Takeable kTakeable[] = {
    {D3DF_CDevice_SetStateVB, 8},              // the lazy state flush (sub_003D1E60) and the vertex arrays: methods only
    // (not SetStateUP: it also works out the size of DrawVerticesUP's vertices, device +0xBCC/+0xBD0, for its copy)
    {D3DF_D3DDevice_SetRenderState_Simple, 0}, // two words into the push buffer (the inlined caller keeps the state)
    // (not SetLight and LightEnable: the title reads the device's light table itself, sub_0019E150, for the
    // vertex shader constants of what it lights by hand)
};
uint32_t g_take_ret[D3DF_COUNT];
bool g_take[D3DF_COUNT];

void TakeInit() {
    const char* e = std::getenv("NGB_D3D_TAKE");
    if (!e) e = "CDevice_SetStateVB,D3DDevice_SetRenderState_Simple";
    // (the Multithreaded Renderer too: the library's resource stamps, which its waits read, are SetTexture's,
    // SetPalette's and SetStreamSource's, and the fences SetFence's and the draws'; none of them taken)
    // (nor while the NV2A emulation draws too, unseen, for a comparison: it needs every method)
    if (g_mirror || std::getenv("NGB_D3D_KEEP_NV2A") || !std::strcmp(e, "none")) return;
    for (const Takeable& t : kTakeable) {
        const char* n = d3d_funcs[t.fn].name;
        size_t len = std::strlen(n);
        for (const char* p = e; (p = std::strstr(p, n)); p += len)
            if ((p == e || p[-1] == ',') && (p[len] == ',' || !p[len])) {
                g_take[t.fn] = true;
                g_take_ret[t.fn] = t.ret;
                std::fprintf(stderr, "[D3D] taking %s\n", n);
                break;
            }
    }
}

}  // namespace

extern "C" int d3d_hle_call(int fn, uint32_t regs[8]) {
    if (!g_started) {
        Start();
        if (g_started) TakeInit();
    }
    bool took = Before(fn, Call{regs});
    if (!took && unsigned(fn) < D3DF_COUNT && g_take[fn]) {
        regs[EAX] = 0;
        regs[ESP] += 4 + g_take_ret[fn];   // its ret n
        took = true;
    }
    return took ? 1 : 0;
}

// after the Swap hook, out of g_lock and the host section (src/d3d/d3d.c): the frame wait (gpu::Backend::FrameWait).
// g_backend is set at the first call, and wrapped for Frame Interpolation at a Swap (InterpFollow), by this same thread.
extern "C" void d3d_hle_frame_wait(void) {
    if (g_backend) g_backend->FrameWait();
}

// D3DDevice_BeginVisibilityTest, inlined into the title (src/d3d/d3d_hooks.c)
extern "C" void d3d_visibility_begin(void) {
    if (!g_started) Start();
    std::lock_guard<std::recursive_mutex> lock(g_lock);
    if (g_backend && !g_mirror) g_backend->VisibilityBegin();
}

extern "C" void d3d_hle_after(int fn, const uint32_t regs[8]) {
    if (!g_started) Start();
    After(fn, Call{const_cast<uint32_t*>(regs)});
}

// src/native_fps.c, a tick: its pictures planned (how many, when each is shown and how far along it is; 0 the mode is
// off), each extra one begun, each but the last shown (the last is the Swap's), and what drawing one took
extern "C" int ngb_native_on(void) { return g_native_mode; }
extern "C" int ngb_native_plan(int paired, int64_t logic_us, int64_t* at, float* t, int64_t* until) {
    std::lock_guard<std::recursive_mutex> lock(g_lock);
    if (!g_native) return 0;
    g_native_pace.Logic(double(logic_us));
    g_native_n = NativePlan(nv2a_present_now_us(), paired != 0, g_native_at, t);
    g_native_paired = paired != 0;
    g_native_made = 0;
    std::memcpy(at, g_native_at, sizeof g_native_at);
    *until = int64_t(g_native_pace.period());
    return g_native_n;
}
extern "C" void ngb_native_extra_begin(int64_t at_us) {
    std::lock_guard<std::recursive_mutex> lock(g_lock);
    if (!g_backend) return;
    const int64_t v[2] = {++g_native_made, at_us};
    g_backend->Native(gpu::Backend::kNativeExtra, v, 2);
}
extern "C" void ngb_native_show(int64_t at_us) {
    std::lock_guard<std::recursive_mutex> lock(g_lock);
    if (!g_backend) return;
    g_backend->NativeMid();
    g_backend->Present(g_state.rt);
    if (!g_native_made) g_backend->Native(gpu::Backend::kNativeShow, &at_us, 1);   // (an extra one is shown by its Present)
}
double g_native_rec = 1000;   // an extra picture on the title's thread alone (its walk; recorded, with the renderer's thread)
extern "C" void ngb_native_cost(int extra, int64_t us) {
    std::lock_guard<std::recursive_mutex> lock(g_lock);
    // (one slow one -- the title's other threads had the CPU, a shader was made -- counts as twice the usual at most:
    // taken whole, the pacer went to every other refresh at each, and back only seconds later)
    static double usual = 1500;
    const double most = std::max(usual * 2, 1000.0);
    usual += (std::min(double(us), 16667.0) - usual) * 0.05;
    us = std::min<int64_t>(us, int64_t(most));
    // (with none between, by the tick's own walk, as the pacer's cost is: left as it was when they stopped, the first
    // ones after it would be begun far too early)
    if (extra || !g_native_pace.divide()) g_native_rec += (std::min<double>(double(us), 16667) - g_native_rec) * (double(us) > g_native_rec ? 0.1 : 0.05);
    extra ? g_native_pace.Cost(double(us)) : g_native_pace.Draw(double(us));
    // (the render thread's part of the last extra picture: only as one is made, or an old one would count again and again)
    if (extra) g_native_pace.Render(g_backend ? double(g_backend->NativeCost()) : 0);
}
extern "C" void ngb_native_parts(double* v) {   // (the log's) the title's part, the renderer's, the pacer's cost and frame, its slot step
    v[0] = g_native_rec, v[1] = g_native_pace.render(), v[2] = g_native_pace.cost(), v[3] = g_native_pace.draw();
    v[4] = g_native_pace.divide();
}
extern "C" int64_t ngb_native_one(void) {   // from its start to its picture made, us: walked, then drawn
    const int64_t render = int64_t(g_native_pace.render());
    return render ? int64_t(g_native_rec) + render : int64_t(g_native_pace.cost());
}
extern "C" int64_t ngb_native_step(void) {  // each one more after it, us: with a render thread of its own, the walk
    const int64_t render = int64_t(g_native_pace.render());   // of one goes on while the last is drawn
    return render ? std::max(int64_t(g_native_rec), render) : int64_t(g_native_pace.cost());
}

// (other guest threads -- the sound's, the streaming's -- may run meanwhile; on Windows a high resolution timer)
// (on Windows a preemption cannot land in a wait inside a DLL: the CPU is handed over between short naps, as the
// title's GPU waits do in nv2a_host.c)
extern "C" void ngb_wait_us(int64_t us) {
#if defined(_WIN32)
    vcpu_quiet_begin();
#else
    vcpu_yield_anywhere_begin();
#endif
    for (const int64_t until = nv2a_present_now_us() + us; ;) {
        const int64_t left = until - nv2a_present_now_us();
        if (left <= 0) break;
        vcpu_nap_us(unsigned(std::min<int64_t>(left, 2000)));
#if defined(_WIN32)
        vcpu_yield_any();
        vcpu_quiet_begin();
#endif
    }
#if defined(_WIN32)
    vcpu_quiet_end();
#else
    vcpu_yield_anywhere_end();
#endif
}

// src/native_fps.c: a walk of the tick's render lists starts, t of the way from the last tick to this one (the first of
// a tick: fresh), or the last one is done (t 0, fresh 0 and walk 0)
extern "C" uint32_t ngb_native_meshes(int walk, int fresh, float t) {
    std::lock_guard<std::recursive_mutex> lock(g_lock);
    if (fresh) g_mesh_was.swap(g_mesh_now), g_mesh_now.clear();
    g_mesh_nth.clear();
    if (g_backend && g_native && walk != g_mesh_walk) {
        const int64_t on = walk;
        g_backend->Native(gpu::Backend::kNativeWalk, &on, 1);
    }
    g_mesh_walk = walk != 0;
    g_mesh_t = t;
    g_worlds_due = 15;
    g_state.normal_worlds = 0;
    uint32_t n = g_mesh_moved;
    g_mesh_moved = 0;
    return n;
}
