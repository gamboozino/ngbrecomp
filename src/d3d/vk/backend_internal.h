#pragma once
// Internal declarations shared across the Vulkan backend translation units.

#include "port.h"
#ifdef __ANDROID__
#include <sys/resource.h>
#endif
#include <volk.h>
#include <vk_mem_alloc.h>

#include <algorithm>
#include <bit>
#include <map>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <sstream>
#include <iomanip>
#include <memory>
#include <set>
#include <string>
#include <atomic>
#include <chrono>
#include <mutex>
#include <thread>
#include <condition_variable>
#include <deque>
#include <unordered_map>
#include <vector>
#include <sys/stat.h>
#include <unistd.h>

#include "gpu/backend.h"
#include "gpu/shaders.h"
#include "gpu/texture.h"
#include "gpu/vertex.h"
#include "gpu/headers.h"
#include "kernel/kernel.h"
#include "vk/spirv.h"
#include "nv2a_vk_share.h"   // the NV2A renderer's device and presenter (NGB_RENDERER=d3d)
#include "ingame_menu.h"
#include "pc_menu.h"
#include "texpack.h"
extern "C" {
#include "quick_select.h"
bool nv2a_present_show_fps(void);   // xboxrecomp present_sdl.c: the frame counter on
extern volatile int nv2a_fps_drawn_outside;   // (its own corner copy off once this draws it)
int ngb_fps_picture(uint32_t* out, size_t max, int* w, int* h, unsigned* serial);   // src/fps_text.c
extern volatile int ngb_fps_target_h;
int ngb_fps_cap(int h, float* scale);
int ngb_version_shown(void);
int ngb_version_picture(uint32_t* out, size_t max, int* w, int* h, unsigned* serial);
int ngb_bow_aiming(void);   // src/camera.c: Bow Crosshair
}
constexpr int kCrosshairSize = 64;   // Bow Crosshair's picture (src/quick_ui.c ngb_crosshair_picture)
constexpr int kFpsWidth = 1024, kFpsHeight = 128;   // the counter's picture, at most (src/fps_text.c's)

extern "C" volatile int ngb_nv2a_logdraws;   // xemu pgraph/vk/draw.c

#include "vk/pack_loader.h"

namespace gpu::vk_internal {

using kernel::HostPtr;

inline float Bits(uint32_t v) { float f; std::memcpy(&f, &v, 4); return f; }

// D3DTSS_MIPMAPLODBIAS as the console's D3D gives it to the GPU: its signed 5.8 fixed-point field, -16 to just
// under 16. A NaN -- the Chapter 2 pond's ripple maps have FFFFFFFF -- comes out as 0x1000, -16 (xemu's
// register model, fed by the game's own D3D code, shows it): the hardware then always reads the top level,
// and the game never fills the others (they hold noise). Given to Vulkan as a NaN, AMD took 0 and Nvidia
// other levels: the banded water of #16.
inline float LodBias(uint32_t raw) {
    float b = Bits(raw);
    if (!(b == b)) return -16.0f;
    return std::clamp(std::floor(b * 256.0f), -4096.0f, 4095.0f) / 256.0f;
}

inline void Color(uint32_t argb, float* o) {
    o[0] = ((argb >> 16) & 255) / 255.0f;
    o[1] = ((argb >> 8) & 255) / 255.0f;
    o[2] = (argb & 255) / 255.0f;
    o[3] = (argb >> 24) / 255.0f;
}

inline uint32_t SimpleState(const State& s, uint32_t method) { return s.simple[method >> 2]; }

// D3D's enums to Vulkan's
inline VkBlendFactor Blend(uint32_t v, bool alpha) {
    switch (v) {
    case 0: return VK_BLEND_FACTOR_ZERO;
    case 1: return VK_BLEND_FACTOR_ONE;
    case 0x300: return alpha ? VK_BLEND_FACTOR_SRC_ALPHA : VK_BLEND_FACTOR_SRC_COLOR;
    case 0x301: return alpha ? VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA : VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
    case 0x302: return VK_BLEND_FACTOR_SRC_ALPHA;
    case 0x303: return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    case 0x304: return VK_BLEND_FACTOR_DST_ALPHA;
    case 0x305: return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
    case 0x306: return alpha ? VK_BLEND_FACTOR_DST_ALPHA : VK_BLEND_FACTOR_DST_COLOR;
    case 0x307: return alpha ? VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA : VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
    case 0x308: return VK_BLEND_FACTOR_SRC_ALPHA_SATURATE;
    case 0x8001: return VK_BLEND_FACTOR_CONSTANT_COLOR;
    case 0x8002: return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR;
    case 0x8003: return VK_BLEND_FACTOR_CONSTANT_ALPHA;
    case 0x8004: return VK_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA;
    default: return VK_BLEND_FACTOR_ONE;
    }
}

inline VkBlendOp BlendOp(uint32_t v) {
    switch (v) {
    case 0x800A: return VK_BLEND_OP_SUBTRACT;
    case 0x800B: return VK_BLEND_OP_REVERSE_SUBTRACT;
    case 0x8007: return VK_BLEND_OP_MIN;
    case 0x8008: return VK_BLEND_OP_MAX;
    default: return VK_BLEND_OP_ADD;
    }
}

// D3DCMP_NEVER (0x200) .. ALWAYS (0x207) in Vulkan's order, which is the same
inline VkCompareOp Cmp(uint32_t v) { return VkCompareOp(v >= 0x200 && v <= 0x207 ? v - 0x200 : 7); }

inline VkStencilOp StencilOp(uint32_t v) {
    switch (v) {
    case 0: return VK_STENCIL_OP_ZERO;
    case 0x1E01: return VK_STENCIL_OP_REPLACE;
    case 0x1E02: return VK_STENCIL_OP_INCREMENT_AND_CLAMP;
    case 0x1E03: return VK_STENCIL_OP_DECREMENT_AND_CLAMP;
    case 0x150A: return VK_STENCIL_OP_INVERT;
    case 0x8507: return VK_STENCIL_OP_INCREMENT_AND_WRAP;
    case 0x8508: return VK_STENCIL_OP_DECREMENT_AND_WRAP;
    default: return VK_STENCIL_OP_KEEP;
    }
}

inline VkSamplerAddressMode Address(uint32_t v) {
    switch (v) {
    case 2: return VK_SAMPLER_ADDRESS_MODE_MIRRORED_REPEAT;
    case 3: case 5: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    case 4: return VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    default: return VK_SAMPLER_ADDRESS_MODE_REPEAT;
    }
}

inline VkFormat VertexFormat(uint8_t dxgi) {
    switch (dxgi) {
    case 2: return VK_FORMAT_R32G32B32A32_SFLOAT;
    case 6: return VK_FORMAT_R32G32B32_SFLOAT;
    case 13: return VK_FORMAT_R16G16B16A16_SNORM;
    case 14: return VK_FORMAT_R16G16B16A16_SINT;
    case 16: return VK_FORMAT_R32G32_SFLOAT;
    case 28: return VK_FORMAT_R8G8B8A8_UNORM;
    case 37: return VK_FORMAT_R16G16_SNORM;
    case 38: return VK_FORMAT_R16G16_SINT;
    case 41: return VK_FORMAT_R32_SFLOAT;
    case 42: return VK_FORMAT_R32_UINT;
    case 49: return VK_FORMAT_R8G8_UNORM;
    case 58: return VK_FORMAT_R16_SNORM;
    case 59: return VK_FORMAT_R16_SINT;
    case 61: return VK_FORMAT_R8_UNORM;
    case 87: return VK_FORMAT_B8G8R8A8_UNORM;
    default: return VK_FORMAT_R32G32B32A32_SFLOAT;
    }
}

inline VkFormat TextureFormat(Host h) {
    switch (h) {
    case Host::BC1: return VK_FORMAT_BC1_RGBA_UNORM_BLOCK;
    case Host::BC2: return VK_FORMAT_BC2_UNORM_BLOCK;
    case Host::BC3: return VK_FORMAT_BC3_UNORM_BLOCK;
    case Host::BC7: return VK_FORMAT_BC7_UNORM_BLOCK;
    case Host::R32F: return VK_FORMAT_R32_SFLOAT;
    case Host::R16Unorm: return VK_FORMAT_R16_UNORM;
    default: return VK_FORMAT_B8G8R8A8_UNORM;
    }
}

constexpr VkFormat kColorFormat = VK_FORMAT_B8G8R8A8_UNORM;

constexpr VkDeviceSize kRingSize = 64u << 20;   // vertices, indices and constants of one frame
constexpr uint32_t kQuadVertices = 6;
#ifdef __ANDROID__
extern "C" __attribute__((weak)) int ngb_touch_shown(void);   // src/touch_pad.c (Android): its controls on screen
inline bool touch_shown() { return ngb_touch_shown && ngb_touch_shown(); }
#else
inline bool touch_shown() { return false; }   // (no touch controls; macOS's linker refuses a weak symbol never defined)
#endif
extern "C" int nv2a_dirty_stamp(const void* host, size_t len, uint64_t* stamp);   // xboxrecomp nv2a_dirty.c
extern "C" {
extern int ngb_frame_draws, ngb_frame_3d_draws;
extern int ngb_frame_done_2d;
extern volatile int ngb_trace_request;
}
extern int g_step_frame;

#include "glow_options.h"

// an image of ours: a render target or a texture
struct Image {
    VkImage image = VK_NULL_HANDLE;
    VmaAllocation mem = nullptr;
    VkImageView view = VK_NULL_HANDLE;
    VkFormat format = VK_FORMAT_UNDEFINED;
    VkImageLayout layout = VK_IMAGE_LAYOUT_UNDEFINED;
    uint32_t w = 0, h = 0, layers = 1, levels = 1, samples = 1;
    bool depth = false;
};

struct Target {
    Image img;
    Image ms;                  // MSAA: drawn into, resolved into img at the end of each pass
    uint32_t gw = 0, gh = 0;   // guest size
    uint32_t samples = 1;
    bool drawn = false;
    bool split_due = false;    // drawn into since the last command buffer split (SplitCommands)
    uint32_t drawn_out = 0, drawn_in = 0;   // the tick it was last drawn in, outside the walk and in it (FindRead); an extra picture's own: in
    uint32_t Drawn() const { return std::max(drawn_out, drawn_in); }
    bool ms_stale = false;     // img holds the picture, ms not yet: filled from img before the next pass
    Image fb;                  // a copy of img for a draw that reads the target it draws into (BindTexture)
    uint32_t addr = 0;         // its guest memory (physical)
    uint64_t stamp = 0;        // the CPU's writes to that memory when last drawn into (StampTarget)
    bool stamped = false;
};

struct Tex {
    Image img;
    int gen = -1;              // made with generated mipmaps (1), or as given (0)
    bool pack = false;         // drawn from a texture pack's picture (its own size, mipmaps made)
    bool pack_wait = false;    // the game's own for now: its pack picture being read (PackLoader)
    uint64_t sig = 0;          // the guest bytes (and palette) it was made from
    uint64_t pack_id = 0;      // the pack picture drawn or waited on: sig, or a map's door-free id (map_id)
    uint64_t map_id = 0;       // a map's id without its doors' colours (#356), 0 for any other texture
    uint32_t used = 0;         // frame last used
    TexInfo info;
    std::vector<uint8_t> check;   // NGB_D3D_BUMPCHECK: a bump map's top level as uploaded, to read back against
};

// PipeKey::has_ds: 1 a depth target; kDsDynamicBias the depth bias set at the draw (the map pieces' pull, below):
// a bit of an existing field, so the key -- and every pipeline the caches and the seed keep -- stays as it was
constexpr uint32_t kDsDynamicBias = 2;
struct PipeKey {
    uint64_t vs, ps;
    uint32_t regs, elements[16], strides[16];
    uint32_t topo, strip;
    uint32_t blend, src, dst, op, wmask;
    uint32_t zen, zwrite, zfunc, sten, sfunc, smask, swmask, sfail, szfail, spass;
    int32_t zbias;
    float zslope;
    uint32_t cull, ccw, cullfront, fill;
    uint32_t has_rt, has_ds, ds_format, samples;
    bool operator==(const PipeKey& o) const { return std::memcmp(this, &o, sizeof(*this)) == 0; }
};
struct PipeHash {
    size_t operator()(const PipeKey& k) const { return size_t(Hash(&k, sizeof(k))); }
};
inline bool Lines(const PipeKey& k) { return k.topo == 1 || k.fill == 0x1B01; }
int SectionPull();

void DumpTexture(const TextureDesc& d, const FormatInfo& fi, const uint8_t* guest, const uint32_t* palette,
                 const char* dir, const char* name);

class VulkanBackend final : public Backend {
public:
    ~VulkanBackend() override;
    bool Init(uint32_t width, uint32_t height) override;
    void Clear(const State& s, uint32_t count, const uint8_t* rects, uint32_t flags, uint32_t color, float z,
               uint32_t stencil) override;
    void Draw(const State& s, uint32_t prim, uint32_t start, uint32_t count, const uint8_t* indices) override;
    void Copy(const Surface& src, const Surface& dst, uint32_t count, const uint8_t* src_rects,
              const uint8_t* dst_points) override;
    void Present(const Surface& front) override;
    void Sync(uint32_t, uint32_t) override {}
    void SyncLate(uint32_t) override {}
    void Flush() override { Submit(); }
    void SetGamma(const uint8_t* ramp) override;
    void VisibilityBegin() override {
        if (replay_) return;
        vis_on_ = true;
        vis_test_++;
    }
    void SetReplay(bool on) override {
        replay_ = on;
        if (on && (replay_stale_ >> replay_index_ & 1)) {
            SyncReplayTargets();
            replay_stale_ &= ~(1u << replay_index_);
        }
    }
    void ReplaySkipped() override { replay_stale_ = ~0u; }
    void ReplayIndex(int i) override { replay_index_ = std::clamp(i, 1, kReplaysMost); }
    void ReplaysMade(int n, int most) override {
        // (made the game's now, at this frame's end: the next frame's replay builds on this one, as the game does.
        // Made as it is next used, it would build on that frame already drawn, its motion blur a step ahead)
        for (int i = n + 1; i <= std::min(most, kReplaysMost); i++) {
            replay_index_ = i;
            replay_ = true;
            SyncReplayTargets();
            replay_ = false;
            replay_stale_ &= ~(1u << i);
        }
        replay_stale_ |= ~0u << (std::max(n, most) + 1);
    }
    void Pictures(int k) override {
        if (std::max(k, 1) != pictures_) replay_stale_ = ~0u;   // (a replay index unused meanwhile fell behind)
        pictures_ = std::max(k, 1);
    }
    void SetHold(bool on) override {
        if (hold_ && !on) {
            FreeReplayTargets();   // (switched off: their memory back)
            native_tick_ = 0;      // (and no ticks: Frame Interpolation's replay would read the title's targets for its own)
            native_in_ = false;
            for (auto& [k, t] : targets_) t.drawn_out = t.drawn_in = 0;
        }
        hold_ = on;
    }
    void FreeReplayTargets();
    int replay_index_ = 1;   // which of a frame's replays (1-4): each its own targets
    int pictures_ = 1;       // pictures a frame (the game's and its replays')
    void ReplayShowAt(int64_t at_us) override { replay_at_ = at_us; }
    int64_t replay_at_ = 0;   // when the replay's picture is shown (0 at once)
    uint32_t replay_stale_ = ~0u;   // by replay index: a frame went without it, its targets behind the game's
    void SyncReplayTargets();
    void ShowHeld(int64_t at_us) override {
        if (held_ && at_us > 0) nv2a_present_set_external_at(held_->image, held_->w, held_->h, at_us);
        else if (held_) nv2a_present_set_external(held_->image, held_->w, held_->h);
        held_ = nullptr;
    }
    void ShowHeldRepeated(int again, int64_t step_us) override {
        if (!held_) return;
        nv2a_present_set_external(held_->image, held_->w, held_->h);
        int64_t t0 = nv2a_present_now_us();   // (after it: it can wait for a refresh)
        for (int i = 1; i <= again; i++)
            nv2a_present_set_external_at(held_->image, held_->w, held_->h, t0 + step_us * i);
        held_ = nullptr;
    }
    void ShowHeldAt(const int64_t* at_us, int n) override {
        for (int i = 0; held_ && i < n; i++)
            nv2a_present_set_external_at(held_->image, held_->w, held_->h, at_us[i]);
        held_ = nullptr;
    }
    bool replay_ = false;   // a frame drawn again (frame interpolation)
    // the replay's render targets its own (targets_' key, bits 60-62): the game's keep what its frame drew (a
    // motion blur building on the last picture builds on the last of its own kind)
    // (each replay of a frame its own set, bits 60-62 its index: an effect building on its last picture steps once
    // a frame in each, as in the game's)
    static constexpr int kReplaysMost = 4, kReplayShift = 60;
    static constexpr uint64_t kReplayBits = 7ull << kReplayShift;
    // a target to read from. With pictures between the ticks (src/native_fps.c) each has its own; but the title's when
    // that was drawn this tick outside the render lists' walk and not in it (the shadow's picture): drawn once, it is
    // every picture's. So is one drawn in an earlier tick, not since, and after the picture's own was, whichever picture
    // drew it: the screen as an item's box opened, copied once and faded from for 20 ticks (each picture faded from its
    // own, a screen from long before: it flickered between the two)
    std::unordered_map<uint64_t, Target>::iterator FindRead(uint64_t key) {
        auto own = targets_.find(key | ReplayKey());
        if (!native_tick_ || (own != targets_.end() && own->second.Drawn() == native_tick_)) return own;
        auto g = targets_.find(key);
        if (g != targets_.end()) {
            if (g->second.drawn_out == native_tick_ && g->second.drawn_in != native_tick_) return g;
            // (drawn by the title in the walk: an extra picture draws its own there too, or reads what it drew the tick
            // before, a blur's; one it has not had since longer is again one drawn once)
            if (g->second.drawn_in == native_tick_)
                return own != targets_.end() && own->second.Drawn() + 1 >= native_tick_ ? own : g;
        }
        auto best = own;
        uint32_t last = own == targets_.end() ? 0 : own->second.Drawn();
        for (uint64_t i = 0; i <= uint64_t(kReplaysMost); i++) {
            auto it = targets_.find(key | i << kReplayShift);
            if (it != targets_.end() && it->second.Drawn() > last && it->second.Drawn() < native_tick_) best = it, last = it->second.Drawn();
        }
        return best == targets_.end() ? g : best;
    }
    void NativeWalk(bool on) override {
        if (!native_tick_) native_tick_ = 1;
        native_in_ = on;
    }
    // ticks end at the title's Swap: what is drawn from one to the next, before the walk (the shadow's picture) or
    // after it, is that tick's
    void NativeTick() override { if (native_tick_) native_tick_++; }
    void NativeDrawn(Target* t) {
        if (t && native_tick_) (native_in_ || replay_ ? t->drawn_in : t->drawn_out) = native_tick_;
    }
    uint32_t native_tick_ = 0;
    bool native_in_ = false;
    uint64_t ReplayKey() const { return replay_ ? uint64_t(replay_index_) << kReplayShift : 0; }
    bool hold_ = false;     // the frame's picture kept for ShowHeld
    Image* held_ = nullptr;
    void VisibilityEnd(uint32_t report_va) override;
    void CapturePeek(const State& s, Peek& p) override;
    void CaptureQuick(QuickPeek& q) override;
    void UsePeek(const Peek& p) override { pk_ = p; pk_given_ = true; }
    void UseQuick(const QuickPeek& q) override { qk_ = q; }

private:
    // the game's side of the call being drawn (gpu::Peek) and of the frame (QuickPeek): taken here at the call, or
    // given by a render thread's capture (pk_given_) -- the drawing reads these, never the game itself
    Peek pk_;
    QuickPeek qk_;
    bool pk_given_ = false;
    uint32_t towers_lo_ = 0, towers_hi_ = 0;   // the towers' chunk's data, up to the next loaded chunk's
    uint32_t towers_frame_ = ~0u, peek_frames_ = 0;
    // ngb_2d_screen_frame as of the call: a 2D screen, knowing the 3D drawn so far this frame
    // (4: the game's HUD routine found play this frame -- play, however little 3D: first person facing an empty
    // view draws next to none, and its HUD was laid out as a 2D screen's)
    bool ScreenFrame(uint32_t threed) const {
        return (pk_.screen & 1) || ((pk_.screen & 2) && !(pk_.screen & 4) && threed < 30);
    }
    bool play_seen_ = false;   // a draw of this frame came after the HUD routine found play
    // device: the NV2A renderer's, shared, when NGB_RENDERER=d3d (its presenter then shows our
    // frames in the game window); else one of our own, drawing unseen (mirror mode)
    bool CreateInstance();
    bool CreateDevice();
    bool AdoptDevice(const nv2a_vk_shared& sh);
    bool FinishDevice();
    bool shared_ = false;
    void QueueSubmit(const VkSubmitInfo& si, VkFence fence);
    struct ContinuousRecord { uint32_t data=0,frame=~0u; };
    ContinuousRecord continuous_record_[3];
    Image continuous_glow_[3];
    uint32_t continuous_hits_[3]{};
    void InvalidateContinuousGlow(uint32_t data);
    int ContinuousGlowStage(const State& s,const Assembled& a,uint32_t count,bool chained=true);
    ContinuousRecord glow_final_;   // Corrected and Off: the 128x128 the game's last blur drew this frame
    int glow_stage_=-1;             // Corrected: this draw's stage of the game's chain (ClassifyGlowTarget)
    Image glow_avg_;                // Corrected: the bright pass averaged to the console's 256x256
    bool ContinuousGlowPass(Image& input,Image& output,uint32_t w,uint32_t h,int stage,const float* threshold);
    void ApplyContinuousGlow(const State& s,const Assembled& a,uint32_t count,Target& rt,const DrawConstants& c);
    Image glow_soft_[2];
    VkSampler glow_soft_sampler_=VK_NULL_HANDLE;
    bool SoftenGlow(Image& source);
    std::set<uint32_t> glow_targets_;
    void ClassifyGlowTarget(const State& s,const Assembled& a,uint32_t count);

    Image display_[12];   // copies of the front buffer for the presenter, in turn (DisplayRing of them)
    // (two frames' worth while interpolating: one still waiting to be shown is not drawn over)
    int DisplayRing() const { return !hold_ ? 3 : pictures_ > 4 ? 12 : 8; }
    Image quick_layer_;
    Image fps_layer_;   // the frame counter (FpsCounter, quick_menu.inc)
    std::vector<uint32_t> fps_pending_;   // its picture still to upload (a frame without one to show keeps it)
    bool fps_lettered_ = false;
    Image version_layer_;   // the version in the main menu's corner (VersionLabel, quick_menu.inc)
    std::vector<uint32_t> version_pending_;
    int version_w_ = 0, version_h_ = 0;
    Image crosshair_layer_;   // Bow Crosshair (Crosshair, quick_menu.inc)
    std::vector<uint32_t> crosshair_pending_;
    bool crosshair_made_ = false;
    Image quick_background_, quick_blur_, quick_soft_, quick_full_;   // the quick menu's paused background: small,
                                                          // its blur's other half, the blur blurred again,
                                                          // and the frame blitted for it
    Image quick_mip_[3];                                  // the frame at a half, a quarter and an eighth
    VkSampler quick_sampler_ = VK_NULL_HANDLE;
    void QuickMenu(Image& dst);
    void FpsCounter(Image& dst);
    void VersionLabel(Image& dst);
    void Crosshair(Image& dst);
    bool LayerDraw(Image& dst, Image& layer, std::vector<uint32_t>& pending, uint32_t lw, uint32_t lh, bool draw,
                   float x, float y, float vw, float vh);
    bool TextLayerDraw(Image& dst, Image& layer, std::vector<uint32_t>& pending, bool draw, float x, float y);
    void TextScale(const Image& dst, float* sx, float* up);
    // amount: how much of it, 0 to 1 (fading in and out)
    void QuickMenuBackground(Image& dst, float amount);
    // the title's gamma ramp (D3DDevice_SetGammaRamp: its Screen Adjustment -- gamma, brightness,
    // contrast), applied as the front buffer is copied for the presenter; identity: a plain copy
    uint8_t gamma_[768] = {};
    bool gamma_on_ = false, gamma_dirty_ = false;
    Image gamma_lut_;    // 256 x 1, each channel its ramp
    // src into dst through the gamma ramp (gamma_on_), with black beyond the middle's edges (bars: the
    // picture's part at each side, 0 none)
    void GammaCopy(Image& src, Image& dst, float bars = 0, float bars_y = 0);
    // The bars beside a 2D screen filled with its own colours, still: the picture's edges (16 bands a side,
    // rows left, right, top, bottom), blended in over the screen's first 2 s, then kept as they are --
    // a menu's animation does not move them (copied each frame, the sides flickered with it)
    Image edge_;
    VkSampler edge_sampler_ = VK_NULL_HANDLE;
    uint32_t edge_frames_ = 0;
    bool edge_use_ = false;   // (else the bars black: null2d_, cleared)
    bool barred_last_ = false;   // the frame before shown with bars (a 2D screen of its own art)
    bool barred_cover_last_ = false;
    uint32_t bar_since_ = 0;        // the first frame of the bars now shown
    bool bar_from_play_ = false;    // and they came straight after play (bar_black)
    bool picture_now_ = false;      // this frame drew an opaque picture across the screen (a chapter's clear, its card)
    bool picture_prev_ = false;     // the frame before did   // and that barred frame covered the screen itself (the pause menu's art)
    uint32_t fed_frames_ = 0;    // frames the bars were kept over a fading menu
    bool edge_fast_ = false;     // the fill follows the picture at once (a menu fading out)
    void EdgeSample(Image& src, float bars, float bars_y);
    int display_next_ = 0;
    // the quality settings (nv2a_quality_get), read once a frame: display-sized targets render
    // at scale_ times their size, small depth-only ones (shadow maps) at shadow_ times
    int scale_ = 1, shadow_ = 1, aniso_level_ = 0, msaa_ = 1;
    bool anisotropy_ = false;
    bool bc_ = true;   // the GPU reads DXT (textureCompressionBC); without it (Mali, Adreno) DXT is decoded to BGRA
    bool wide_lines_ = false;   // lines wider than a pixel (the sparks of a hit are 2.7 to 3, #51)
    float point_max_ = 1.0f;
    float view_yaw_ = 0, view_pitch_ = 0;   // NGB_D3D_VIEWLOG
    bool view_seen_ = false;
    uint32_t image_max_ = 4096;   // maxImageDimension2D: a texture pack's picture past it is not used
    std::unique_ptr<PackLoader> pack_loader_;   // texture pack pictures, read off this thread (#258)
    bool pack_enabled_last_ = true;             // last seen pgraph_vk_texpack_enabled() state (#344)
    float lod_bias_max_ = 0.0f;   // maxSamplerLodBias    // the largest point (largePoints): the particles are point sprites (#51)
    float line_max_ = 1.0f;
    VkSampleCountFlags ms_counts_ = VK_SAMPLE_COUNT_1_BIT;   // the device's for colour and depth together
    void ReadQuality();
    float hud_cover_ = 0;      // this frame's 2D picture area, in screens
    bool hud_menu_ = false;    // the frame before was a full-screen menu (most of it 2D pictures)
    float gauge_x_[4][2] = {}, gauge_prev_[4][2] = {};   // tall HUD gauges' columns (this frame, the one before)
    float top_left_now_ = -1e30f, top_left_prev_ = -1e30f;   // how far the top-left HUD (the health bar) reaches
    float mid_left_now_ = -1e30f, mid_left_own_ = -1e30f, mid_left_prev_ = -1e30f;   // and the line under the karma window
    // The HUD in play on a screen not 16:9 (HudPlace): this frame's pieces, and the elements -- pieces near
    // each other, together -- of the frame before, each with the side it keeps to
    struct HudBox { float x0, x1, y0, y1; uint32_t at; float edge = -1; float bottom = -1; bool glow = false; };   // (at: the draw's number in its frame;
                                                                            // edge, bottom: HudPlace's hud_edge_ and, for a
                                                                            // prompt, hud_bottom_y_ for it)
    struct HudElem { float x0, x1, y0, y1, ax, ay; uint32_t seen; bool gauge; float edge = -1;
                     float s0 = 1e30f, s1 = -1e30f;   // (edge: its outer edge at a side, as HudGroup has it; s0, s1:
                     float pic = 0, pic0 = 0, pic1 = 0, next = 0; };   // its reach across without the lights added
                     // over it; pic: its largest piece's area, pic0 and pic1 its sides; next: the next largest's area)
    std::vector<HudBox> hud_boxes_;
    std::vector<HudBox> quick_hud_now_, quick_hud_prev_;   // the quick menu's blur: each frame's 2D drawn into the back
                                                           // buffer, and the HUD's pieces (after the 3D) seen in the
                                                           // last two seconds (at: the frame last seen)
    std::vector<HudBox> hud_boxes_prev_;   // the frame before's (a piece drawn before the frame's 3D: the same quad, #219)
    std::vector<HudBox> hud_gauge_boxes_;   // the frame before's pieces of tall side gauges (hud_gauge_piece)
    std::vector<HudBox> hud_picture_boxes_;   // the frame before's pictures about the middle (hud_picture)
    std::vector<HudElem> hud_elems_, hud_memory_;   // the frame before's; and those of the last half minute
    // the frame's last 3D draw into the back buffer (its number): the HUD is drawn after it, what is drawn in
    // screen space before it is the 3D's (mist, spray) -- not grouped as the HUD (a draw cannot know it as it
    // is made: how many 3D draws a frame has changes from frame to frame)
    uint32_t last3d_now_ = 0;
    uint32_t last3d_prev_ = 0;   // the frame before's (the quick menu's blur under the HUD, #217)
    uint32_t last3d_known_ = 0;  // the last frame's that drew 3D: after one that drew none (a load's held picture,
                                 // all 2D) the quick menu's blur still under its HUD
    bool quick_blurred_ = false; // this frame's picture blurred for the quick menu before its HUD
    // the quick menu's background as this frame's draws have it (Draw, #217): the frame before's present's. A replay
    // (frame interpolation) has its frame's: the present hands qk_ the next frame's before the frame is replayed, and
    // the pictures in between were a step ahead of the frame's own, the fade going back and forth.
    struct QuickDraw { float blur = 0; bool held = false; };
    QuickDraw quick_draw_, quick_frame_;   // the next frame's draws', and those the frame just presented had
    uint32_t fronts_[4] = {};    // the targets last presented (guest addresses: the game turns two or three in turn)
    float hud_box_cover_ = 0;
    // a menu over the paused game (the save statue's): the paused picture drawn this frame, and how much of
    // the screen the 2D drawn over it covers -- little, and the game shows across the screen instead of bars
    bool paused_now_ = false;
    bool covered_now_ = false;   // this frame drew an opaque colour over the whole screen (so far)
    bool span_cover_now_ = false;   // this frame drew a colour over the whole screen, opaque or fading (so far)
    bool item_backdrop_ = false;    // and after it a picture over the whole screen: an item's or a tip's screen
    uint32_t pic_tex_ = 0;   // this frame's opaque picture across the screen so far: its texture, its right end
    float pic_x1_ = -1;
    float paused_cover_ = 0;   // how much of the screen the frame before's HUD pieces covered (the trace's)
    // a screen of panels over the game (a chapter clear's): an element large and about the middle, for 4 frames
    // running; over once there has been none for 8
    bool hud_panel_ = false;
    int hud_panel_count_ = 0;
    HudBox hud_panel_box_{}, hud_panel_seen_{};   // the panel's box (the union of the frames it was seen in)
    void HudPlace(float x0, float x1, float y0, float y1, float w, float h, float& ax, float& ay, bool glow);
    bool hud_bottom_ = false;  // HudPlace's last piece: of an element kept to the bottom, not a gauge (a prompt)
    float hud_edge_ = -1;      // HudPlace's last piece: its element's outer edge on the side it keeps to (-1 none)
    float hud_bottom_y_ = -1;  // and its element's bottom (the prompt's: Compact shrinks it toward it)
    uint32_t play_present_ = 0;   // the last frame with play's 3D (presents_): the prompt's frames just after it
    // The top left's topmost element (the health bar's, with the karma window once it joins): its edge for HUD
    // Aspect Corrected's anchor, taken once it has held for half a second (HudGroup, once a frame) -- the karma window
    // slides in from the left past the bar, the element's edge moving with it, and the bar moved left and back. Other
    // elements keep their own edges; after 10 frames without it (a load, the HUD hidden) the next one is taken at once
    bool tl_held_ok_ = false;
    float tl_held_ = 0, tl_cand_ = 0, tl_y0_ = 0;   // (tl_y0_: the held element's top, to find it again)
    uint32_t tl_since_ = 0, tl_seen_ = 0;
    float tl_box_[4] = {1e30f, 1e30f, 1e30f, 1e30f};   // that element's box this frame (as hud_elems_ has it)
    bool TlHeldElem(const HudElem& e) const {
        return e.x0 == tl_box_[0] && e.x1 == tl_box_[1] && e.y0 == tl_box_[2] && e.y1 == tl_box_[3];
    }
    bool hud_known_ = false;   // HudPlace's last piece: part of an element of the frames before (the HUD's)
    void HudGroup(float w, float h);
    int gauges_now_ = 0;
    uint32_t offscreen3d_ = 0;   // this frame's 3D draws into smaller targets (shadows, reflections, effects)
    uint32_t threed_ = 0, threed_prev_ = 0;   // 3D draws into the back buffer, this frame and the one before:
                                              // a screen with them is play (an underwater overlay is no menu)
    VolkDeviceTable d_{};
    struct SigMemo { uint64_t frame = 0, sig = 0, stamp = 0; bool stamped = false; };
    std::unordered_map<uint64_t, SigMemo> sig_memo_;   // texture bytes' signature: this frame's, and its pages' writes

    // the title's visibility tests (the sun's lens flare, #35): each draw in one counted by an occlusion query,
    // per frame slot; when the slot's frame is done, the counts summed per test, in console pixels, and
    // written to each ended test's report slot as the GPU would (xemu's renderer, not drawing, would say 0)
    static constexpr uint32_t kVisQueries = 512;
    struct VisQuery { uint32_t test; float div; };
    VkQueryPool vis_pool_[2] = {};
    // NGB_D3D_STATS: each command buffer's GPU time (timestamps at its start and end) and the render thread's waits
    // for the GPU in Submit, per frame in the stats line
    VkQueryPool ts_pool_[2] = {};
    bool ts_written_[2] = {};
    double ts_period_ns_ = 0;
    uint64_t gpu_ns_ = 0, sync_us_ = 0;
    uint32_t syncs_ = 0, stat_frames_ = 0;
    void TsEnd() {
        if (ts_pool_[slot_]) d_.vkCmdWriteTimestamp(cmd_, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, ts_pool_[slot_], 1);
    }
    void TsRead(int slot) {
        if (!ts_pool_[slot] || !ts_written_[slot]) return;
        uint64_t t[2];
        if (d_.vkGetQueryPoolResults(dev_, ts_pool_[slot], 0, 2, sizeof t, t, 8, VK_QUERY_RESULT_64_BIT) == VK_SUCCESS &&
            t[1] > t[0])
            gpu_ns_ += uint64_t(double(t[1] - t[0]) * ts_period_ns_);
        ts_written_[slot] = false;
    }
    std::vector<VisQuery> vis_q_[2];
    std::vector<std::pair<uint32_t, uint32_t>> vis_end_[2];   // test, report slot
    std::unordered_map<uint32_t, double> vis_sum_;
    uint32_t vis_test_ = 0;
    bool vis_on_ = false;
    void VisResults(int slot);
    VkInstance inst_ = VK_NULL_HANDLE;
    VkPhysicalDevice phys_ = VK_NULL_HANDLE;
    uint32_t api_version_ = VK_API_VERSION_1_3;   // the device's (its own: 1.3; the NV2A renderer's: AdoptDevice)
    VkDevice dev_ = VK_NULL_HANDLE;
    VkQueue queue_ = VK_NULL_HANDLE;
    uint32_t qfam_ = 0;
    VmaAllocator vma_ = nullptr;
    VkFormat ds_format_ = VK_FORMAT_D24_UNORM_S8_UINT;

    // the frame's commands
    VkCommandPool pool_ = VK_NULL_HANDLE;
    // two frames in flight: the game records the next while the GPU draws the last; cmd_, fence_ and
    // the ring's half are the recording slot's
    VkCommandBuffer cmd_ = VK_NULL_HANDLE;
    VkFence fence_ = VK_NULL_HANDLE;
    VkCommandBuffer cmds_[2] = {};
    // a frame's commands in more than one command buffer (SplitCommands), submitted together with the last
    std::vector<VkCommandBuffer> extra_[2];
    size_t extra_at_[2] = {};
    std::vector<VkCommandBuffer> pending_;
    void SplitCommands();
    void SubmitWith(VkFence fence);
    VkFence fences_[2] = {};
    // Set 0 per draw: pushed (VK_KHR_push_descriptor), or on a driver without it (the Mali drivers of many MediaTek
    // phones, #158 #159) written to a set from the frame slot's pools and bound -- the pools emptied with the slot's
    // command buffer. NGB_D3D_NO_PUSH=1 takes the second way anywhere, for testing.
    bool push_ = true;
    std::vector<VkDescriptorPool> set_pools_[2];
    size_t set_pool_at_[2] = {};
    bool PushSet(uint32_t n, const VkWriteDescriptorSet* w);
    void ResetSets(int slot);
    bool submitted_[2] = {};
    int slot_ = 0;
    void EndFrame();
    // images no longer used, destroyed once no frame in flight can use them
    struct Retired { Image img; VkImageView view; uint32_t frame; };
    std::vector<Retired> graveyard_;
    const bool bumpcheck_ = std::getenv("NGB_D3D_BUMPCHECK") != nullptr;
    uint64_t bump_key_ = 0;           // textures_ key of the bump map last bound (NGB_D3D_BUMPCHECK)
    void BumpCheck(Tex& tx, const char* when);
    std::set<uint32_t> told_size_;    // textures logged as reading a target of another size (#16), or their own (| 1)
    void Retire(Image& img, VkImageView extra = VK_NULL_HANDLE);
    size_t EvictTextures(uint32_t idle_frames);   // textures unused that many frames: retired (#81)
    void QuadSnap(const State& s, const Assembled& a, uint32_t count, bool quad, uint32_t samples, DrawConstants& c);
    bool recording_ = false;
    uint32_t id_count_ = 0, id_file_frame_ = ~0u;   // NGB_D3D_IDVIEW=2
    FILE* id_file_ = nullptr;
    uint32_t section_pulled_ = 0;   // the drawbridge towers' draws pulled this frame (NGB_D3D_SECTION_LOG)
    void Begin();
    void Submit();
    uint32_t frame_ = 0;

    // the upload ring
    VkBuffer ring_ = VK_NULL_HANDLE;
    VmaAllocation ring_mem_ = nullptr;
    uint8_t* ring_cpu_ = nullptr;
    VkDeviceSize ring_pos_ = 0;
    VkDeviceSize ringAlign_ = 256;
    VkDeviceSize Upload(const void* data, VkDeviceSize bytes, VkDeviceSize align);
    // A draw's constants (the vertex shader's 3 KB, DrawConstants) as the last draw had them are used again where
    // they lie in the ring, not copied once more: on a phone the ring is uncached memory and these copies were
    // most of the render thread's memcpy time. Only while the ring has not started over (ring_epoch_).
    uint32_t ring_epoch_ = 0;
    struct Reuse {
        std::vector<uint8_t> bytes;
        VkDeviceSize at = 0;
        uint32_t epoch = ~0u;
    };
    Reuse vc_reuse_, dc_reuse_;
    uint32_t reuse_hits_ = 0, reuse_misses_ = 0;   // (NGB_D3D_STATS)
    VkDeviceSize UploadReused(Reuse& r, const void* data, VkDeviceSize bytes, VkDeviceSize align);

    // images
    bool CreateImage(Image& img, VkFormat fmt, uint32_t w, uint32_t h, uint32_t layers, uint32_t levels, bool depth,
                     bool cube, VkImageUsageFlags usage, uint32_t samples = 1, bool mutable_format = false);
    void DestroyImage(Image& img);
    void Barrier(Image& img, VkImageLayout to);

    // targets
    std::unordered_map<uint64_t, Target> targets_;
    Target* EnsureTarget(const Surface& s, bool depth);
    Target* MakeTarget(const Surface& s, bool depth, uint64_t key, uint32_t w, uint32_t h, uint32_t iw, uint32_t ih,
                       uint32_t samples);
    Target* bound_rt_ = nullptr;
    Target* draw_rt_ = nullptr;      // the colour target of the draw whose textures are being bound
    Target* bound_ds_ = nullptr;
    bool rendering_ = false;
    void BeginRendering(Target* rt, Target* ds);
    bool TargetStamp(const Target& t, uint64_t& stamp);
    void StampTarget(Target& t) { t.stamped = TargetStamp(t, t.stamp); }
    void EndRendering();
    void FillMs(Target& t);    // MSAA image from the plain one (a picture kept across a setting change)
    VkSampler fill_sampler_ = VK_NULL_HANDLE;

    // textures
    std::unordered_map<uint64_t, Tex> textures_;
    VkImageView BindTexture(const State& s, int stage, TexInfo& info, bool& from_target);
    Image null2d_, nullcube_, null3d_;
    std::unordered_map<uint64_t, VkSampler> samplers_;
    VkSampler Sampler(const State& s, int stage, const TexInfo& info);

    // shaders and pipelines
    VkDescriptorSetLayout set_layout_ = VK_NULL_HANDLE;
    VkPipelineLayout pipe_layout_ = VK_NULL_HANDLE;
    std::unordered_map<uint64_t, VkShaderModule> modules_;
    std::unordered_map<PipeKey, VkPipeline, PipeHash> pipelines_;
    VkShaderModule Module(uint64_t key, const std::function<std::string()>& src, bool vertex);
    VkPipeline Pipeline(const PipeKey& k);

    Assembled asm_;
    // the shader cache (ShaderCache below): how each module was made, its SPIR-V, the pipelines
    std::recursive_mutex cache_mu_;   // modules_ and pipelines_ (the prewarm thread fills them too)
    std::mutex compile_mu_;           // glslang, one at a time
    std::string cache_dir_;
    FILE* recipes_ = nullptr;         // cache_dir_/recipes.bin: modules' inputs, pipeline keys (appended)
    FILE* spirv_ = nullptr;           // cache_dir_/spirv.bin: SPIR-V by the hash of its HLSL (appended)
    FILE* seed_out_ = nullptr;        // NGB_D3D_SEED_RECORD: the same records, for a shipped seed
    std::unordered_map<uint64_t, std::vector<uint32_t>> spirv_by_src_;
    VkPipelineCache pcache_ = VK_NULL_HANDLE;
    uint32_t pcache_saved_ = 0;
    std::atomic<uint32_t> pipes_since_save_{0};
    std::thread saver_;                      // the periodic save of pcache_, off the frame (CacheSavePipelinesSoon)
    std::atomic<bool> saving_{false};
    // shaders and pipelines a draw needs and nothing has made yet: made at once while the frame has spent less
    // than compile_budget_us_ making them, then on a thread of their own while the draw is left out (a frame or
    // two) -- a short wait instead of geometry missing (#94), and no long hitch when an area brings dozens.
    // NGB_D3D_COMPILE_BUDGET_MS sets the budget (4; 0: always on the thread), NGB_D3D_SYNC_COMPILE=1 makes all at once.
    struct Job { bool pipeline; uint64_t key; std::string hlsl; bool vertex; PipeKey pk; };
    std::thread compiler_;
    std::mutex job_mu_;
    std::condition_variable job_cv_;
    std::deque<Job> jobs_;
    std::unordered_map<uint64_t, bool> pending_mods_;
    std::unordered_map<PipeKey, bool, PipeHash> pending_pipes_;
    std::unordered_map<PipeKey, bool, PipeHash> known_pipes_;   // the seed's and earlier sessions' (cache_mu_)
    bool async_ = true;      // the setting
    bool async_now_ = false; // for the draw being made (the backend's own passes make theirs at once)
    uint64_t compile_budget_us_ = 4000;
    bool Defer() const { return async_now_ && compile_us_ >= compile_budget_us_; }   // this one to the thread
    void Compiler();
    std::atomic<uint32_t> async_made_{0}, skipped_{0};
    std::thread prewarm_;
    std::atomic<bool> stop_{false};
    std::atomic<uint32_t> prewarm_done_{0};
    void CacheOpen();
    void CacheRecord(char kind, uint64_t key, const void* data, size_t n, FILE* only = nullptr);
    void CacheSavePipelines();
    void CacheSavePipelinesSoon();
    void CacheWritePipelines();
    void Prewarm();
    void WarmSamples(uint32_t samples);
    uint32_t warmed_samples_ = 0;
    std::atomic<uint32_t> warm_want_{0};   // the sample count being warmed: another stops the one under way
    bool Compile(const std::string& hlsl, bool vertex, std::vector<uint32_t>& spirv);
    bool SpirvKnown(const std::string& hlsl, bool vertex);
    VkShaderModule MakeModule(const std::vector<uint32_t>& spirv);
    VkPipeline MakePipeline(const PipeKey& k, VkShaderModule vs, VkShaderModule ps);
    std::string CurrentVertexProgramRecipe(const std::vector<uint32_t>& prog, uint16_t regs, uint64_t decode,
                                           uint32_t quad, std::vector<uint8_t>& out);
    uint64_t compile_us_ = 0;      // this frame's shader and pipeline making
    uint32_t compiles_ = 0, pipes_made_ = 0;

    // NGB_D3D_STATS: per frame, what the draws came to
    struct Stats { uint32_t draws, noasm, notarget, nopipe, drawn, clears, copies, passes; } st_{};
    std::unordered_map<uint32_t, uint32_t> rt_draws_;
    bool stats_ = false;

    // dumps
    std::string dump_dir_;
    FILE* trace_ = nullptr;   // F7's recording: draws.txt
    std::string trace_dir_;
    int trace_left_ = 0;
    uint32_t trace_pic_until_ = 0;   // NGB_TRACE_NOPIC=copy: pictures only around a copy into a 512x512 target
    Image trace_img_;         // the front buffer, small, for its picture
    void TraceFrame(Target& t);
    uint32_t dump_from_ = 0, dump_count_ = 0, presents_ = 0;
    void Dump(Target& t, const char* name = nullptr);
};

#define VKCHECK(x)                                                                  \
    do {                                                                            \
        VkResult r_ = (x);                                                          \
        if (r_ != VK_SUCCESS) {                                                     \
            std::fprintf(stderr, "[D3D] vulkan: %s failed (%d)\n", #x, int(r_));    \
            return false;                                                           \
        }                                                                           \
    } while (0)

}  // namespace gpu::vk_internal
