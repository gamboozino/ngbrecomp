// Vulkan backend: render pass management, draw dispatch, glow filter, copy, and HUD placement.
#include "vk/backend_internal.h"

namespace gpu::vk_internal {

static bool hud_picture(float x0, float x1, float y0, float y1, float w, float h);   // (below, HudPlace)

// The Tairon drawbridge's towers (NGB_D3D_SECTION_PULL=n depth steps, default 2, and NGB_D3D_SECTION_SLOPE=f console
// pixels' worth of depth slope, default 0.5; NGB_D3D_SECTION_PULL=0 turns it off). Ninja Gaiden Black's levels load in
// chunks (the game's table at 0x9504C0, 0x14 bytes a slot: +0 the chunk's data, +4 1 while loaded; a map piece object
// -- 0x54 bytes, drawn through the render list walk -- names its chunk at +8 as the slot's address + 4). By the
// drawbridge the towers' section lays its rubble faces over the town section's block walls in the same plane, cut into
// different triangles; their depths tie within a few steps either way and the two textures flicker -- in either
// renderer, as xemu's model of the console's depth gives the same ties -- where the Xbox shows the rubble steadily.
// The towers' pieces are pulled nearer here, and only theirs: a rule for every overlapping section (by load order)
// settled other places the other way round (a seam down a chapter 1 cliff). The towers' chunk is known by its header
// ("KMD", its size 0x4FF470 at +0xC: the same wherever it loads), a draw's by its vertex buffer's header (the loaded
// chunk whose data holds it).
constexpr uint32_t kChunkTable = 0x9504C4, kChunkSlot = 0x14, kChunkSlots = 64;
int SectionPull() {
    static const int n = std::getenv("NGB_D3D_SECTION_PULL") ? std::atoi(std::getenv("NGB_D3D_SECTION_PULL")) : 2;
    return n;
}
float SectionSlope() {   // NGB_D3D_SECTION_SLOPE=f: console pixels' worth of depth slope (0.5)
    static const float f = std::getenv("NGB_D3D_SECTION_SLOPE") ? float(std::atof(std::getenv("NGB_D3D_SECTION_SLOPE"))) : 0.5f;
    return f;
}
// the drawbridge towers' chunk as loaded ("KMD", its size 0x4FF470 at +0xC), as a range: its data to the next loaded
// chunk's (or the end of memory), 0..0 when not loaded -- a draw's vertex buffer header in it (the loaded chunk whose
// data holds it) for every draw, from one read of the table a frame
void TowersRange(uint32_t& lo, uint32_t& hi) {
    lo = hi = 0;
    for (uint32_t i = 0; i < kChunkSlots; i++) {
        uint32_t e = kChunkTable - 4 + i * kChunkSlot, base = kernel::R32(e);
        if (kernel::R32(e + 4) == 1 && base && kernel::R32(base) == 0x00444D4B && kernel::R32(base + 0xC) == 0x004FF470)
            lo = base;
    }
    if (!lo) return;
    hi = 0xFFFFFFFFu;
    for (uint32_t i = 0; i < kChunkSlots; i++) {
        uint32_t e = kChunkTable - 4 + i * kChunkSlot, base = kernel::R32(e);
        if (kernel::R32(e + 4) == 1 && base > lo && base < hi) hi = base;
    }
}
// the chunk slot of the map piece being drawn, or ~0u
uint32_t DrawChunkSlot() {
    if (g_draw_node < 0x10000 || g_draw_node >= 0x4000000) return ~0u;
    uint32_t g = kernel::R32(g_draw_node + 8);
    if (g < kChunkTable || g >= kChunkTable + kChunkSlot * kChunkSlots || (g - kChunkTable) % kChunkSlot) return ~0u;
    return (g - kChunkTable) / kChunkSlot;
}

// A 2D quad above 1x drawn as the console covers and samples it (gpu::QuadHlsl, the pixel shader's clamp): for an
// axis-aligned pretransformed 4-vertex quad, each stage's texture coordinate gradients in console pixels and the
// range the console's pixel centres sample -- the quad's own range less half a console pixel's worth at each side.
// Off (qsnap.x 0) at 1x, for other draws, and for a quad whose coordinates are generated or transformed.
void VulkanBackend::QuadSnap(const State& s, const Assembled& a, uint32_t count, bool quad, uint32_t samples,
                             DrawConstants& c) {
    std::memset(c.uvc, 0, sizeof(c.uvc));
    std::memset(c.uvg, 0, sizeof(c.uvg));
    std::memset(c.qsnap, 0, sizeof(c.qsnap));
    static const bool off = std::getenv("NGB_D3D_NO_QUADSNAP") != nullptr;
    // above 1x, or at 1x with MSAA (whose samples an edge between pixel centres covers in part: the same strips)
    if (off || !quad || !a.pretransformed || count != 4 || (c.surf[3] <= 1.0f && samples <= 1)) return;
    // a linearly filtered texture weighted by its alpha (qsnap.y, the pixel shader's kTexLinear stages): between
    // texels, as an upscaled picture samples, a transparent texel's colour is not blended into its opaque
    // neighbour's -- the light fringe where a sprite's picture meets the clear part of its texture (the pause
    // menu's dagger above 1x, #83). At the console's pixel centres it is the same texel as before.
    c.qsnap[1] = 1.0f;
    const VertexElement& pe = a.elements[0];
    if (pe.buffer >= a.buffer_count || !a.buffers[pe.buffer].src || !a.buffers[pe.buffer].stride) return;
    const auto& pb = a.buffers[pe.buffer];
    if (pb.bytes / pb.stride < 4) return;
    float xy[4][2], x0 = 1e30f, x1 = -1e30f, y0 = 1e30f, y1 = -1e30f;
    for (int v = 0; v < 4; v++) {
        std::memcpy(xy[v], pb.src + size_t(v) * pb.stride + pe.offset, 8);
        x0 = std::min(x0, xy[v][0]); x1 = std::max(x1, xy[v][0]);
        y0 = std::min(y0, xy[v][1]); y1 = std::max(y1, xy[v][1]);
    }
    // axis-aligned: every corner on the box, within a hundredth of a pixel (the pause menu's dagger has a corner at
    // 181.4999 beside 181.5, and its body was left out, #83); each corner taken as the box's
    constexpr float kEps = 0.01f;
    auto on = [](float a, float b) { return std::abs(a - b) <= kEps; };
    for (int v = 0; v < 4; v++) {
        if (!((on(xy[v][0], x0) || on(xy[v][0], x1)) && (on(xy[v][1], y0) || on(xy[v][1], y1)))) return;
        xy[v][0] = on(xy[v][0], x0) ? x0 : x1;
        xy[v][1] = on(xy[v][1], y0) ? y0 : y1;
    }
    if (x1 - x0 < 1.0f || y1 - y0 < 1.0f) return;
    // the corners at (x0,y0), (x1,y0), (x0,y1)
    int c00 = -1, c10 = -1, c01 = -1;
    for (int v = 0; v < 4; v++) {
        if (xy[v][0] == x0 && xy[v][1] == y0) c00 = v;
        if (xy[v][0] == x1 && xy[v][1] == y0) c10 = v;
        if (xy[v][0] == x0 && xy[v][1] == y1) c01 = v;
    }
    if (c00 < 0 || c10 < 0 || c01 < 0) return;
    for (int i = 0; i < 4; i++) {
        c.uvc[i][0] = c.uvc[i][1] = -1e30f;
        c.uvc[i][2] = c.uvc[i][3] = 1e30f;
        uint32_t set = s.tss[size_t(i)][kTssTexCoordIndex] & 3;   // pretransformed: stage i reads this set as given
        const VertexElement& te = a.elements[9 + set];
        if (!((a.regs >> (9 + set)) & 1) || te.buffer >= a.buffer_count || !a.buffers[te.buffer].src) continue;
        const auto& tb = a.buffers[te.buffer];
        if (!tb.stride || tb.bytes / tb.stride < 4) continue;
        float uv[4][2];
        for (int v = 0; v < 4; v++) std::memcpy(uv[v], tb.src + size_t(v) * tb.stride + te.offset, 8);
        float w = x1 - x0, h = y1 - y0;
        float dudx = (uv[c10][0] - uv[c00][0]) / w, dvdx = (uv[c10][1] - uv[c00][1]) / w;
        float dudy = (uv[c01][0] - uv[c00][0]) / h, dvdy = (uv[c01][1] - uv[c00][1]) / h;
        c.uvg[i][0] = dudx; c.uvg[i][1] = dudy; c.uvg[i][2] = dvdx; c.uvg[i][3] = dvdy;
        // the console samples the centres of the pixels inside: half a pixel in from each edge
        float u0 = 1e30f, u1 = -1e30f, v0 = 1e30f, v1 = -1e30f;
        for (int v = 0; v < 4; v++) {
            float cx = xy[v][0] == x0 ? 0.5f : -0.5f, cy = xy[v][1] == y0 ? 0.5f : -0.5f;
            float u = uv[v][0] + dudx * cx + dudy * cy, vv = uv[v][1] + dvdx * cx + dvdy * cy;
            u0 = std::min(u0, u); u1 = std::max(u1, u); v0 = std::min(v0, vv); v1 = std::max(v1, vv);
        }
        c.uvc[i][0] = u0; c.uvc[i][1] = v0; c.uvc[i][2] = u1; c.uvc[i][3] = v1;
    }
    c.qsnap[0] = 1.0f;
}

void VulkanBackend::VisibilityEnd(uint32_t report_va) {
    if (replay_) return;
    vis_on_ = false;
    vis_end_[slot_].push_back({vis_test_, report_va});
}

// The slot's frame is done: its queries' counts, and the reports of the tests that ended in it -- laid out as
// the GPU writes them (xemu's pgraph_write_zpass_pixel_cnt_report): a timestamp, the count, 0.
void VulkanBackend::VisResults(int slot) {
    TsRead(slot);
    if (!vis_q_[slot].empty()) {
        std::vector<uint64_t> r(vis_q_[slot].size());
        if (d_.vkGetQueryPoolResults(dev_, vis_pool_[slot], 0, uint32_t(r.size()), r.size() * 8, r.data(), 8,
                                     VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT) == VK_SUCCESS)
            for (size_t i = 0; i < r.size(); i++) vis_sum_[vis_q_[slot][i].test] += double(r[i]) / vis_q_[slot][i].div;
        vis_q_[slot].clear();
    }
    for (const auto& e : vis_end_[slot]) {
        auto it = vis_sum_.find(e.first);
        uint32_t count = it == vis_sum_.end() ? 0 : uint32_t(std::lround(it->second));
        if (it != vis_sum_.end()) vis_sum_.erase(it);
        // the title's thread reads the slot meanwhile (with the render thread, frames later than it ended the
        // test): the count and the end word first, the stamp that says the report is in last, in one store
        uint8_t* p = static_cast<uint8_t*>(HostPtr(e.second));
        uint64_t stamp = 0x0011223344556677ull;
        uint32_t done = 0;
        std::memcpy(p + 8, &count, 4);
        std::memcpy(p + 12, &done, 4);
        __atomic_store_n(reinterpret_cast<uint64_t*>(p), stamp, __ATOMIC_RELEASE);
        static const bool log = std::getenv("NGB_VIS_LOG") != nullptr;
        if (log) std::fprintf(stderr, "[VIS] test %u: %u pixels -> %08X\n", e.first, count, e.second);
    }
    vis_end_[slot].clear();
    if (vis_sum_.size() > 256) vis_sum_.clear();   // tests begun and never ended
}


// Recognize the complete current-frame chain before enlarging its final
// colour target. A shadow, simulation or unrelated 128x128 target keeps
// its original allocation. The classification persists through its clear.
void VulkanBackend::ClassifyGlowTarget(const State& s,const Assembled& a,uint32_t count) {
    glow_stage_=-1;
    if (GlowCorrected() || GlowOff()) {   // the game's own passes: each known by itself, none of them replaced
        glow_stage_=ContinuousGlowStage(s,a,count,false);
        if (glow_stage_==2) glow_final_={s.rt.data&0x7FFFFFFFu,frame_};
        return;
    }
    if (!ContinuousGlowEnabled() || ContinuousGlowStage(s,a,count)!=2) return;
    glow_targets_.insert(s.rt.data);
}

#include "glow_filter.h"

void VulkanBackend::EndRendering() {
    if (!rendering_) return;
    d_.vkCmdEndRendering(cmd_);
    rendering_ = false;
}

// The CPU's writes to the start of a target's memory, counted (nv2a_dirty_stamp): the GPU draws only into the
// images here, never into guest memory, so a change since the last pass into it is the game putting something
// else there -- a texture loaded where a target was, and that target left behind is stale (#81)
bool VulkanBackend::TargetStamp(const Target& t, uint64_t& stamp) {
    size_t len = std::min<size_t>(size_t(t.gw) * t.gh * 2, 64 << 10);
    return len && nv2a_dirty_stamp(HostPtr(t.addr | 0x80000000u), len, &stamp) != 0;
}

void VulkanBackend::BeginRendering(Target* rt, Target* ds) {
    // a colour and a depth target of different sizes cannot share a pass (one scaled, one not):
    // the depth goes without, as the title's picture is in the colour
    if (rt && ds && (rt->img.w != ds->img.w || rt->img.h != ds->img.h || rt->samples != ds->samples)) ds = nullptr;
    if (rendering_ && rt == bound_rt_ && ds == bound_ds_) return;
    EndRendering();
    if (rt && rt->ms_stale) {
        if (rt->drawn) FillMs(*rt);
        rt->ms_stale = false;
    }
    bound_rt_ = rt;
    bound_ds_ = ds;
    if (rt) Barrier(rt->img, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    if (ds) Barrier(ds->img, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
    if (rt && rt->samples > 1) Barrier(rt->ms, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    if (ds && ds->samples > 1) Barrier(ds->ms, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL);
    {   // The pass before, on the same targets in the same layout, got no barrier above (Barrier skips an
        // unchanged layout), and Vulkan orders attachment writes only within a pass: its depth and colour
        // writes against this pass's tests and blending need one. RADV keeps passes in order regardless;
        // AMD's Windows driver does not have to -- Ryu's shadow, drawn in a pass after another on its shadow
        // map, went missing for a few frames at a time there (#50).
        VkMemoryBarrier2 mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER_2};
        mb.srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT | VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT |
                          VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT;
        mb.srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        mb.dstStageMask = mb.srcStageMask;
        mb.dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT |
                           VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
                           VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        VkDependencyInfo di{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        di.memoryBarrierCount = 1;
        di.pMemoryBarriers = &mb;
        static const bool off = std::getenv("NGB_D3D_NO_PASS_BARRIER") != nullptr;   // to compare
        if (!off) d_.vkCmdPipelineBarrier2(cmd_, &di);
    }
    VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    VkRenderingAttachmentInfo da{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    if (rt) {
        ca.imageView = rt->img.view;
        ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = rt->drawn ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_CLEAR;
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        if (rt->samples > 1) {                       // drawn multisampled, resolved as the pass ends
            ca.imageView = rt->ms.view;
            ca.resolveMode = VK_RESOLVE_MODE_AVERAGE_BIT;
            ca.resolveImageView = rt->img.view;
            ca.resolveImageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        }
        rt->drawn = true;
        NativeDrawn(rt);
        rt->split_due = true;
        StampTarget(*rt);
    }
    if (ds) {
        da.imageView = ds->img.view;
        da.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        da.loadOp = ds->drawn ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_CLEAR;
        da.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        da.clearValue.depthStencil = {1.0f, 0};
        if (ds->samples > 1) {
            da.imageView = ds->ms.view;
            da.resolveMode = VK_RESOLVE_MODE_SAMPLE_ZERO_BIT;
            da.resolveImageView = ds->img.view;
            da.resolveImageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        }
        ds->drawn = true;
        NativeDrawn(ds);
        StampTarget(*ds);
    }
    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    const Image& any = rt ? rt->img : ds->img;
    ri.renderArea = {{0, 0}, {any.w, any.h}};
    ri.layerCount = 1;
    ri.colorAttachmentCount = rt ? 1 : 0;
    ri.pColorAttachments = rt ? &ca : nullptr;
    ri.pDepthAttachment = ds ? &da : nullptr;
    ri.pStencilAttachment = ds ? &da : nullptr;
    d_.vkCmdBeginRendering(cmd_, &ri);
    st_.passes++;
    rendering_ = true;
}

void VulkanBackend::Clear(const State& s, uint32_t count, const uint8_t* rects, uint32_t flags, uint32_t color,
                          float z, uint32_t stencil) {
    if (!pk_given_) CapturePeek(s, pk_);
    if (ContinuousGlowEnabled() && (flags & kClearTarget)) InvalidateContinuousGlow(s.rt.data);
    Target* rt = (flags & kClearTarget) ? EnsureTarget(s.rt, false) : nullptr;
    Target* ds = (flags & (kClearZ | kClearStencil)) ? EnsureTarget(s.zs, true) : nullptr;
    if (!rt && !ds) return;
    // the targets as the draws would bind them, so the clear lands in the same pass
    Target* brt = EnsureTarget(s.rt, false);
    Target* bds = s.zs.header ? EnsureTarget(s.zs, true) : nullptr;
    if (!brt && !bds) return;
    BeginRendering(brt, bds);
    const Image& any = brt ? brt->img : bds->img;
    uint32_t gw = brt ? brt->gw : bds->gw, gh = brt ? brt->gh : bds->gh;
    float sx = float(any.w) / gw, sy = float(any.h) / gh;
    std::vector<VkClearRect> rs;
    auto add = [&](int x0, int y0, int x1, int y1) {
        x0 = std::clamp(int(x0 * sx), 0, int(any.w));
        y0 = std::clamp(int(y0 * sy), 0, int(any.h));
        x1 = std::clamp(int(x1 * sx), 0, int(any.w));
        y1 = std::clamp(int(y1 * sy), 0, int(any.h));
        if (x1 > x0 && y1 > y0) rs.push_back({{{x0, y0}, {uint32_t(x1 - x0), uint32_t(y1 - y0)}}, 0, 1});
    };
    if (count && rects) {
        for (uint32_t i = 0; i < count; i++) {
            int32_t r[4];
            std::memcpy(r, rects + i * 16, 16);
            add(r[0], r[1], r[2], r[3]);
        }
    } else {
        const auto& v = s.viewport;
        add(int(v.x), int(v.y), int(v.x + v.w), int(v.y + v.h));
    }
    if (rs.empty()) return;
    VkClearAttachment at[2];
    uint32_t n = 0;
    if (rt && rt == brt) {
        at[n] = {VK_IMAGE_ASPECT_COLOR_BIT, 0, {}};
        Color(color, at[n].clearValue.color.float32);
        n++;
    }
    // only when the pass has it: a depth target of another size than the colour one is left out of the pass
    // (BeginRendering), and clearing a depth aspect the pass has no attachment for is invalid (the water's
    // 256x256 screen copy is cleared with the game's 720x480 depth buffer set, #234 #235)
    if (ds && ds == bds && ds == bound_ds_) {
        VkImageAspectFlags a = ((flags & kClearZ) ? VK_IMAGE_ASPECT_DEPTH_BIT : 0) |
                               ((flags & kClearStencil) ? VK_IMAGE_ASPECT_STENCIL_BIT : 0);
        at[n] = {a, 0, {}};
        at[n].clearValue.depthStencil = {std::clamp(z, 0.0f, 1.0f), stencil & 0xFF};
        n++;
    }
    if (trace_)
        std::fprintf(trace_, "%u clear rt %08X flags %X color %08X rects %u n %u\n", presents_, s.rt.data, flags, color, count, n);
    if (n) d_.vkCmdClearAttachments(cmd_, n, at, uint32_t(rs.size()), rs.data());
}

// D3DLIGHT8 as floats: Type, Diffuse[4], Specular[4], Ambient[4], Position[3], Direction[3], Range,
// Falloff, Attenuation0 to 2, Theta, Phi; to view space for the fixed function shader
void LightToView(const std::array<uint32_t, 26>& l, const float* vm, float (&o)[7][4]) {
    float f[26];
    std::memcpy(f, l.data(), sizeof(f));
    for (int j = 0; j < 4; j++) {
        o[0][j] = f[1 + j];
        o[1][j] = f[5 + j];
        o[2][j] = f[9 + j];
    }
    const float* pos = f + 13;
    const float* dir = f + 16;
    for (int j = 0; j < 3; j++) {
        o[3][j] = pos[0] * vm[j] + pos[1] * vm[4 + j] + pos[2] * vm[8 + j] + vm[12 + j];
        o[4][j] = dir[0] * vm[j] + dir[1] * vm[4 + j] + dir[2] * vm[8 + j];
    }
    o[3][3] = f[19];
    o[4][3] = f[20];
    o[5][0] = f[21];
    o[5][1] = f[22];
    o[5][2] = f[23];
    o[6][0] = std::cos(f[24] * 0.5f);
    o[6][1] = std::cos(f[25] * 0.5f);
}

void InverseTranspose3x3(const float* wv, float* n) {
    float det = wv[0] * (wv[5] * wv[10] - wv[6] * wv[9]) - wv[1] * (wv[4] * wv[10] - wv[6] * wv[8]) +
                wv[2] * (wv[4] * wv[9] - wv[5] * wv[8]);
    float id = det != 0 ? 1.0f / det : 0.0f;
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++) {
            int r1 = (r + 1) % 3, r2 = (r + 2) % 3, c1 = (c + 1) % 3, c2 = (c + 2) % 3;
            n[r * 4 + c] = (wv[r1 * 4 + c1] * wv[r2 * 4 + c2] - wv[r1 * 4 + c2] * wv[r2 * 4 + c1]) * id;
        }
}

void MatMul(const float* x, const float* y, float* o) {
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++)
            o[r * 4 + c] = x[r * 4] * y[c] + x[r * 4 + 1] * y[4 + c] + x[r * 4 + 2] * y[8 + c] + x[r * 4 + 3] * y[12 + c];
}
void Transpose(const float* m, float* o) {
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 4; c++) o[c * 4 + r] = m[r * 4 + c];
}

#include "spark_aspect.h"

void VulkanBackend::CapturePeek(const State& s, Peek& p) {
    if (towers_frame_ != peek_frames_) {   // the chunk table once a frame (it changes as an area loads)
        towers_frame_ = peek_frames_;
        TowersRange(towers_lo_, towers_hi_);
    }
    p.draw_node = g_draw_node;
    p.chunk_slot = int32_t(DrawChunkSlot());
    uint32_t vb = s.streams[0].vb;
    p.towers = vb && vb >= towers_lo_ && vb < towers_hi_;
    p.stretched = uint8_t(ngb_2d_stretched());
    p.screen = uint8_t(ngb_2d_screen_flags());
    p.hud_shape = ngb_hud_shape();
    ngb_menu_box(&p.menu_kx, &p.menu_ky);
}

void VulkanBackend::CaptureQuick(QuickPeek& q) {
    peek_frames_++;
    q.fps = nv2a_present_show_fps();
    q.fps_px.clear();
    if (q.fps) {
        static unsigned serial;   // (the title's thread: one recording at a time)
        static std::vector<uint32_t> px(size_t(kFpsWidth) * kFpsHeight);
        int w, h;
        if (ngb_fps_picture(px.data(), px.size(), &w, &h, &serial)) {   // into the corner of a clear picture
            q.fps_px.assign(px.size(), 0);
            q.fps_lettered = w > 0;
            for (int y = 0; y < h && y < kFpsHeight; y++)
                std::memcpy(&q.fps_px[size_t(y) * kFpsWidth], &px[size_t(y) * w], sizeof(uint32_t) * std::min(w, kFpsWidth));
        }
    }
    q.version = ngb_version_shown();
    q.version_px.clear();
    if (q.version) {
        static unsigned serial;
        static std::vector<uint32_t> px(size_t(kFpsWidth) * kFpsHeight);
        int w, h;
        if (ngb_version_picture(px.data(), px.size(), &w, &h, &serial)) {
            q.version_px.assign(px.size(), 0);
            q.version_w = std::min(w, kFpsWidth);
            q.version_h = std::min(h, kFpsHeight);
            for (int y = 0; y < q.version_h; y++)
                std::memcpy(&q.version_px[size_t(y) * kFpsWidth], &px[size_t(y) * w], sizeof(uint32_t) * q.version_w);
        }
    }
    q.crosshair = uint8_t(ngb_bow_aiming());
    q.crosshair_k = q.crosshair ? ngb_fov_screen_scale() : 1.0f;
    q.crosshair_px.clear();
    static bool crosshair_made;   // (the title's thread: made once, the game's files read)
    if (q.crosshair && !crosshair_made) {
        q.crosshair_px.resize(size_t(kCrosshairSize) * kCrosshairSize);
        crosshair_made = ngb_crosshair_picture(q.crosshair_px.data(), kCrosshairSize) != 0;
        if (!crosshair_made) q.crosshair_px.clear();
    }
    q.percent = ngb_pc_setting(20);
    q.blur = q.shift = 0;
    q.held = false;
    q.layer.clear();
    // (asked first: the layer made and cleared every frame while closed, 480 KB, was 2% of the title's thread on
    // a phone; asked with the setting Off too: that is where it drops a fade left going, or turned on again the menu
    // played the rest of it)
    if (!ngb_quick_layer(nullptr) || !q.percent) return;
    q.layer.resize(size_t(NGB_QUICK_WIDTH) * NGB_QUICK_HEIGHT);
    if (!ngb_quick_layer(q.layer.data())) {   // (its input steps here, once a frame)
        q.layer.clear();
        return;
    }
    int held = 0;
    ngb_quick_motion(&q.shift, &q.blur, &held);
    q.held = held != 0;
}

void VulkanBackend::Draw(const State& s, uint32_t prim, uint32_t start, uint32_t count, const uint8_t* indices) {
    if (!pk_given_) CapturePeek(s, pk_);
    st_.draws++;
    if (!Assemble(s, prim, start, count, indices, asm_)) { st_.noasm++; return; }
    ClassifyGlowTarget(s,asm_,count);
    Target* rt = EnsureTarget(s.rt, false);
    Target* ds = s.zs.header && s.rs[kRsZEnable] | s.rs[kRsStencilEnable] ? EnsureTarget(s.zs, true) : nullptr;
    if (rt && ds && (rt->img.w != ds->img.w || rt->img.h != ds->img.h || rt->samples != ds->samples))
        ds = nullptr;                                  // as BeginRendering has it
    if (!rt && !ds) { st_.notarget++; return; }
    if (ContinuousGlowEnabled()) InvalidateContinuousGlow(s.rt.data);
    SparkEndpoint spark_ends[2]{};
    SparkQuadVertex spark_vertices[6]{};
    Assembled spark_assembled;
    bool spark_quad=false;
    if (rt && rt->gw>=640 && rt->gh>=448 && SparkFixEnabled() && SparkAspect()>16.0/9.0 &&
        SparkEndpoints(s,prim,count,asm_,spark_ends)) {
        // Match the original hardware line-width clamp at this actual target scale.
        float scale=float(rt->img.w)/float(rt->gw);
        float width=wide_lines_?std::clamp(Bits(s.rs[kRsLineWidth])*scale*SparkWidth(),1.0f,line_max_)/scale:1.0f/scale;
        spark_quad=ExpandSpark(s,spark_ends,float(SparkAspect()/(16.0/9.0)),width,spark_vertices,spark_assembled);
    }
    Assembled& a=spark_quad?spark_assembled:asm_;
    rt_draws_[s.rt.data]++;

    // vertex shader: the title's program, or fixed function for its declaration
    bool prog = (s.vs_handle & 1) && s.vs && !s.vs->program.empty();
    bool quad = count <= kQuadVertices && !s.rs[kRsZEnable];
    FixedKey fk;
    if (!prog) fk = MakeFixedKey(s);
    uint64_t vkey;
    if (prog) {
        if (!s.vs->hash) s.vs->hash = Hash(s.vs->program.data(), s.vs->program.size() * 4) | 1;
        vkey = Hash(&a.decode, 8, s.vs->hash ^ a.regs);
    } else {
        vkey = Hash(&a.decode, 8, Hash(&s.vs_handle, 4, a.regs | 0x10000));
        if (a.pretransformed) vkey ^= 0x5A5A;
        vkey = Hash(&fk, sizeof(fk), vkey);
    }
    if (quad) vkey ^= 0xC3C30000;
    // a point list: the shader says each point's size (PointHlsl), and a sprite's pixel shader makes its
    // coordinates (SpriteHlsl); made as drawn, not kept in the cache, whose recipes make the plain ones
    bool points = a.topology == Topology::Points;
    bool sprite = points && s.rs[kRsPointSpriteEnable];
    if (points) vkey ^= 0x9D7E0000;
    if (spark_quad) vkey ^= 0x53A4B197E42D061Bull;
    static const bool spritelog = std::getenv("NGB_D3D_SPRITELOG") != nullptr;
    if (sprite && spritelog) {   // NGB_D3D_SPRITELOG: each point sprite setup once, every stage (#51)
        static std::set<uint64_t> told;
        uint64_t k = uint64_t(s.textures[0]) << 32 ^ s.textures[3] ^ uint64_t(s.tss[0][kTssColorOp]) << 8;
        if (told.size() < 24 && told.insert(k).second) {
            std::fprintf(stderr, "[D3D] point sprites:");
            for (int st = 0; st < 4; st++) {
                TextureDesc td;
                bool h = s.textures[st] && Describe(s.textures[st], td);
                std::fprintf(stderr, " stage %d tex %08X @%08X fmt %X %ux%u levels %u op %u/%u lodbias %08X maxmip %u texcoord %X;", st,
                             s.textures[st], h ? td.data : 0, h ? td.format : 0, h ? td.width : 0, h ? td.height : 0,
                             h ? td.levels : 0, s.tss[st][kTssColorOp], s.tss[st][kTssAlphaOp], s.tss[st][kTssMipLodBias],
                             s.tss[st][kTssMaxMipLevel], s.tss[st][kTssTexCoordIndex]);
            }
            std::fprintf(stderr, " size %g min %g max %g\n", Bits(s.rs[kRsPointSize]), Bits(s.rs[kRsPointSizeMin]),
                         Bits(s.rs[kRsPointSizeMax]));
        }
    }
    bool vnew;
    {
        std::lock_guard<std::recursive_mutex> g(cache_mu_);
        vnew = !modules_.count(vkey);
    }
    if (vnew && !points && !spark_quad) {   // how it is made, for the cache (ShaderCache)
        std::vector<uint8_t> r;
        if (prog) {
            CurrentVertexProgramRecipe(s.vs->program, a.regs, a.decode, quad, r);
            CacheRecord('V', vkey, r.data(), r.size());
        } else {
            uint8_t b[2 + 1 + 8 + sizeof(FixedKey)];
            std::memcpy(b, &a.regs, 2);
            b[2] = uint8_t(a.pretransformed);
            std::memcpy(b + 3, &a.decode, 8);
            std::memcpy(b + 11, &fk, sizeof(fk));
            CacheRecord('F', vkey, b, sizeof(b));
        }
    }
    async_now_ = async_;
    VkShaderModule vmod = Module(vkey, [&] {
        std::string src = prog ? VertexProgramHlsl(s.vs->program, a.regs, a.decode)
                               : FixedVertexHlsl(a.regs, a.pretransformed, a.decode, fk);
        if (spark_quad) src = SparkStrokeHlsl(std::move(src));
        // the quad step for a screen quad -- and for every pretransformed fixed-function draw, as the shader cache
        // rebuilds those (its record has no quad flag; the step does nothing unless QuadSnap turns it on)
        if (quad || (!prog && a.pretransformed)) src = QuadHlsl(std::move(src));
        if (points) src = PointHlsl(std::move(src), prog ? 0 : a.pretransformed ? 2 : 1);
        static const char* dump = std::getenv("NGB_D3D_SHADERDUMP");
        if (dump) {
            char path[512];
            std::snprintf(path, sizeof(path), "%s/vs_%016llx.hlsl", dump, (unsigned long long)vkey);
            if (FILE* f = std::fopen(path, "w")) { std::fputs(src.c_str(), f); std::fclose(f); }
        }
        return src;
    }, true);

    // textures, then the pixel shader made for them
    TexInfo info[4];
    VkImageView views[4];
    bool from_target[4];
    draw_rt_ = rt;
    for (int i = 0; i < 4; i++) views[i] = BindTexture(s, i, info[i], from_target[i]);
    draw_rt_ = nullptr;
    if (glow_stage_==1 && GlowCorrected() && views[0]) {
        // Corrected glow: the game's first blur reads its bright pass (256x256, drawn at the render scale) through four
        // taps 2 and 6 console texels apart. Above 1x those land on single fine pixels, a sparse sample of the picture
        // that flickers as the camera moves and leaves the glow patchy. They read it averaged to the console's size
        // instead: the same taps over what the console's 256x256 would hold.
        TextureDesc d{};
        Describe(s.textures[0],d);
        auto source=FindRead(uint64_t(d.data&0x7FFFFFFFu)<<1);
        static const float none[4]={};
        bool was=async_now_;
        async_now_=false;   // made at once: left to the compiler thread, the blur read the sparse picture meanwhile
        bool averaged=source!=targets_.end() && source->second.img.w>256 &&
            ContinuousGlowPass(source->second.img,glow_avg_,256,256,3,none);
        async_now_=was;
        if (averaged) {
            for (int i=0;i<4;i++) views[i]=glow_avg_.view;
            static int told;
            if (told++<2)
                std::fprintf(stderr,"[GLOW] Corrected: the bright pass %ux%u averaged to 256x256 for the blur into %ux%u\n",
                             source->second.img.w,source->second.img.h,rt?rt->img.w:0,rt?rt->img.h:0);
        }
    }
    {   // A display-sized target read as a texture (the back buffer into the water's 256x256 screen copy, which the
        // sword's trail and the hit rings read too): what drew into it ends a command buffer first, the rest in
        // another (SplitCommands). NGB_D3D_SPLIT=0: one command buffer a frame, as before.
        static const bool split = [] { const char* e = std::getenv("NGB_D3D_SPLIT"); return !(e && !std::strcmp(e, "0")); }();
        for (int j = 0; j < 4 && split; j++) {
            TextureDesc dj;
            if (!from_target[j] || !s.textures[size_t(j)] || !Describe(s.textures[size_t(j)], dj)) continue;
            auto tj = FindRead(uint64_t(dj.data & 0x7FFFFFFFu) << 1);
            if (tj != targets_.end() && tj->second.gw >= 640 && &tj->second != rt && tj->second.split_due) {
                SplitCommands();
                for (auto& t : targets_) t.second.split_due = false;   // all drawn so far is in the ended buffer
                break;
            }
        }
    }
    // A picture drawn at the render scale shrunk into a target at a smaller one -- the glow's chain: its 256x128 at
    // the render scale into its 128x128 at 1x -- was read once per pixel, a few texels of the many under it: above
    // 1x bright spots came and went as the camera moved (#213). Such a read now averages the texels under the pixel
    // (spreadtap: as many taps per axis as the one scale is to the other, at most 8), as the console's sizes would
    // have it; akirahayabusa's ngb-pc-native-port averages its glow chain the same way. NGB_D3D_NO_WIDE=1: one read.
    float wide[4][4] = {};
    {
        static const bool no_wide = std::getenv("NGB_D3D_NO_WIDE") != nullptr;
        float dst = rt && rt->gw ? float(rt->img.w) / float(rt->gw) : 1.0f;
        for (int i = 0; i < 4 && !no_wide; i++) {
            TextureDesc d;
            if (!from_target[i] || info[i].shadow || info[i].kind != kTex2D || !s.textures[size_t(i)] ||
                !Describe(s.textures[size_t(i)], d))
                continue;
            auto tit = FindRead(uint64_t(d.data & 0x7FFFFFFFu) << 1);
            if (tit == targets_.end() || !tit->second.gw || &tit->second == rt)
                continue;
            const Target& src = tit->second;
            float ratio = float(src.img.w) / float(src.gw) / dst;
            if (ratio < 1.75f || !rt || src.gw <= rt->gw)
                continue;   // (a shrink only: the glow drawn back over the screen, from its smaller target, is not)
            float n = std::min(8.0f, std::round(ratio));
            info[i].flags |= kTexWide;
            wide[i][0] = 1.0f / float(src.img.w);
            wide[i][1] = 1.0f / float(src.img.h);
            wide[i][2] = n;
            static int told;
            if (told++ < 4)
                std::fprintf(stderr, "[D3D] %ux%u at %.0fx read into %ux%u at %.0fx: %.0fx%.0f taps\n", src.gw, src.gh,
                             float(src.img.w) / float(src.gw), rt ? rt->gw : 0, rt ? rt->gh : 0, dst, n, n);
        }
    }
    for (int i = 0; i < 4 && quad; i++)   // a screen quad's linearly filtered textures (QuadSnap's alpha weighting)
        if (info[i].kind == kTex2D && !info[i].shadow && (s.tss[size_t(i)][kTssMagFilter] >= 2 || aniso_level_ > 0))
            info[i].flags |= kTexLinear;
    static const bool bumplog = std::getenv("NGB_D3D_BUMPLOG") != nullptr;
    if ((info[0].flags & kTexSigned) && bumplog) {   // the water's stage 0 sampling (#16)
        static int n;
        if (n < 40) {   // where each stage's texture comes from (#234 #235)
            std::string w;
            for (int j = 0; j < 4; j++) {
                TextureDesc dj;
                if (!s.textures[size_t(j)] || !Describe(s.textures[size_t(j)], dj)) { w += " -"; continue; }
                char b[160];
                auto tj = FindRead(uint64_t(dj.data & 0x7FFFFFFFu) << 1);
                std::snprintf(b, sizeof(b), " t%d@%08X fmt %X %ux%u%s%s", j, dj.data, dj.format, dj.width, dj.height,
                              from_target[j] ? " TARGET" : "", tj != targets_.end() && &tj->second == rt ? "(=rt,copy)" : "");
                w += b;
            }
            std::fprintf(stderr, "[D3D] bump draw: rt @%08X %ux%u modes %05X:%s\n", rt ? rt->addr : 0, rt ? rt->gw : 0,
                         rt ? rt->gh : 0, s.rs[kRsPsTextureModes], w.c_str());
        }
        if (n++ < 6) {
            const auto& t = s.tss[0];
            std::fprintf(stderr, "[D3D] water stage 0: mag %u min %u mip %u maxmip %u lodbias %08X addr %u %u\n", t[kTssMagFilter],
                         t[kTssMinFilter], t[kTssMipFilter], t[kTssMaxMipLevel], t[kTssMipLodBias], t[kTssAddressU], t[kTssAddressV]);
        }
    }
    if (bumpcheck_ && (info[0].flags & kTexSigned) && bump_key_) {   // the water's ripple map, as the shader is about to read it
        auto bit = textures_.find(bump_key_);
        if (bit != textures_.end()) {
            if (bit->second.img.view != views[0])
                std::fprintf(stderr, "[D3D] water draw: tex0 is not the bump map last bound\n");
            BumpCheck(bit->second, "at the water draw");
        }
    }
    static bool noshadow = std::getenv("NGB_D3D_NOSHADOW") != nullptr;   // debugging: no shadow-map passes
    if (noshadow && (info[0].shadow || info[1].shadow || info[2].shadow || info[3].shadow)) return;
    PixelKey pk = MakePixelKey(s, info);
    pk.quad = quad;
    // The heat haze over lava -- fixed-function sprites blended by their alpha, reading a 512x256 copy of the
    // screen on stage 0 at projected coordinates, clamped -- reads a little past the copy's right edge; clamped there,
    // the last column ran down the right of the screen as a streaky band, the console's too (#55). Near the copy's
    // edges the haze's move toward the edge fades out (the shader, TexFetch's caller): it is drawn up to the edge,
    // less moved, and never reads past the picture (left out there instead, as akirahayabusa's ngb-pc-native-port
    // does, the strip had no haze; mirrored, it showed the picture's mirror). The draws are found as his are:
    // fixed-function stages reading a colour target at projected, clamped coordinates. NGB_D3D_HAZE_CLAMP=1: as the
    // console.
    static const bool haze_clamp = std::getenv("NGB_D3D_HAZE_CLAMP") != nullptr;
    if (!haze_clamp && !pk.programmable && SimpleState(s, kMBlendEnable) && SimpleState(s, kMSrcBlend) == 0x302 &&
        SimpleState(s, kMDestBlend) == 0x303)
        for (int i = 0; i < 4; i++)
            if (from_target[i] && !info[i].shadow && info[i].kind == kTex2D && ((pk.proj >> i) & 1) &&
                s.tss[size_t(i)][kTssAddressU] == 3 && s.tss[size_t(i)][kTssAddressV] == 3) {
                pk.alphakill |= 1u << (4 + i);
                static bool told;
                if (!told) { told = true; std::fprintf(stderr, "[D3D] heat haze: its move faded out at the picture's edges\n"); }
            }
    if (sprite && !pk.programmable) {   // stage 3 alone, whatever the stages before it hold (PixelHlsl)
        const auto& t = s.tss[3];
        uint32_t v[9] = {t[kTssColorOp], t[kTssColorArg1], t[kTssColorArg2], t[kTssColorArg0], t[kTssAlphaOp],
                         t[kTssAlphaArg1], t[kTssAlphaArg2], t[kTssAlphaArg0], t[kTssResultArg]};
        std::memset(pk.ff, 0, sizeof(pk.ff));
        std::memcpy(pk.ff[3], v, sizeof(v));
        pk.alphakill &= 8;
        pk.sprite = 1;
    }
    uint64_t pkey = Hash(&pk, sizeof(pk)) ^ 0x9E3779B97F4A7C15ull;
    if (IdView()) pkey ^= 0x1D1D1D1D1D1D1D1Dull * uint64_t(IdViewMode());   // other shaders: other modules in the cache
    if (sprite) pkey ^= 0x51D5;
    // debugging: NGB_D3D_PSDEBUG=flat (solid red) | tex (stage 0's texture) | uv | diffuse
    static const char* psdbg = std::getenv("NGB_D3D_PSDEBUG");
    static int flat = psdbg && !std::strcmp(psdbg, "flat");
    if (psdbg) pkey = Hash(psdbg, std::strlen(psdbg), pkey);
    if (!psdbg && !sprite) {
        bool pnew;
        {
            std::lock_guard<std::recursive_mutex> g(cache_mu_);
            pnew = !modules_.count(pkey);
        }
        if (pnew) CacheRecord('P', pkey, &pk, sizeof(pk));
    }
    VkShaderModule pmod = Module(pkey, [&] {
        std::string src = PixelHlsl(pk);
        if (sprite) src = SpriteHlsl(std::move(src));
        // NGB_D3D_PSDEBUG=bump | duv | copy: the water's draws only (a bump map in stage 0 displacing stage
        // 2's texture, #16): the ripple texture's raw bytes as sampled (u red, v green: two-tone, as small
        // signed values look unsigned), the displacement decoded from it (grey = none), or stage 2's
        // texture undisplaced (the copy of the screen the water refracts)
        bool water_dbg = psdbg && (!std::strcmp(psdbg, "bump") || !std::strcmp(psdbg, "duv") || !std::strcmp(psdbg, "copy") ||
                                   !std::strcmp(psdbg, "lod") || !std::strcmp(psdbg, "texel"));
        bool water_draw = (pk.tex[0].flags & kTexSigned) && pk.tex[2].kind;
        // NGB_D3D_PSDEBUG=spr: point sprites only, their texture coordinates as red and green (#51)
        bool spr_dbg = psdbg && !std::strcmp(psdbg, "spr");
        // NGB_D3D_PSDEBUG=sprtex: point sprites only, stage 3's texture (the sprite's picture) at its top level
        bool sprtex_dbg = psdbg && !std::strcmp(psdbg, "sprtex");
        if (spr_dbg && sprite) {
            size_t at = src.find("float4 main(");
            src = src.substr(0, at) + "float4 main(VOut i) : SV_Target { float2 s = (i.pos.xy - i.ptc.xy) / i.ptc.z + 0.5; "
                  "return float4(saturate(s), s.x < 0 || s.y < 0 || s.x > 1 || s.y > 1 ? 1 : 0, 1); }\n";
        } else if (sprtex_dbg && sprite) {
            size_t at = src.find("float4 main(");
            src = src.substr(0, at) + "float4 main(VOut i) : SV_Target { float2 s = (i.pos.xy - i.ptc.xy) / i.ptc.z + 0.5; "
                  "float4 t = tex3.SampleLevel(smp3, s, 0); return float4(t.rgb * t.a, 1); }\n";
        } else if (psdbg && !spr_dbg && !sprtex_dbg && (!water_dbg || water_draw)) {
            size_t at = src.find("float4 main(");
            std::string body = flat ? "return float4(1, 0, 0, 1);"
                : !std::strcmp(psdbg, "bump") ? "float4 t0 = tex0.Sample(smp0, i.tc0.xy / i.tc0.w); return float4(t0.b, t0.g, 0, 1);"
                : !std::strcmp(psdbg, "duv") ? "float2 d = bumpduv0(i.tc0.xy / i.tc0.w); return float4(d * 0.5 + 0.5, 0, 1);"
                : !std::strcmp(psdbg, "copy") ? "return float4(tex2.Sample(smp2, i.tc2.xy + texsize[2].zw).rgb, 1);"
                // the ripple texture as the GPU reports it: its level of detail here / 4 red, levels / 4 green,
                // width / 256 blue (on AMD: green 0.75, blue 0.5) -- and its texels one by one, decoded at the
                // top level without filtering, 8 times as strong (grey none) (#16)
                : !std::strcmp(psdbg, "lod") ? "uint w, h, n; tex0.GetDimensions(0, w, h, n);"
                                               " float l = tex0.CalculateLevelOfDetail(smp0, i.tc0.xy / i.tc0.w);"
                                               " return float4(saturate(l / 4), n / 4.0, w / 256.0, 1);"
                : !std::strcmp(psdbg, "texel") ? "uint w, h, n; tex0.GetDimensions(0, w, h, n); int2 dim = int2(w, h);"
                                                 " int2 p = int2(floor(frac(i.tc0.xy / i.tc0.w) * float2(dim)));"
                                                 " float2 d = bumptexel0(p, dim, 0); return float4(d * 8 + 0.5, 0.5, 1);"
                : !std::strcmp(psdbg, "tex") ? "return float4(tex0.Sample(smp0, i.tc0.xy).rgb, 1);"
                : !std::strcmp(psdbg, "uv") ? "return float4(frac(i.tc0.xy), 0, 1);"
                : !std::strcmp(psdbg, "shadow") ? (pk.tex[0].shadow
                    ? "float2 uv = (i.tc0.xy / i.tc0.w) / texsize[0].xy + texsize[0].zw;"
                      " float t = shadow0(uv, i.tc0.z / i.tc0.w, 1, i.pos.xy, texsize[0].xy).x;"
                      " return float4(i.d0.rgb * t, 1);"
                    : "return float4(i.d0.rgb, 1);")
                : "return float4(i.d0.rgb, 1);";
            src = src.substr(0, at) + "float4 main(VOut i) : SV_Target { " + body + " }\n";
        }
        static const char* dump = std::getenv("NGB_D3D_SHADERDUMP");
        if (dump) {
            char path[512];
            std::snprintf(path, sizeof(path), "%s/ps_%016llx.hlsl", dump, (unsigned long long)pkey);
            if (FILE* f = std::fopen(path, "w")) { std::fputs(src.c_str(), f); std::fclose(f); }
        }
        return src;
    }, false);

    // the pipeline
    PipeKey k;
    int32_t pull_steps = 0;   // the map pieces' pull: depth steps and slope added to the game's own bias
    float pull_slope = 0.0f;
    float eye_pull = 0.0f;   // light added over what is drawn: nearer the eye by this share of its distance (below)
    std::memset(&k, 0, sizeof(k));
    k.vs = vkey;
    k.ps = pkey;
    k.regs = a.regs;
    for (int r = 0; r < 16; r++)
        if ((a.regs >> r) & 1) {
            const VertexElement& e = a.elements[size_t(r)];
            k.elements[r] = e.format | uint32_t(e.buffer) << 8 | uint32_t(e.offset) << 16;
        }
    for (uint32_t b = 0; b < a.buffer_count; b++) k.strides[b] = a.buffers[b].stride;
    k.topo = uint32_t(a.topology);
    k.strip = a.strip;
    k.blend = SimpleState(s, kMBlendEnable) != 0;
    if (k.blend) {
        k.src = SimpleState(s, kMSrcBlend);
        k.dst = SimpleState(s, kMDestBlend);
        k.op = SimpleState(s, kMBlendOp);
    }
    uint32_t cw = SimpleState(s, kMColorWriteEnable);
    k.wmask = ((cw >> 16) & 1) | ((cw >> 8) & 1) << 1 | (cw & 1) << 2 | ((cw >> 24) & 1) << 3;
    k.has_rt = rt != nullptr;
    k.has_ds = ds != nullptr;
    k.samples = rt ? rt->samples : ds ? ds->samples : 1;
    if (ds) {
        k.zen = s.rs[kRsZEnable] != 0;
        if (k.zen) {
            k.zwrite = SimpleState(s, kMZWriteEnable) != 0;
            k.zfunc = SimpleState(s, kMZFunc);
        }
        k.sten = s.rs[kRsStencilEnable] != 0;
        if (k.sten) {
            k.sfunc = SimpleState(s, kMStencilFunc);
            k.smask = SimpleState(s, kMStencilMask) & 0xFF;
            k.swmask = SimpleState(s, kMStencilWriteMask) & 0xFF;
            k.sfail = s.rs[kRsStencilFail];
            k.szfail = SimpleState(s, kMStencilZFail);
            k.spass = SimpleState(s, kMStencilPass);
        }
        if (a.topology == Topology::Triangles && SimpleState(s, kMSolidOffsetEnable)) {
            k.zbias = int32_t(std::lround(Bits(SimpleState(s, kMDepthOffset)) * 16777215.0f / s.zscale));
            // The slope part is in the console's pixels: depth changes per pixel as the triangle is drawn, at the
            // render scale a fraction of what it is per console pixel, so the bias at it the same fraction -- the
            // lava light laid over the cave walls (blended, depth test LEQUAL) fell back onto the walls above 1x and
            // fought them in a flicker of specks (#213). At the target's scale, as the pull below.
            const Target* zt = rt ? rt : ds;   // (a depth-only pass: its depth target's scale)
            float zs = zt ? float(zt->img.w) / float(std::max<uint32_t>(zt->gw, 1)) : 1.0f;
            k.zslope = Bits(SimpleState(s, kMSlopeScale)) * std::max(zs, 1.0f);
            // Light added over what is drawn (blended ONE, ADD, no depth written: the lava light on the cave walls, the
            // ice's glow): the lava light is the walls' own triangles once more, from a second copy of their vertices a
            // few float steps off the first (by the Magma Lake a steady 0.000017 along one axis), so on the walls facing
            // one way it lies that far behind them. The game's offset covers it by the depth slope, which is nothing on
            // a wall square to the view (specks stayed there at any multiple of it, #213) and reaches far on one seen
            // edge-on: at three times, as it was drawn here, the light of a wall's hidden part came through the floor in
            // front of it, a red band along the wall's foot and round the block on the ledge, wide at high render scales
            // (#340). So the slope part is left out for it and the layer is drawn nearer the eye by 1/512 of its
            // distance instead (more far from the map's origin, below; the matrices further down): that moves its
            // surface along its own normal, by that share of its plane's distance from the eye, on a wall at any angle.
            // The terrain's own shadows laid over it (source alpha over the rest) and Ryu's shadow (with #106's pull of
            // its own) keep the game's offset, and what writes depth (shadow casters): at three times they reached
            // through Ryu and the edges of rock in front of them (#334).
            // NGB_D3D_LIGHT_PULL=<share>: another smallest share of the distance (0 to 0.05, else 1/512); 0: the slope
            // part again, and always for the added light of a vertex program, another projection or depth test, or past
            // the 1/20 cap: three times the game's (NGB_D3D_ZSLOPE_X=<n>: n times, 1 as the game sets it; within 1..8)
            static const float zslope_x = [] {
                const char* e = std::getenv("NGB_D3D_ZSLOPE_X");
                float x = e ? float(std::atof(e)) : 3.0f;
                return x >= 1.0f && x <= 8.0f ? x : (e ? 1.0f : 3.0f);
            }();
            static const float light_pull = [] {
                const char* e = std::getenv("NGB_D3D_LIGHT_PULL");
                char* end = nullptr;
                float x = e ? std::strtof(e, &end) : 1.0f / 512;
                return e && end != e && x >= 0.0f && x <= 0.05f ? x : 1.0f / 512;
            }();
            if (!k.zwrite && k.blend && k.dst == 1 && k.op == 0x8006) {
                // (a perspective projection and a test that passes nearer: LESS or LEQUAL. The pull in clip space is
                // kept at least four float steps at the distance of the object's origin from the eye, which for the
                // map's pieces, placed by no matrix, is how large the coordinates summed into a vertex's depth are:
                // the share grows with it past some 400 (with the game's near plane at 0.1), up to 1/20 at about
                // 11000, beyond which the slope part is used again. Less would be lost in the sum's rounding)
                const auto& proj = s.transforms[3];
                const auto& w = s.transforms[256];
                const auto& vw = s.transforms[2];
                float ox = w[12] * vw[0] + w[13] * vw[4] + w[14] * vw[8] + w[15] * vw[12];
                float oy = w[12] * vw[1] + w[13] * vw[5] + w[14] * vw[9] + w[15] * vw[13];
                float oz = w[12] * vw[2] + w[13] * vw[6] + w[14] * vw[10] + w[15] * vw[14];
                float far_off = std::sqrt(ox * ox + oy * oy + oz * oz);
                float steps = far_off * 4.8e-7f;   // four float steps at that size
                // (the clip-space pull of a share k is |[14]| k / (1 - k))
                float share = std::max(light_pull, steps / (std::fabs(proj[14]) + steps));
                if (light_pull > 0 && !prog && !a.pretransformed && proj[11] == 1.0f && proj[15] == 0.0f &&
                    proj[14] != 0.0f && (k.zfunc == 0x201 || k.zfunc == 0x203) && share <= 0.05f) {
                    k.zslope = 0;
                    eye_pull = share;
                } else {
                    k.zslope *= zslope_x;
                }
            }
        }
        if (SectionPull() > 0 && a.topology == Topology::Triangles && k.zen && k.has_ds) {   // a pull of 0 turns it off
            // by the vertex buffer (its header in the towers' chunk), not the texture: every pass over the same mesh -- the
            // depth pre-pass, untextured, and Ryu's shadow laid over it -- then moves with it, or the shadow breaks up
            if (pk_.towers) {
                k.has_ds |= kDsDynamicBias;   // the pull set at the draw: any setting without a pipeline of its own
                {
                    // mostly by the surface's depth slope: the ties of two meshes in one plane come from rounding in
                    // where their vertices land on screen, so they grow with how steeply the depth changes across
                    // a pixel -- at the drawbridge within 0.15 of a console pixel's worth (6 to 600 steps a pixel
                    // there). Half a console pixel's worth covers them on an edge-on wall and is next to nothing on
                    // a surface facing the camera, where a constant pull brought things behind a facade through it;
                    // 2 depth steps more for the flattest ties.
                    float scale = rt ? float(rt->img.w) / float(std::max<uint32_t>(rt->gw, 1)) : 1.0f;
                    pull_slope = -SectionSlope() * std::max(scale, 1.0f);
                    pull_steps = -SectionPull();
                    section_pulled_++;
                }
            }
        }
        // Ryu's shadow laid over what is already drawn (a pass sampling a shadow map, depth tested, not written): the
        // same surface again by another vertex path, so its depth ties with the first pass's and the ties grow with
        // the depth slope in pixels -- from 4x up the shadow on a wall broke up and flickered as he hung from a
        // ledge (#106). Pulled as the towers' pieces are, by half a console pixel's worth of slope.
        static const bool shadow_pull = [] { const char* e = std::getenv("NGB_D3D_SHADOW_PULL"); return !e || *e != '0'; }();
        bool receiver = false;
        for (int i = 0; i < 4; i++) receiver |= from_target[i] && info[i].shadow != 0;
        if (shadow_pull && receiver && !(k.has_ds & kDsDynamicBias) && a.topology == Topology::Triangles && k.zen &&
            !k.zwrite && k.has_ds) {
            k.has_ds |= kDsDynamicBias;
            float scale = rt ? float(rt->img.w) / float(std::max<uint32_t>(rt->gw, 1)) : 1.0f;
            pull_slope = -SectionSlope() * std::max(scale, 1.0f);
            pull_steps = -SectionPull();
        }
    }
    // the console culls the CULLMODE winding (D3DCULL_CW 0x900, CCW 0x901); FRONTFACE says which
    // winding is the front, so the culled side is the front when the two agree
    uint32_t cull = s.rs[kRsCullMode], front = s.rs[kRsFrontFace];
    k.cull = cull != 0 && a.topology == Topology::Triangles;
    k.ccw = front == 0x901;              // front faces counter clockwise (in Direct3D's y-down screen)
    k.cullfront = k.cull && cull == front;
    k.fill = s.rs[kRsFillMode];
    if (spark_quad) { k.cull=0;k.fill=0x1B02;k.zbias=0;k.zslope=0;k.has_ds&=~kDsDynamicBias;eye_pull=0; }
    static bool nocull = std::getenv("NGB_D3D_NOCULL") != nullptr;    // debugging
    static bool nodepth = std::getenv("NGB_D3D_NODEPTH") != nullptr;  // debugging
    static bool cullinv = std::getenv("NGB_D3D_CULLINV") != nullptr;  // debugging: the other side
    if (nocull) k.cull = 0;
    if (cullinv) k.cullfront = !k.cullfront;
    if (nodepth) { k.zen = 0; }
    if (flat) { k.blend = 0; k.zen = 0; k.sten = 0; k.wmask = 0xF; k.cull = 0; }
    static int dbg_shadow = psdbg && !std::strcmp(psdbg, "shadow");
    if (dbg_shadow && pk.tex[0].shadow) { k.blend = 0; k.wmask = 0xF; }
    TextureDesc glow_desc{};
    bool glow_pass = (ContinuousGlowEnabled() || GlowCorrected() || GlowOff()) && rt && rt->gw >= 640 && rt->gh >= 448 && a.pretransformed && !prog && !s.ps && count == 4 &&
        from_target[0] && !info[0].shadow && k.blend && k.src == 1 && k.dst == 1 && k.op == 0x8006 &&
        !k.zen && k.wmask == 15 && s.tss[0][kTssColorOp] == 5 && s.tss[0][kTssColorArg1] == 2 &&
        s.tss[0][kTssColorArg2] == 3 && s.tss[1][kTssColorOp] == 1 &&
        Describe(s.textures[0],glow_desc) && glow_desc.width == 128 && glow_desc.height == 128;
    if (glow_pass) {
        const auto& element = a.elements[0];
        glow_pass = element.buffer < a.buffer_count;
        if (glow_pass) {
            const auto& buffer = a.buffers[element.buffer];
            glow_pass = buffer.src && buffer.stride && size_t(element.offset) + size_t(buffer.stride)*3 + 8 <= buffer.bytes;
            if (glow_pass) {
                float x0=1e10f,y0=1e10f,x1=-1e10f,y1=-1e10f;
                for (int i=0;i<4;++i) {
                    float xy[2]; std::memcpy(xy,buffer.src+size_t(i)*buffer.stride+element.offset,8);
                    x0=std::min(x0,xy[0]); y0=std::min(y0,xy[1]); x1=std::max(x1,xy[0]); y1=std::max(y1,xy[1]);
                }
                glow_pass = std::abs(x0) <= 0.5f && std::abs(y0) <= 0.5f &&
                    std::abs(x1-float(rt->gw)) <= 0.5f && std::abs(y1-float(rt->gh)) <= 0.5f;
            }
        }
    }
    const ContinuousRecord& glow_made=ContinuousGlowEnabled()?continuous_record_[2]:glow_final_;
    glow_pass=glow_pass && glow_made.frame==frame_ && glow_made.data==(glow_desc.data&0x7FFFFFFFu);
    if (glow_pass && GlowOff()) {   // Bloom Off: the glow the game made is not added over the picture
        static int told;
        if (told++<2) std::fprintf(stderr,"[GLOW] Off: the glow's %ux%u not added over %ux%u\n",glow_desc.width,glow_desc.height,rt->gw,rt->gh);
        async_now_ = false;   // (as below: the backend's own passes after this make their shaders at once)
        return;
    }
    if (glow_pass && ContinuousGlowEnabled() && GlowStrength()<1.0f) {
        async_now_=false;
        pkey^=0x674C4F5753540001ull;k.ps=pkey;
        pmod=Module(pkey,[&] {return GlowStrengthHlsl(PixelHlsl(pk));},false);
    }
    VkPipeline pipe = vmod && pmod ? Pipeline(k) : VK_NULL_HANDLE;
    if (!pipe && vmod && pmod && (k.has_ds & kDsDynamicBias)) {
        // the map piece's pipeline with the bias at the draw still being made: drawn meanwhile without the pull,
        // by the pipeline it had before (the caches have it), rather than left out
        PipeKey plain = k;
        plain.has_ds &= ~kDsDynamicBias;
        if ((pipe = Pipeline(plain))) k = plain;
    }
    async_now_ = false;
    if (!pipe) {
        st_.nopipe++;
        if (async_) skipped_++;
        return;
    }
    if (glow_pass && (GlowSoftenMode() || GlowCorrected())) {
        auto source=FindRead(uint64_t(glow_desc.data&0x7FFFFFFFu)<<1);
        if (source==targets_.end() || !SoftenGlow(source->second.img))
            ngb_renderer_fatal("Could not create the glow softening pass.");
        views[0]=glow_soft_[1].view;
    }
    // The quick menu with the game paused (Quick Menu Pause): the picture blurred and dimmed before the HUD is drawn
    // over it -- at the first draw into the back buffer after the frame before's last 3D draw (the paused game draws
    // the same frame each time) -- so the health, Ninpo, karma and the projectile's count stay sharp (#217). A frame
    // that never gets there is blurred whole at the present, as before. NGB_QUICK_BLUR_ALL=1: always whole.
    static const bool blur_all = std::getenv("NGB_QUICK_BLUR_ALL") != nullptr;
    // (the frame before's strength: the effect fades in and out with the menu, so the frames after it closes too;
    // and into the target presented)
    // (held through a weapon's load: only a frame drawing 3D -- the world again, after it -- not the load's picture)
    const QuickDraw& qd = replay_ ? quick_frame_ : quick_draw_;
    const bool to_front =
        s.rt.data == fronts_[0] || s.rt.data == fronts_[1] || s.rt.data == fronts_[2] || s.rt.data == fronts_[3];
    auto quick_can = [&] {
        return !blur_all && qd.blur > 0 && !quick_blurred_ && rt && rt->gw >= 640 && (!qd.held || threed_ > 0) &&
               to_front;
    };
    auto quick_blur = [&] {
        EndRendering();
        QuickMenuBackground(rt->img, qd.blur);
        if (rt->samples > 1) rt->ms_stale = true;
        quick_blurred_ = true;
        static bool told;
        if (!told) { told = true; std::fprintf(stderr, "[QUICK] background blurred before the HUD (draw %u)\n", st_.drawn); }
    };
    const uint32_t last3d = last3d_prev_ ? last3d_prev_ : last3d_known_;
    // (at a 2D draw only, and at the first within a few of the count: the count is a frame before's, and the frames vary
    // by a draw or more. A frame with a 3D draw more had the blur before its last -- and before the game's glow is made
    // from the picture, into small targets: the blur and NG2's dimming in the glow, a dull frame now and then as the
    // menu went; the first frame after a weapon's load, with fewer, had it after the glow is put over the screen,
    // dimmed with the world. The first 2D draw into the picture after the 3D is the glow's over the screen, or the
    // HUD's.)
    if (quick_can() && a.pretransformed && last3d && st_.drawn + 8 >= last3d && threed_ > 0) quick_blur();
    st_.drawn++;

    // constants
    uint32_t gw, gh;
    SurfaceSize(rt ? s.rt : s.zs, gw, gh);
    DrawConstants c{};
    c.surf[0] = float(gw);
    c.surf[1] = float(gh);
    c.surf[2] = 1.0f / s.zscale;
    c.surf[3] = float((rt ? rt->img : ds->img).w) / float(gw);   // the target's pixels to the console's
    if (s.rs[kRsFogEnable]) {
        c.fog[0] = Bits(s.rs[kRsFogStart]);
        c.fog[1] = Bits(s.rs[kRsFogEnd]);
        c.fog[2] = Bits(s.rs[kRsFogDensity]);
        c.fog[3] = float(s.rs[kRsFogTableMode]);
        if (s.rs[kRsFogTableMode] == 0 && prog) c.fog[3] = 4;   // the vertex program's oFog.x is the factor (fogfactor)
    }
    Color(s.rs[kRsFogColor], c.fog_color);
    c.misc[0] = float(SimpleState(s, kMAlphaRef) & 0xFF);
    c.misc[1] = SimpleState(s, kMAlphaTestEnable) ? float(int(Cmp(SimpleState(s, kMAlphaFunc)))) : 7.0f;
    c.misc[2] = float(int(Cmp(s.rs[kRsShadowFunc])));
    c.misc[3] = s.rs[kRsSpecularEnable] ? 1.0f : 0.0f;
    for (int i = 0; i < 8; i++) {
        Color(SimpleState(s, kMPsConstant0 + i * 4), c.pc[i * 2]);
        Color(SimpleState(s, kMPsConstant1 + i * 4), c.pc[i * 2 + 1]);
    }
    Color(SimpleState(s, kMPsFinalConstant0), c.pc[16]);
    Color(SimpleState(s, kMPsFinalConstant1), c.pc[17]);
    static const bool psclog = std::getenv("NGB_D3D_PSCLOG") != nullptr;
    if (s.ps && psclog) {   // debugging: each pixel shader's combiner constants, once (#29)
        static std::set<uint64_t> told;
        uint64_t k = uint64_t(s.ps->handle) << 32 ^ SimpleState(s, kMPsConstant0);
        if (told.size() < 64 && told.insert(k).second)
            std::fprintf(stderr, "[D3D] ps %08X c0 %08X %08X c1 %08X %08X final %08X %08X\n", s.ps->handle,
                         SimpleState(s, kMPsConstant0), SimpleState(s, kMPsConstant0 + 4), SimpleState(s, kMPsConstant1),
                         SimpleState(s, kMPsConstant1 + 4), SimpleState(s, kMPsFinalConstant0), SimpleState(s, kMPsFinalConstant1));
    }
    Color(s.rs[kRsTextureFactor], c.tfactor);
    for (int i = 0; i < 4; i++) {
        TextureDesc d;
        if (s.textures[size_t(i)] && Describe(s.textures[size_t(i)], d)) {
            c.texsize[i][0] = float(d.width);
            c.texsize[i][1] = float(d.height);
            // A depth target read as a shadow map: half a texel up and left. A colour target is read as drawn: the
            // game's copies of it (the pause menu's picture of the game behind it, 720x480 to 512x512 and back)
            // are drawn from -0.5 and land texel on pixel; half a texel more at each step moved the picture a
            // console pixel right and down as a menu opened (#99).
            static const bool rt_half = std::getenv("NGB_D3D_RT_HALF_TEXEL") != nullptr;   // the old way, to compare
            static const bool sh_half = [] { const char* e = std::getenv("NGB_D3D_SHADOW_HALF_TEXEL"); return !e || *e != '0'; }();
            if (from_target[i] && ((info[i].shadow && sh_half) || rt_half)) {
                c.texsize[i][2] = -0.5f / float(d.width);
                c.texsize[i][3] = -0.5f / float(d.height);
            }
        }
        std::memcpy(c.spread[i], wide[i], sizeof(wide[i]));
        const auto& t = s.tss[size_t(i)];
        c.bump[i][0] = Bits(t[kTssBumpEnvMat00]);
        c.bump[i][1] = Bits(t[kTssBumpEnvMat01]);
        c.bump[i][2] = Bits(t[kTssBumpEnvMat10]);
        c.bump[i][3] = Bits(t[kTssBumpEnvMat11]);
        c.bumpl[i][0] = Bits(t[kTssBumpEnvLScale]);
        c.bumpl[i][1] = Bits(t[kTssBumpEnvLOffset]);
        // for a bump map decoded in the shader (bumpduv): the level of detail the sampler would use, its
        // bias and most detailed level
        c.bumpl[i][2] = LodBias(t[kTssMipLodBias]);
        c.bumpl[i][3] = float(t[kTssMaxMipLevel]);
    }
    if (glow_pass) c.bump[3][2]=GlowStrength(); // unused by this single-texture draw
    // The 2D (screen-space draws into the back buffer) on a wider screen. The game's 2D screens -- menus,
    // the title, chapter cards (src/pc_menu.c says which) -- in its 16:9 look, stretched no wider than 16:9,
    // or with Menus and Screens Corrected in their own 3:2 shape in the middle. In play stretched alike, the HUD's elements
    // to the screen's sides and corners (HudPlace); with HUD Aspect Corrected those elements in their own
    // shape (ngb_hud_shape: 4:3 over the screen's shape), words and subtitles stretched as the menus;
    // what spans the screen (fades, letterbox bars) and what is off it as drawn.
    float hud_clip0 = -1, hud_clip1 = -1;   // a menu's 4:3 area (guest pixels), the draw clipped to it
    float hud_clipy0 = -1, hud_clipy1 = -1;   // (and its height, on a narrower screen)
    const PipeKey& pipe_k = k;   // (k below the screen's shape)
    // A pass over an effect target a pixel or two short of its edge: the heat haze over lava draws its
    // 512x256 picture from 0 to 510 and 254, and the columns and rows it leaves out (never cleared:
    // black here, white on the 360's emulator, harmless leftovers on the console) showed as a strip
    // down the right of the screen (#55). Such a quad is stretched to the target's edge.
    if (a.pretransformed && rt && rt->gw < 640 && count <= 4) {
        const VertexElement& pe = a.elements[0];
        if ((a.regs & 1) && pe.format == 2 && pe.buffer < a.buffer_count && a.buffers[pe.buffer].src) {
            const VertexBuffer& vb = a.buffers[pe.buffer];
            float x0 = 1e30f, x1 = -1e30f, y0 = 1e30f, y1 = -1e30f;
            uint32_t n = vb.stride ? std::min<uint32_t>(vb.bytes / vb.stride, 4) : 0;
            for (uint32_t i = 0; i < n; i++) {
                float xy[2];
                std::memcpy(xy, vb.src + size_t(i) * vb.stride + pe.offset, 8);
                x0 = std::min(x0, xy[0]);
                x1 = std::max(x1, xy[0]);
                y0 = std::min(y0, xy[1]);
                y1 = std::max(y1, xy[1]);
            }
            float w = float(rt->gw), h = float(rt->gh);
            auto short_by = [](float lo, float hi, float size) { return lo <= 0.5f && hi > size - 3.0f && hi < size - 0.5f; };
            if (n == 4 && short_by(x0, x1, w) && short_by(y0, y1, h)) {
                c.ext[0] = (w - x0) / (x1 - x0);
                c.ext[1] = x0;
                c.ext[2] = (h - y0) / (y1 - y0);
                c.ext[3] = y0;
            }
        }
    }
    if (a.pretransformed && rt && rt->gw >= 640) {
        float k = pk_.hud_shape;
        const VertexElement& pe = a.elements[0];
        if ((a.regs & 1) && pe.format == 2 && pe.buffer < a.buffer_count && a.buffers[pe.buffer].src) {
            const VertexBuffer& vb = a.buffers[pe.buffer];
            float x0 = 1e30f, x1 = -1e30f, y0 = 1e30f, y1 = -1e30f;
            uint32_t n = vb.stride ? std::min<uint32_t>(vb.bytes / vb.stride, 4096) : 0;
            for (uint32_t i = 0; i < n; i++) {
                float xy[2];
                std::memcpy(xy, vb.src + size_t(i) * vb.stride + pe.offset, 8);
                x0 = std::min(x0, xy[0]);
                x1 = std::max(x1, xy[0]);
                y0 = std::min(y0, xy[1]);
                y1 = std::max(y1, xy[1]);
            }
            float w = float(rt->gw), h = float(rt->gh);
            bool rt_tex = from_target[0];
            // The quick menu's blur, sooner than the frame before's count says, at a piece of the frame before's HUD: the
            // draws vary in number from frame to frame with the game going (the blur fading after the menu, the first
            // frame after a weapon's load), and a frame with fewer before its last 3D had the blur after some of the HUD
            // -- the health bar's fill dimmed, the projectile's count blurred, for a frame (here before this draw is made).
            // Only the HUD's small pieces: a quad over most of the screen after the 3D (the game's colour and glow) may
            // be drawn amid the next frame's 3D too, which would have the blur there, the rest of the 3D sharp over it.
            const bool hud_sized = (x1 - x0) * (y1 - y0) < w * h * 0.25f;
            if (n && to_front && hud_sized) {
                bool hud = false;
                if (qd.blur > 0 && threed_ > 0)
                    for (const HudBox& b : quick_hud_prev_)
                        if (std::fabs(b.x0 - x0) <= 2 && std::fabs(b.x1 - x1) <= 2 && std::fabs(b.y0 - y0) <= 2 &&
                            std::fabs(b.y1 - y1) <= 2) {
                            hud = true;
                            break;
                        }
                if (hud && quick_can()) quick_blur();
                if (quick_hud_now_.size() < 512) quick_hud_now_.push_back({x0, x1, y0, y1, st_.drawn});
            }
            if (n && s.textures[0] && !rt_tex) {   // this frame's 2D picture area, for the next frame's mode
                float cw = std::clamp(x1, 0.0f, w) - std::clamp(x0, 0.0f, w);
                float ch = std::clamp(y1, 0.0f, h) - std::clamp(y0, 0.0f, h);
                if (cw > 0 && ch > 0) hud_cover_ += cw * ch / (w * h);
                if (cw > 0 && ch > 0 && paused_now_) paused_cover_ += cw * ch / (w * h);
            }
            // NGB_HUD_LOG=<file>: while it exists, one frame's screen-space draws (debugging)
            static const char* hudfile = std::getenv("NGB_HUD_LOG");
            static uint32_t hudframe = 0;
            if (hudfile && n) {
                if (!hudframe && access(hudfile, F_OK) == 0) { hudframe = presents_ + 1; std::remove(hudfile); }
                if (hudframe == presents_)
                    std::fprintf(stderr, "[HUD] frame %u menu %d n %u x %.0f..%.0f y %.0f..%.0f tex %08X%s\n", presents_,
                                 hud_menu_, n, x0, x1, y0, y1, s.textures[0], rt_tex ? " (target)" : "");
                else if (hudframe && presents_ > hudframe)
                    hudframe = 0;   // again when the file is made again
            }
            // NGB_HUD_RATIO_LOG=1 (debugging): each distinct 2D draw not drawn texel for pixel, its width to its
            // height against its texels' (the game's letters are 0.85 by design)
            static int rlog = std::getenv("NGB_HUD_RATIO_LOG") != nullptr;
            if (rlog && n && s.textures[0] && (a.regs >> 9) & 1) {
                const VertexElement& te = a.elements[9];
                TextureDesc td;
                if (te.format == 16 && te.buffer < a.buffer_count && a.buffers[te.buffer].src && Describe(s.textures[0], td)) {
                    const VertexBuffer& tb = a.buffers[te.buffer];
                    float u0 = 1e30f, u1 = -1e30f, v0 = 1e30f, v1 = -1e30f;
                    for (uint32_t i = 0; i < n; i++) {
                        float uv[2];
                        std::memcpy(uv, tb.src + size_t(i) * tb.stride + te.offset, 8);
                        u0 = std::min(u0, uv[0]); u1 = std::max(u1, uv[0]);
                        v0 = std::min(v0, uv[1]); v1 = std::max(v1, uv[1]);
                    }
                    float tw = (u1 - u0) * (td.linear ? 1.0f : float(td.width));
                    float th = (v1 - v0) * (td.linear ? 1.0f : float(td.height));
                    if (tw > 8 && th > 8) {
                        float r = ((x1 - x0) / tw) / ((y1 - y0) / th);
                        if (r < 0.95f || r > 1.05f) {
                            static std::unordered_map<uint64_t, int> seen;
                            uint64_t key = uint64_t(s.textures[0]) << 20 ^ uint64_t(int(r * 100)) << 8 ^ uint64_t(int(y0));
                            if (!seen[key]++)
                                std::fprintf(stderr, "[RATIO] %.2f tex %08X x %.0f..%.0f y %.0f..%.0f texels %.0fx%.0f\n", r,
                                             s.textures[0], x0, x1, y0, y1, tw, th);
                        }
                    }
                }
            }
            bool paused = rt_tex && x1 - x0 >= w * 0.99f;   // the paused game behind a menu: its 3D as it is
            if (paused && rt->gw >= 640) paused_now_ = true;
            // what is opaque over the whole screen hides all drawn before it
            if ((pipe_k.wmask & 7) == 7 && y0 <= 1 && y1 >= h - 1 && ((a.regs >> 3) & 1)) {
                const VertexElement& de = a.elements[3];
                uint32_t d = 0;
                if (de.buffer < a.buffer_count && a.buffers[de.buffer].src)
                    std::memcpy(&d, a.buffers[de.buffer].src + de.offset, 4);
                bool opaque = d >> 24 == 0xFF || !pipe_k.blend;
                // a colour: the pause menu covers the paused game so for its own art (the bars kept); in play, an
                // item's or a tip's screen covers the game so, its art all about the middle after it (HudPlace)
                if (opaque && !s.textures[0] && x0 <= 1 && x1 >= w - 1) {
                    paused_now_ = false;
                    covered_now_ = true;
                }
                // a picture (in pieces side by side): a chapter's clear and its card, over the last picture of the
                // level just ended -- a 2D screen, though the level's 3D was drawn this frame (a tip's, an item's
                // screen over a black cover is see-through, the game's: those fill the screen as in play)
                if (opaque && s.textures[0] && !rt_tex) {
                    // (its first piece too, once the frame before was such a screen: drawn before the picture is whole,
                    // it was taken for play's and put in play's 16:9 box, the rest in the screen's -- apart with Menus
                    // and Screens Corrected, #301)
                    if (x0 <= 1 && picture_prev_) {
                        threed_ = 0;
                        ngb_frame_3d_draws = 0;
                    }
                    if (x0 <= 1) pic_x1_ = x1;
                    else if (s.textures[0] == pic_tex_ && x0 <= pic_x1_ + 1) pic_x1_ = std::max(pic_x1_, x1);
                    pic_tex_ = s.textures[0];
                    if (x0 <= pic_x1_ + 1 && pic_x1_ >= w - 4) {
                        picture_now_ = true;   // (a screen of its own: its bars' fill at once, bar_black)
                        threed_ = 0;
                        ngb_frame_3d_draws = 0;
                    }
                }
            }
            // HUD Style Compact (#121): in play only -- 3D drawn, not a menu -- and only the HUD's pieces: a
            // piece of an element of the frames before (HudPlace: the 3D's screen-space pieces, mist and spray, are never
            // grouped), or a new one after the frame before's last 3D draw (draw counts change frame to frame, so the
            // known elements do not go by the count, or the health bar went big and small)
            // (play: this frame's 3D drawn so far, or the frame before's -- the karma window's figures are at times drawn
            // before any of the frame's 3D, during the Talisman of Rebirth, and went full size apart from its words, #219;
            // before the frame's 3D only an element's pieces of the frame before, not a 2D screen's first frame)
            const bool play3d = threed_ >= 30 || threed_prev_ >= 30;
            // (what is kept as the HUD's for the frames after: play's pieces only -- not a screen with no 3D, as a shop's,
            // from its second frame on, whose own pieces would then be known the frame after)
            const bool keep_box = play3d;
            // (a light added over the HUD -- the explosive arrow's glow around its picture at the top right, much wider
            // than the picture -- is not where its element ends: HudGroup leaves it out of the element's outer edge)
            const bool add_glow = pipe_k.blend && pipe_k.dst == 1 && pipe_k.op == 0x8006;
            const bool live = !ScreenFrame(threed_);
            const bool compact = ngb_pc_setting(41) && play3d;
            // (before the frame's 3D, only the same quad as a piece of the HUD of the frame before -- the karma window's
            // figures; never a 2D screen's first frame, a chapter's card where the window was)
            auto same_quad = [&] {
                for (const HudBox& b : hud_boxes_prev_)
                    if (std::fabs(b.x0 - x0) <= 2 && std::fabs(b.x1 - x1) <= 2 && std::fabs(b.y0 - y0) <= 2 &&
                        std::fabs(b.y1 - y1) <= 2)
                        return true;
                return false;
            };
            // (after a frame that drew no 3D -- a weapon's load, its held picture, as it is taken from the quick menu --
            // after this frame's 3D so far: the ammo counter, new with the weapon, was drawn stretched for that frame)
            auto hud_piece = [&] {
                return (hud_known_ || (last3d_prev_ ? st_.drawn >= last3d_prev_ : last3d_now_ && st_.drawn > last3d_now_)) &&
                       (threed_ >= 30 || (hud_known_ && threed_prev_ >= 30 && same_quad()));
            };
            // The prompt (Interact) in play, with Compact and Corrected as the rest of the HUD -- also on a frame without
            // 3D: as it is pressed at Muramasa's the game draws the held picture and the prompt's flash over it, and the
            // flash, failing hud_piece and play3d there, was drawn full size; and on the first frame after a load
            // -- for up to 4 frames after play's last (a menu, Game Over or a card comes later, after a fade)
            if (play3d) play_present_ = presents_;
            const bool p_near = presents_ - play_present_ <= 4;
            static const bool p_env = std::getenv("NGB_HUD_FIXED") != nullptr;
            const bool p_shaped = (p_env || ngb_pc_setting(42)) && live && p_near;
            const float p_small = ngb_pc_setting(41) && live && p_near ? 0.8f : 1.0f;
            auto prompt_ok = [&] {
                return hud_bottom_ && live && p_near &&
                       (hud_piece() || hud_known_ || (threed_ >= 30 && !last3d_prev_));   // (last: a load's first frame)
            };
            if (pk_.stretched) {
                bool placed = false;   // (HudPlace ran for this draw: hud_bottom_ is this draw's)
                // The game's 2D in its widescreen mode, the console's 16:9 look, kept 16:9: on a wider screen
                // (21:9) narrowed to the middle 16:9 (kx), on a narrower one (16:10) shortened to it (ky);
                // a 2D screen (menus, the title, chapter cards) whole, clipped there; in play the HUD's
                // elements to the screen's sides and corners (HudPlace)
                // (a 2D screen in ngb_menu_box's box: the same 16:9, or 3:2 with Menus and Screens Corrected, #301;
                // the present's bars and the mouse follow that box too)
                // An item's or a tip's screen over play (drawn over an opaque cover) the same with Menus and Screens
                // Corrected: its picture, name and panel in that box -- what covers most of the screen, its background,
                // across it as drawn (spans, below), so no bars
                // -- and as it fades in or out, its cover not yet opaque: a cover across the screen drawn before it this
                // frame, and not a piece of the HUD (a flash or tint over play has the HUD's own pieces after it)
                // -- and as it fades in or out: such a screen is a cover across the screen (opaque or fading), then its
                // own picture across it (the item's backdrop); the HUD in play draws neither so. What comes after both
                // is the screen's: its panel's lines, the item, its name
                const bool cover_draw = !s.textures[0] && x0 <= 1 && x1 >= w - 1 && y0 <= 1 && y1 >= h - 1;
                if (span_cover_now_ && s.textures[0] && !rt_tex && x0 <= 1 && x1 >= w - 1 && y0 <= 1 && y1 >= h - 2)
                    item_backdrop_ = true;
                const bool item_box = live && !rt_tex && !cover_draw && ngb_pc_setting(53) &&
                                      (covered_now_ || item_backdrop_ || ngb_gameover_recent()) &&
                                      !(x1 - x0 >= w * 0.85f && y1 - y0 >= h * 0.75f);
                if (cover_draw) span_cover_now_ = true;
                float km = live && !item_box ? std::min(1.0f, k * 4.0f / 3.0f) : pk_.menu_kx;
                float ky = live && !item_box ? std::min(1.0f, 0.75f / k) : pk_.menu_ky;
                bool spans = !s.textures[0] && x0 <= 1 && x1 >= w - 1;   // a fade, a letterbox bar: the screen
                // in play, a screen effect -- the water's surface seen from under it, a flash, a vignette, a
                // distortion reading the frame (a render target) -- fills the screen as drawn: anything
                // covering most of the screen, or reading a render target, is the 3D's, not the HUD's
                if (!ScreenFrame(threed_) && (rt_tex || (x1 - x0 >= w * 0.85f && y1 - y0 >= h * 0.75f))) spans = true;
                static int centred = -1;
                if (centred < 0) centred = std::getenv("NGB_HUD_CENTER") != nullptr;
                // HUD Style Compact: in play the elements kept to a side or a corner drawn smaller toward it, so nearer
                // the screen's edges; those about the middle across (subtitles, a message box) as they are
                const float small = compact ? 0.8f : 1.0f;
                // HUD Aspect Corrected (#220, setting 42; NGB_HUD_FIXED=1 too): the game kept in its widescreen mode as
                // with Stretched, every screen drawn alike -- only the HUD's elements, each about its side or corner, in
                // their own shape (ks, of the screen's width) and no taller. Play in the 4:3 mode, its screens in the
                // widescreen mode, drew the messages, the letters and Game Over another size for a frame either way (#219)
                static const bool hud_env = std::getenv("NGB_HUD_FIXED") != nullptr;
                // (in play only, as Compact: the first frame of a 2D screen, Game Over or a chapter's card, before it is
                // known as one, is not narrowed where the HUD was -- hud_piece)
                const bool shaped = (hud_env || ngb_pc_setting(42)) && play3d;
                // (their own shape is 3:2, not 4:3: the HUD's art was drawn in square pixels on the 720 x 480 screen --
                // the ninpo orb 21 x 22 there, a circle -- and the console's 4:3 TV narrowed it; 1.125 times k, #266)
                const float ks = std::min(1.0f, k * 1.125f);
                // and where Stretched puts it (as Sigma has its HUD, #266): its outer edge -- the left one of an element at
                // the left, the right one at the right -- where Stretched draws it, the element narrowed toward it, not
                // toward the screen's edge (they went into the corners, out of sight to the side). s_str: Stretched's
                // narrowing of the piece about ax; s_sh: Corrected's. The piece narrowed about the anchor returned.
                auto edge_anchor = [&](float ax, float s_str, float s_sh) {
                    if (hud_edge_ < 0 || s_sh >= 0.999f || (ax != 0.0f && ax != w)) return ax;
                    float e = ax + (hud_edge_ - ax) * s_str;   // the edge as Stretched draws it
                    return (e - hud_edge_ * s_sh) / (1 - s_sh);
                };
                // The prompt (Interact; hud_bottom_), its whole box: as Stretched draws it (sx_str across about ax, sy_str
                // down about ay_str), and with Compact smaller, with Corrected in its own shape -- toward its own outer
                // edge and its bottom, inside where Stretched has it: the game draws a board over that spot as it is
                // pressed (Muramasa's, #219), and a prompt moved toward the corner showed beside it
                auto prompt_ext = [&](float ax, float sx_str, float ay_str, float sy_str) {
                    float sy = sy_str * p_small, sx = p_shaped ? ks * sy : sx_str * p_small;
                    auto keep = [](float a, float s_str, float s_new, float at) {   // at drawn where Stretched has it
                        if (at < 0 || s_new >= 0.999f) return a;
                        return (a + (at - a) * s_str - at * s_new) / (1 - s_new);
                    };
                    c.ext[0] = sx;
                    c.ext[1] = (ax == 0.0f || ax == w) ? keep(ax, sx_str, sx, hud_edge_) : ax;
                    c.ext[2] = sy;
                    c.ext[3] = keep(ay_str, sy_str, sy, hud_bottom_y_);
                };
                if (n && ky < 0.999f && !paused && !spans) {
                    float ax = w / 2, ay = h / 2;
                    if (live && !centred) {
                        HudPlace(x0, x1, y0, y1, w, h, ax, ay, add_glow);
                        placed = true;
                        if (keep_box && x1 - x0 < w * 0.89f && y1 - y0 < h * 0.9f && hud_boxes_.size() < 2048)
                            hud_boxes_.push_back({x0, x1, y0, y1, st_.drawn, hud_edge_, hud_bottom_ ? hud_bottom_y_ : -1, add_glow});
                    }
                    bool cornered = live && !centred && ax != w / 2 && hud_piece();
                    // (what keeps to the bottom -- the "Interact" prompt -- as Stretched draws it: the game draws over it
                    // where it put it, Muramasa's board as Interact is pressed, over the held picture, #219)
                    const bool shape = cornered && !hud_bottom_;
                    c.ext[0] = shape && shaped ? ks * small : shape && small < 1 ? small : 1;
                    c.ext[1] = shape && shaped ? edge_anchor(ax, small, ks * small) : shape && small < 1 ? ax : w / 2;
                    c.ext[2] = shape && shaped ? small : ky * (shape ? small : 1);
                    c.ext[3] = ay;
                    if (live && !centred && ax != w / 2 && prompt_ok() && (p_shaped || p_small < 1))
                        prompt_ext(ax, 1.0f, ay, ky);   // the prompt (Stretched: ky down about ay)
                    if (ax == w / 2 && ay == h / 2) {
                        hud_clipy0 = h / 2 * (1 - ky);
                        hud_clipy1 = h / 2 * (1 + ky);
                    }
                } else if (n && km < 0.999f && !paused && !spans) {
                    c.ext[0] = km;
                    c.ext[1] = w / 2;
                    // In play the HUD's elements to the screen's sides (HudPlace). NGB_HUD_CENTER=1: all about
                    // the middle.
                    if (!centred && live) {
                        float ax = w / 2, ay = h / 2;
                        HudPlace(x0, x1, y0, y1, w, h, ax, ay, add_glow);
                        placed = true;
                        c.ext[1] = ax;
                        if ((small < 1 || shaped) && ax != w / 2 && !hud_bottom_ && hud_piece()) {
                            c.ext[0] = (shaped ? ks : km) * small;
                            if (shaped) c.ext[1] = edge_anchor(ax, km * small, ks * small);
                            c.ext[2] = small;
                            c.ext[3] = ay;
                        } else if ((p_shaped || p_small < 1) && ax != w / 2 && prompt_ok()) {
                            prompt_ext(ax, km, ay, 1.0f);   // the prompt (Stretched: km across)
                        }
                        if (keep_box && x1 - x0 < w * 0.89f && y1 - y0 < h * 0.9f && hud_boxes_.size() < 2048)
                            hud_boxes_.push_back({x0, x1, y0, y1, st_.drawn, hud_edge_, hud_bottom_ ? hud_bottom_y_ : -1, add_glow});
                    }
                    if (c.ext[1] == w / 2) {   // (a corner's piece is on the screen as narrowed: not clipped)
                        hud_clip0 = w / 2 * (1 - km);
                        hud_clip1 = w / 2 * (1 + km);
                    }
                } else if (n && (small < 1 || shaped || p_small < 1 || p_shaped) && !paused && !spans && !centred && live) {
                    // 16:9: nothing to narrow, the HUD's elements only smaller toward their sides (and Corrected, narrower)
                    float ax = w / 2, ay = h / 2;
                    HudPlace(x0, x1, y0, y1, w, h, ax, ay, add_glow);
                    placed = true;
                    if (keep_box && x1 - x0 < w * 0.89f && y1 - y0 < h * 0.9f && hud_boxes_.size() < 2048)
                        hud_boxes_.push_back({x0, x1, y0, y1, st_.drawn, hud_edge_, hud_bottom_ ? hud_bottom_y_ : -1, add_glow});
                    if (ax != w / 2 && !hud_bottom_ && hud_piece()) {
                        c.ext[0] = (shaped ? ks : 1.0f) * small;
                        c.ext[1] = shaped ? edge_anchor(ax, small, ks * small) : ax;
                        c.ext[2] = small;
                        c.ext[3] = ay;
                    } else if (ax != w / 2 && prompt_ok()) {
                        prompt_ext(ax, 1.0f, ay, 1.0f);   // the prompt (Stretched: as drawn)
                    }
                }
                // Touch controls up (Android): the prompt (Interact) a little to the left, off the buttons drawn over
                // that corner (the right stick's click, A above it). As one more narrowing, by e about a point far to
                // its right, composed with the one above: each piece moves by about d (the prompt's own pieces by
                // nearly the same, a few pixels' difference across it)
                if (placed && live && !centred && hud_bottom_ && prompt_ok() && touch_shown()) {
                    const float e = 0.02f, d = h * 0.06f;
                    const float S = c.ext[0] > 0 ? c.ext[0] : 1.0f, A = c.ext[0] > 0 ? c.ext[1] : 0.0f;
                    const float xa = hud_edge_ >= 0 ? hud_edge_ : w;      // the prompt's outer edge, as placed
                    const float B = xa - d / e, S2 = (1 - e) * S;
                    c.ext[0] = S2;
                    c.ext[1] = ((1 - e) * A * (1 - S) + e * B) / (1 - S2);
                }
            } else if (n && k < 0.999f && !paused &&
                       (ScreenFrame(threed_) || ((hud_menu_ || hud_cover_ >= 0.5f) && threed_ < 30) ||
                        (covered_now_ && !rt_tex && !(!s.textures[0] && x0 <= 1 && x1 >= w - 1)))) {
                // (and an item's or a tip's screen over play, drawn over an opaque cover: its tiles together, not
                // each to a corner as the HUD's -- they parted, a seam down it, with HUD Aspect Corrected; the cover
                // itself, a fade's black, across the screen as drawn)
                // A 2D screen in the game's 4:3 mode (Menus 4:3; or the first frame of one, before the game
                // switches): the console's 4:3 picture, all of it narrowed alike about the middle and clipped
                // there, black beyond (its pieces -- tiles, scrolling layers reaching off the screen -- only
                // line up drawn alike)
                // An item's or a tip's screen over play (the cover's, not a menu's): as with HUD Aspect Stretched
                const bool over_play = !ScreenFrame(threed_) && !((hud_menu_ || hud_cover_ >= 0.5f) && threed_ < 30);
                // (over play as with Stretched: what covers most of the screen, the background, across it; the
                // rest -- the item, its name, the panel -- in the middle 16:9)
                const bool fills = over_play && x1 - x0 >= w * 0.85f && y1 - y0 >= h * 0.75f;
                const float kk = over_play ? std::min(1.0f, k * 4.0f / 3.0f) : k;
                if (!fills && kk < 0.999f) {
                    c.ext[0] = kk;
                    c.ext[1] = w / 2;
                    hud_clip0 = w / 2 * (1 - kk);
                    hud_clip1 = w / 2 * (1 + kk);
                }
            } else if (n && k < 0.999f && !rt_tex && x1 - x0 < w * 0.89f && x1 > 0 && x0 < w) {
                // (the game's 4:3 mode on a wide screen: since HUD Aspect Corrected keeps the widescreen mode (#219),
                // only with NGB_MENUS_43=1 -- the notes below are of the Corrected that played in the 4:3 mode)
                // the HUD along the top (the health bar, ninpo, the projectile icon under them) keeps to
                // its corner as on a 4:3 screen: narrowed toward the left edge, or the right edge for
                // what starts in the right part; everything lower (words, Game Over, subtitles, area
                // names, drawn in pieces across the screen) about the middle, together
                c.ext[0] = k;
                // and the tall gauges at a side (the breath bar under water) keep to that side
                bool gauge = y1 - y0 > h * 0.15f && x1 - x0 < w * 0.1f;
                if (gauge && gauges_now_ < 4) {
                    gauge_x_[gauges_now_][0] = x0;
                    gauge_x_[gauges_now_][1] = x1;
                    gauges_now_++;
                }
                // the gauge's caps and frame pieces (short, in its column, this frame or the one before)
                for (int g = 0; g < 4 && !gauge; g++)
                    if (x1 - x0 < w * 0.1f && y0 > h * 0.25f && x1 > gauge_prev_[g][0] - 4 && x0 < gauge_prev_[g][1] + 4)
                        gauge = true;
                // what has its middle in a side's outer 30%, starts above 45% of the height and reaches below 30%
                // (#219): the explosive arrows' fire at the icon's tip, the hit counter's flash as a combo ends,
                // Missions' Kill and Time panel (its frames, words and figures alike) -- to that side's corner with
                // what is above it; about the middle the fire and the flash were drawn away from their icon. Not a
                // gauge or a picture over play; what is lower (an area's name) or further in as before
                const float cxm = (x0 + x1) / 2;
                const bool own = y1 >= h * 0.3f && y0 < h * 0.45f && (cxm < w * 0.3f || cxm > w * 0.7f) && !gauge &&
                                 !hud_picture(x0, x1, y0, y1, w, h);
                // and what continues such a line from the left, its letters drawn left to right (the Ultimate
                // Technique's bonus: "Ultimate Techniq" kept to the corner, "ues" past 30% about the middle) -- this
                // frame's line, or the frame before's own pieces only (what joined never holds itself there)
                // (beside the line's end, a letter or a word: not a box or the 3D's mist across the band. Not by
                // the draw count against the frame before's 3D -- a frame with less 3D drew the HUD earlier, and the
                // last letters went about the middle for it, a flicker)
                // Only lines of words and the panel's lines (thin) say where the line ends: a mist sheet kept to the
                // corner as before, but its far edge is no line's.
                const bool thin = y1 - y0 < h * 0.08f;
                const float line_end = std::max(mid_left_now_, mid_left_prev_);
                const bool cont = !own && thin && y1 >= h * 0.3f && y0 < h * 0.45f && x0 < w / 2 && !gauge &&
                                  x1 - x0 < w * 0.1f && x0 <= line_end + 4 && x0 >= line_end - w * 0.03f;
                const bool reach = own || cont;
                if (own && thin && cxm < w / 2) mid_left_own_ = std::max(mid_left_own_, x1);
                if ((own && thin && cxm < w / 2) || cont) mid_left_now_ = std::max(mid_left_now_, x1);
                // (along the top, what continues the health bar from the left -- its end, with the longer bar of
                // the Life of the Gods past 70% of the width -- stays with it, not alone in the right corner)
                const bool top_left = y1 < h * 0.3f &&
                                      (x0 < w * 0.7f || x0 <= std::max(top_left_now_, top_left_prev_) + 4);
                // (only the top-left HUD itself extends it -- starting in the left 30%, a thin band as the bar, so not
                // the 3D's screen-space mist and spray; not by the draw count against the frame before's 3D, which
                // failed on frames with less 3D -- one step past it, never a chain: what joined would hold itself there)
                if (y1 < h * 0.3f && x0 < w * 0.3f && y1 - y0 < h * 0.08f)
                    top_left_now_ = std::max(top_left_now_, x1);
                c.ext[1] = y1 < h * 0.3f ? (top_left ? 0.0f : w)
                         : reach ? (cont || cxm < w / 2 ? 0.0f : w)
                         : gauge && x1 < w * 0.3f ? 0.0f : gauge && x0 > w * 0.7f ? w : w / 2;
                // HUD Style Compact (#121): what keeps to a side smaller toward it, and toward the top along the top
                if (compact && c.ext[1] != w / 2) {
                    c.ext[0] = k * 0.8f;
                    c.ext[2] = 0.8f;
                    c.ext[3] = y1 < h * 0.3f || reach ? 0.0f : h / 2;   // (what reaches lower with its corner: #219)
                }
            } else if (n && (compact || p_small < 1) && !rt_tex && !paused && !ScreenFrame(threed_) && x1 - x0 < w * 0.89f &&
                       x1 > 0 && x0 < w) {
                // HUD Style Compact (#121) on the game's own 4:3 screen, nothing narrowed: the HUD's elements (as
                // HudPlace groups them, the karma window whole) kept to a side or a corner smaller toward it; those
                // about the middle (words, subtitles) as drawn
                float ax = w / 2, ay = h / 2;
                HudPlace(x0, x1, y0, y1, w, h, ax, ay, add_glow);
                if (keep_box && y1 - y0 < h * 0.9f && hud_boxes_.size() < 2048)
                    hud_boxes_.push_back({x0, x1, y0, y1, st_.drawn, hud_edge_, hud_bottom_ ? hud_bottom_y_ : -1, add_glow});
                if (ax != w / 2 && !hud_bottom_ && hud_piece()) {
                    c.ext[0] = 0.8f;
                    c.ext[1] = ax;
                    c.ext[2] = 0.8f;
                    c.ext[3] = ay;
                } else if (ax != w / 2 && prompt_ok()) {
                    // the prompt, smaller toward its own outer edge and bottom: inside where it is drawn (#219, above)
                    float ex = hud_edge_, ey = hud_bottom_y_;
                    c.ext[0] = 0.8f;
                    c.ext[1] = (ax == 0.0f || ax == w) && ex >= 0 ? ex : ax;
                    c.ext[2] = 0.8f;
                    c.ext[3] = ey >= 0 ? ey : ay;
                }
            }
        }
    }
    if (rt && rt->gw >= 640) ngb_frame_draws++;
    if (pk_.screen & 4) play_seen_ = true;
    if (!a.pretransformed && rt && rt->gw < 640) offscreen3d_++;
    if (!a.pretransformed && rt && rt->gw >= 640) {
        static const bool viewlog = std::getenv("NGB_D3D_VIEWLOG") != nullptr;   // debugging: the camera's direction
        if (viewlog) {   // the view matrix's third column: where the camera looks, in the world
            const float* v = s.transforms[2].data();
            view_yaw_ = std::atan2(v[2], v[10]) * 57.2958f;
            view_pitch_ = std::asin(std::clamp(v[6], -1.0f, 1.0f)) * 57.2958f;
            view_seen_ = true;
        }
        threed_++;
        ngb_frame_3d_draws++;
        last3d_now_ = st_.drawn;
    }
    if (int(presents_) == g_step_frame && !dump_dir_.empty() && !prog && !a.pretransformed) {
        // the stepped frame (NGB_D3D_STEP): each fixed-function draw's matrices and raw positions, to compare two
        // meshes' depths the console's way and this renderer's (dump_dir/vertices.txt)
        static FILE* vf = nullptr;
        static int vf_frame = -1;
        if (vf_frame != g_step_frame) {
            if (vf) std::fclose(vf);
            vf = std::fopen((dump_dir_ + "/vertices_" + std::to_string(presents_) + ".txt").c_str(), "w");
            vf_frame = g_step_frame;
        }
        const VertexElement& pe = a.elements[0];
        if (vf && pe.buffer < a.buffer_count && a.buffers[pe.buffer].src && a.buffers[pe.buffer].stride) {
            const auto& pb = a.buffers[pe.buffer];
            uint32_t nv = pb.bytes / pb.stride;
            std::fprintf(vf, "draw %u tex0 %08X n %u verts %u fmt %u zen %u zw %u zf %X stack", st_.drawn + 1,
                         s.textures[0], count, nv, pe.format, uint32_t(s.rs[kRsZEnable]), SimpleState(s, kMZWriteEnable),
                         SimpleState(s, kMZFunc));
            for (int k2 = 0; k2 < g_draw_stack_n; k2++) std::fprintf(vf, " %08X", g_draw_stack[k2]);
            std::fprintf(vf, "\n");
            if (pk_.draw_node >= 0x10000 && pk_.draw_node < 0x4000000) {
                std::fprintf(vf, "node %08X", pk_.draw_node);
                for (uint32_t o = 0; o < 0x60; o += 4) std::fprintf(vf, " %08X", kernel::R32(pk_.draw_node + o));
                std::fprintf(vf, "\n");
            }
            for (int m : {256, 2, 3}) {
                std::fprintf(vf, "m%d", m);
                for (float x : s.transforms[size_t(m)]) std::fprintf(vf, " %.9g", x);
                std::fprintf(vf, "\n");
            }
            std::fprintf(vf, "vp %u %u %u %u %.9g %.9g zscale %.9g\n", s.viewport.x, s.viewport.y, s.viewport.w,
                         s.viewport.h, s.viewport.min_z, s.viewport.max_z, s.zscale);
            for (uint32_t v = 0; v < nv; v++) {
                float p[3];
                std::memcpy(p, pb.src + size_t(v) * pb.stride + pe.offset, 12);
                std::fprintf(vf, "v %.9g %.9g %.9g\n", p[0], p[1], p[2]);
            }
            if (a.index_src && a.index_count) {
                std::fprintf(vf, "i %u %d", a.index_count, a.base_vertex);
                for (uint32_t k2 = 0; k2 < a.index_count; k2++)
                    std::fprintf(vf, " %u", a.index16 ? uint32_t(reinterpret_cast<const uint16_t*>(a.index_src)[k2])
                                                       : reinterpret_cast<const uint32_t*>(a.index_src)[k2]);
                std::fprintf(vf, "\n");
            }
            std::fflush(vf);
        }
    }
    if (!prog && !a.pretransformed) {
        float wv[16], wvp[16], full[16];
        MatMul(s.transforms[256].data(), s.transforms[2].data(), wv);
        // light added over what is drawn, nearer the eye (the pipeline's depth offset, above): the view scaled towards
        // the eye by 1 - pull lands on the same pixels with only the projection's depth term divided by it, so that
        // term alone changes and the layer's x, y and w stay bit for bit what they are without it
        float proj[16];
        std::memcpy(proj, s.transforms[3].data(), sizeof(proj));
        if (eye_pull > 0) proj[14] /= 1.0f - eye_pull;
        MatMul(wv, proj, wvp);
        const auto& v = s.viewport;
        float sx = float(v.w) / gw, sy = float(v.h) / gh;
        // half a console pixel right and down: its pixel centres are whole coordinates (gpu/shaders.cpp)
        float ox = (2.0f * v.x + v.w + 1.0f) / gw - 1, oy = 1 - (2.0f * v.y + v.h + 1.0f) / gh;
        float vpm[16] = {sx, 0, 0, 0, 0, sy, 0, 0, 0, 0, v.max_z - v.min_z, 0, ox, oy, v.min_z, 1};
        MatMul(wvp, vpm, full);
        Transpose(full, c.wvp);
        Transpose(wv, c.wv);
        float n[16] = {};
        // (in a picture between the ticks the world may be stretched a little, its normals' own is not)
        auto normals = [&](size_t m, const float* own, float* out) {
            float nwv[16];
            if (s.normal_worlds >> m & 1) MatMul(s.normal_world[m].data(), s.transforms[2].data(), nwv), own = nwv;
            InverseTranspose3x3(own, out);
        };
        normals(0, wv, n);
        Transpose(n, c.wvn);
        if (fk.blend) {
            for (int m = 0; m < 4; m++) {
                float wvm[16], nm[16] = {};
                MatMul(s.transforms[256 + size_t(m)].data(), s.transforms[2].data(), wvm);
                Transpose(wvm, c.wvb[m]);
                normals(size_t(m), wvm, nm);
                Transpose(nm, c.wvbn[m]);
            }
            float pvm[16];
            MatMul(proj, vpm, pvm);
            Transpose(pvm, c.pv);
        }
        for (int t = 0; t < 4; t++) Transpose(s.transforms[16 + size_t(t)].data(), c.tm[t]);
        // lights in view space, the material and the ambient colour
        std::memcpy(c.mat, s.material.data(), sizeof(float) * 16);
        c.mat[4][0] = s.material[16];
        Color(s.rs[kRsAmbient], c.amb);
        for (int i = 0; i < 8; i++)
            if ((fk.types >> (i * 2)) & 3) LightToView(s.lights[size_t(i)], s.transforms[2].data(), c.lt[i]);
    }
    VkDeviceSize vc;
    if (points && !prog) {   // the point sizes for PointHlsl, in registers fixed function leaves unused
        auto v = s.vsc;
        float vh = s.viewport.h > 0 ? float(s.viewport.h) : float(gh);
        float mx = Bits(s.rs[kRsPointSizeMax]);
        if (!(mx > 0)) mx = 64.0f;
        v[190] = {Bits(s.rs[kRsPointSize]), Bits(s.rs[kRsPointSizeMin]), std::min(mx, point_max_ / c.surf[3]),
                  s.rs[kRsPointScaleEnable] ? 1.0f : 0.0f};
        v[191] = {Bits(s.rs[kRsPointScaleA]), Bits(s.rs[kRsPointScaleB]), Bits(s.rs[kRsPointScaleC]), vh};
        vc = UploadReused(vc_reuse_, v.data(), sizeof(v), ringAlign_);
    } else {
        vc = UploadReused(vc_reuse_, s.vsc.data(), sizeof(s.vsc), ringAlign_);
    }
    QuadSnap(s, a, count, quad, rt ? rt->samples : ds ? ds->samples : 1, c);
    bool id_opaque = !a.pretransformed && k.zen && k.zwrite && !k.blend && a.topology == Topology::Triangles &&
                     rt && rt->gw >= 640;
    bool id_dumping = !dump_dir_.empty() && presents_ + 1 >= dump_from_ && presents_ + 1 < dump_from_ + dump_count_;
    if (IdViewMode() == 2 && id_dumping) {   // only while a burst dumps: the game looks as usual otherwise
        // NGB_D3D_IDVIEW=2: only the opaque 3D draws, each writing its number (the frame's opaque draws counted
        // from 1); the rest skipped, so nothing blends over the numbers. With a dump running, each number's draw
        // goes to dump_dir/ids_<frame>.txt.
        if (!id_opaque) return;
        uint32_t n = ++id_count_;
        c.qsnap[2] = -1.0f;
        c.qsnap[3] = float(n);
        {
            if (id_file_frame_ != presents_ + 1) {
                if (id_file_) std::fclose(id_file_);
                id_file_ = std::fopen((dump_dir_ + "/ids_" + std::to_string(presents_ + 1) + ".txt").c_str(), "w");
                id_file_frame_ = presents_ + 1;
            }
            if (id_file_) {
                std::fprintf(id_file_, "%u piece %08X chunk %d tex %08X n %u", n, pk_.draw_node, pk_.chunk_slot,
                             s.textures[0], count);
                if (pk_.draw_node >= 0x10000 && pk_.draw_node < 0x4000000)
                    for (uint32_t o = 0; o < 0x20; o += 4) std::fprintf(id_file_, " %08X", kernel::R32(pk_.draw_node + o));
                std::fprintf(id_file_, "\n");
            }
        }
    } else if (IdView() && id_opaque) {
        // NGB_D3D_IDVIEW: one of 24 hues by the map piece and texture (or the draw's vertex buffer), the same every
        // frame; the legend, each colour's draws, goes to the log every 5 s
        uint32_t piece = pk_.draw_node, tex = s.textures[0];
        uint32_t key = piece ? piece * 2654435761u ^ tex * 40503u : uint32_t(s.streams[0].vb) * 2654435761u ^ tex;
        uint32_t idx = (key >> 7) % 24;
        c.qsnap[2] = float(idx + 1);
        static std::map<uint32_t, std::string> legend;
        static uint32_t last = 0;
        char line[160];
        std::snprintf(line, sizeof line, "piece %08X chunk %d tex %08X n %u", piece, pk_.chunk_slot, tex, count);
        std::string& e = legend[idx];
        if (e.find(line) == std::string::npos && e.size() < 600) e += std::string(e.empty() ? "" : "; ") + line;
        if (presents_ - last >= 300) {
            last = presents_;
            static const char* names[24] = {"red", "red-orange", "orange", "amber", "yellow", "lime", "yellow-green",
                                            "green", "green2", "spring", "mint", "teal", "cyan", "sky", "azure",
                                            "blue", "deep blue", "indigo", "violet", "purple", "magenta", "pink",
                                            "rose", "crimson"};
            std::fprintf(stderr, "[IDVIEW] frame %u legend:\n", presents_);
            for (auto& [i, t] : legend) std::fprintf(stderr, "[IDVIEW]   %2u %-12s %s\n", i + 1, names[i], t.c_str());
            std::fflush(stderr);
            legend.clear();
        }
    }
    VkDeviceSize dc = UploadReused(dc_reuse_, &c, sizeof(c), ringAlign_);

    // the vertices and indices
    VkDeviceSize voff[16];
    for (uint32_t b = 0; b < a.buffer_count; b++) voff[b] = Upload(a.buffers[b].src, a.buffers[b].bytes, 16);
    VkDeviceSize ioff = 0;
    uint32_t ibytes = a.index_count * (a.index16 ? 2 : 4);
    if (a.index_count) ioff = Upload(a.index_src, ibytes, 4);
    // an upload since the constants (theirs included) started the ring over: what they lie in is written over,
    // so again (the two from copies: UploadReused keeps its own)
    if (vc_reuse_.epoch != ring_epoch_ || dc_reuse_.epoch != ring_epoch_) {
        std::vector<uint8_t> vbytes = vc_reuse_.bytes;
        vc = UploadReused(vc_reuse_, vbytes.data(), vbytes.size(), ringAlign_);
        dc = UploadReused(dc_reuse_, &c, sizeof(c), ringAlign_);
    }

    // record: the uploads above may have submitted, so everything is set after them
    BeginRendering(rt, ds);
    d_.vkCmdBindPipeline(cmd_, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
    VkDescriptorBufferInfo bvc{ring_, vc, sizeof(s.vsc)}, bdc{ring_, dc, sizeof(c)};
    VkDescriptorImageInfo img[4], smp[4];
    for (int i = 0; i < 4; i++) {
        VkImageView v = views[i];
        if (!v) v = info[i].kind == kTexCube ? nullcube_.view : null2d_.view;
        img[i] = {VK_NULL_HANDLE, v,
                  info[i].shadow ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        if (!views[i]) img[i].imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        VkSampler sampler=glow_pass && i==0 ? glow_soft_sampler_ : Sampler(s,i,info[i]);
        smp[i] = {sampler, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED};
    }
    VkWriteDescriptorSet w[10] = {};
    for (int i = 0; i < 10; i++) {
        w[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        w[i].dstBinding = uint32_t(i);
        w[i].descriptorCount = 1;
        if (i < 2) {
            w[i].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            w[i].pBufferInfo = i == 0 ? &bvc : &bdc;
        } else if (i < 6) {
            w[i].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE;
            w[i].pImageInfo = &img[i - 2];
        } else {
            w[i].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER;
            w[i].pImageInfo = &smp[i - 6];
        }
    }
    if (!PushSet(10, w)) return;

    // the viewport covers the target (the title's viewport is in the shader), upside down for
    // Direct3D's clip space; the scissor clips to the title's viewport and scissor
    const Image& any = rt ? rt->img : ds->img;
    VkViewport vpt{0, float(any.h), float(any.w), -float(any.h), 0, 1};
    d_.vkCmdSetViewport(cmd_, 0, 1, &vpt);
    float sx = float(any.w) / gw, sy = float(any.h) / gh;
    int x0 = int(s.viewport.x * sx), y0 = int(s.viewport.y * sy);
    int x1 = int((s.viewport.x + s.viewport.w) * sx), y1 = int((s.viewport.y + s.viewport.h) * sy);
    if (s.scissor_count) {
        x0 = std::max(x0, int(s.scissors[0] * sx));
        y0 = std::max(y0, int(s.scissors[1] * sy));
        x1 = std::min(x1, int(s.scissors[2] * sx));
        y1 = std::min(y1, int(s.scissors[3] * sy));
    }
    if (hud_clip1 > 0) {
        x0 = std::max(x0, int(std::floor(hud_clip0 * sx)));
        x1 = std::min(x1, int(std::ceil(hud_clip1 * sx)));
    }
    if (hud_clipy1 > 0) {
        y0 = std::max(y0, int(std::floor(hud_clipy0 * sy)));
        y1 = std::min(y1, int(std::ceil(hud_clipy1 * sy)));
    }
    x0 = std::clamp(x0, 0, int(any.w));
    y0 = std::clamp(y0, 0, int(any.h));
    x1 = std::clamp(x1, x0, int(any.w));
    y1 = std::clamp(y1, y0, int(any.h));
    VkRect2D sc{{x0, y0}, {uint32_t(x1 - x0), uint32_t(y1 - y0)}};
    static int logn = std::getenv("NGB_D3D_LOGDRAWS") ? std::atoi(std::getenv("NGB_D3D_LOGDRAWS")) : 0;
    if (logn > 0) {
        logn--;
        std::fprintf(stderr, "[D3D] draw prim %u count %u regs %04X pre %d prog %d buffers %u index %u target %ux%u "
                     "viewport %u %u %u %u scissor %d %d %d %d c58 %g %g %g c59 %g %g %g\n", prim, count, a.regs,
                     a.pretransformed, prog, a.buffer_count, a.index_count, any.w, any.h, s.viewport.x, s.viewport.y,
                     s.viewport.w, s.viewport.h, x0, y0, x1, y1, s.vsc[58][0], s.vsc[58][1], s.vsc[58][2], s.vsc[59][0],
                     s.vsc[59][1], s.vsc[59][2]);
        for (int r = 0; r < 16; r++)
            if ((a.regs >> r) & 1) {
                const VertexElement& e = a.elements[size_t(r)];
                const VertexBuffer& vb = a.buffers[e.buffer];
                std::fprintf(stderr, "      v%d fmt %u buf %u off %u stride %u:", r, e.format, e.buffer, e.offset, vb.stride);
                if (vb.src && (e.format == 2 || e.format == 6 || e.format == 16))
                    for (int k2 = 0; k2 < (e.format == 2 ? 4 : e.format == 6 ? 3 : 2); k2++) {
                        float f;
                        std::memcpy(&f, vb.src + e.offset + 4 * k2, 4);
                        std::fprintf(stderr, " %g", f);
                    }
                std::fprintf(stderr, "\n");
            }
    }
    d_.vkCmdSetScissor(cmd_, 0, 1, &sc);
    float bf[4];
    Color(SimpleState(s, kMBlendColor), bf);
    d_.vkCmdSetBlendConstants(cmd_, bf);
    d_.vkCmdSetStencilReference(cmd_, VK_STENCIL_FACE_FRONT_AND_BACK, SimpleState(s, kMStencilRef) & 0xFF);
    if (k.has_ds & kDsDynamicBias)
        d_.vkCmdSetDepthBias(cmd_, float(k.zbias + pull_steps), 0.0f, k.zslope + pull_slope);
    if (Lines(k))   // D3DRS_LINEWIDTH, in the game's pixels: at the target's scale (the streaks' NGB_SPARK_WIDTH)
        d_.vkCmdSetLineWidth(cmd_, wide_lines_ ? std::clamp(Bits(s.rs[kRsLineWidth]) * sx *
                                                            (Bits(s.rs[kRsLineWidth]) > 1.0f ? SparkWidth() : 1.0f),
                                                            1.0f, line_max_) : 1.0f);

    VkBuffer bufs[16];
    for (uint32_t b = 0; b < a.buffer_count; b++) bufs[b] = ring_;
    if (a.buffer_count) d_.vkCmdBindVertexBuffers(cmd_, 0, a.buffer_count, bufs, voff);
    uint32_t visq = ~0u;   // in a visibility test: counted, in console pixels (render scale and samples out)
    if (vis_on_ && vis_pool_[slot_] && vis_q_[slot_].size() < kVisQueries) {
        visq = uint32_t(vis_q_[slot_].size());
        vis_q_[slot_].push_back({vis_test_, sx * sy * float(rt ? rt->samples : ds->samples)});
        d_.vkCmdBeginQuery(cmd_, vis_pool_[slot_], visq, shared_ ? VK_QUERY_CONTROL_PRECISE_BIT : 0);
    }
    if (a.index_count) {
        d_.vkCmdBindIndexBuffer(cmd_, ring_, ioff, a.index16 ? VK_INDEX_TYPE_UINT16 : VK_INDEX_TYPE_UINT32);
        d_.vkCmdDrawIndexed(cmd_, a.index_count, 1, 0, a.base_vertex, 0);
    } else {
        d_.vkCmdDraw(cmd_, a.draw_count, 1, 0, 0);
    }
    if (visq != ~0u) d_.vkCmdEndQuery(cmd_, vis_pool_[slot_], visq);
    if (rt && ContinuousGlowEnabled()) ApplyContinuousGlow(s,a,count,*rt,c);
    // NGB_D3D_STEP=frame,every: the target after every so many draws of that frame
    static int step_every = -1;
    if (step_every == -1) {
        step_every = 25;
        if (const char* e = std::getenv("NGB_D3D_STEP")) std::sscanf(e, "%d,%d", &g_step_frame, &step_every);
    }
    static bool trace_pre_only = std::getenv("NGB_TRACE_PRE") != nullptr;   // only screen-space draws
    if (trace_ && rt && rt->gw == 512 && rt->gh == 512 && from_target[0]) trace_pic_until_ = presents_ + 4;
    static uint32_t trace_last_rt = 0;
    bool rt_change = s.rt.data != trace_last_rt;
    trace_last_rt = s.rt.data;
    if (trace_ && (!trace_pre_only || a.pretransformed || rt_change)) {
        TextureDesc t0d, t1d;
        bool h0 = s.textures[0] && Describe(s.textures[0], t0d), h1 = s.textures[1] && Describe(s.textures[1], t1d);
        std::fprintf(trace_, "%u %u prim %u n %u pre %d prog %d ps %08X blend %u %X %X %X wm %X z %u%u%X st %u "
                     "rt %08X %ux%u tex0 %08X @%08X %X %ux%u%s tex1 %08X %X tss0 %u %u %u %u|%u %u %u tss1 %u %u %u|%u "
                     "tf %08X modes %08X vs %08X ext %.2f fog %u mode %u col %08X %g..%g d0 %08X signed %u%u%u%u uv %s "
                     "shaders %016llx %016llx light %X spec %g %g %g pow %g csign %X %X %X %X lw %08X "
                     "pt %u %u %g %g %g %u %g %g %g regs %X stk %08X %08X %08X %08X\n",
                     presents_, st_.drawn, prim, count, a.pretransformed, prog, s.ps ? s.ps->handle : 0, k.blend, k.src,
                     k.dst, k.op, k.wmask, k.zen, k.zwrite, k.zfunc, k.sten, s.rt.data, rt ? rt->gw : 0, rt ? rt->gh : 0,
                     s.textures[0], h0 ? t0d.data : 0, h0 ? t0d.format : 0, h0 ? t0d.width : 0, h0 ? t0d.height : 0,
                     from_target[0] ? " (target)" : "", s.textures[1], h1 ? t1d.format : 0, s.tss[0][kTssColorOp],
                     s.tss[0][kTssColorArg1], s.tss[0][kTssColorArg2], s.tss[0][kTssColorArg0], s.tss[0][kTssAlphaOp],
                     s.tss[0][kTssAlphaArg1], s.tss[0][kTssAlphaArg2], s.tss[1][kTssColorOp], s.tss[1][kTssColorArg1],
                     s.tss[1][kTssColorArg2], s.tss[1][kTssAlphaOp], s.rs[kRsTextureFactor], s.rs[kRsPsTextureModes],
                     s.vs_handle, c.ext[0], s.rs[kRsFogEnable], s.rs[kRsFogTableMode], s.rs[kRsFogColor],
                     Bits(s.rs[kRsFogStart]), Bits(s.rs[kRsFogEnd]), [&]() -> uint32_t {
                         if (!((a.regs >> 3) & 1)) return 0xFFFFFFFFu;   // no diffuse: none given
                         const VertexElement& e = a.elements[3];
                         uint32_t v = 0;
                         if (e.buffer < a.buffer_count && a.buffers[e.buffer].src)
                             std::memcpy(&v, a.buffers[e.buffer].src + e.offset, 4);
                         return v;
                     }(), (info[0].flags & kTexSigned) != 0, (info[1].flags & kTexSigned) != 0,
                     (info[2].flags & kTexSigned) != 0, (info[3].flags & kTexSigned) != 0,
                     [&]() -> std::string {   // each vertex: x y (u v)
                         std::string o;
                         const VertexElement& pe = a.elements[0];
                         const VertexElement& te = a.elements[9];
                         uint32_t n = 0;
                         if (pe.buffer < a.buffer_count && a.buffers[pe.buffer].stride)
                             n = std::min<uint32_t>(a.buffers[pe.buffer].bytes / a.buffers[pe.buffer].stride, 4);
                         for (uint32_t i = 0; i < n; i++) {
                             float xy[2] = {}, uv[2] = {};
                             std::memcpy(xy, a.buffers[pe.buffer].src + size_t(i) * a.buffers[pe.buffer].stride + pe.offset, 8);
                             if (((a.regs >> 9) & 1) && te.buffer < a.buffer_count && a.buffers[te.buffer].src)
                                 std::memcpy(uv, a.buffers[te.buffer].src + size_t(i) * a.buffers[te.buffer].stride + te.offset, 8);
                             char b[64];
                             std::snprintf(b, sizeof b, "%s%.0f,%.0f(%.3g,%.3g)", i ? " " : "", xy[0], xy[1], uv[0], uv[1]);
                             o += b;
                         }
                         return o;
                     }().c_str(), (unsigned long long)k.vs, (unsigned long long)k.ps,   // NGB_D3D_SHADERDUMP's names
                     prog ? 0u : MakeFixedKey(s).light, s.material[8], s.material[9], s.material[10], s.material[16],
                     s.tss[0][kTssColorSign] >> 28, s.tss[1][kTssColorSign] >> 28, s.tss[2][kTssColorSign] >> 28,
                     s.tss[3][kTssColorSign] >> 28,   // D3DTSS_COLORSIGN: A R G B signed, bits 0-3
                     s.rs[kRsLineWidth],
                     // points: sprite on, scaling on, size, min, max (D3D's, before the render scale), A B C, the
                     // vertex's attributes (bit 9: texture coordinates 0; #51)
                     s.rs[kRsPointSpriteEnable], s.rs[kRsPointScaleEnable], Bits(s.rs[kRsPointSize]),
                     Bits(s.rs[kRsPointSizeMin]), Bits(s.rs[kRsPointSizeMax]), prim == 1 ? 1u : 0u,
                     Bits(s.rs[kRsPointScaleA]), Bits(s.rs[kRsPointScaleB]), Bits(s.rs[kRsPointScaleC]), a.regs, g_draw_stack_n>0?g_draw_stack[0]:0, g_draw_stack_n>1?g_draw_stack[1]:0, g_draw_stack_n>2?g_draw_stack[2]:0, g_draw_stack_n>3?g_draw_stack[3]:0);
    }
    if (int(presents_) == g_step_frame)
        std::fprintf(stderr, "[STEP] %u prim %u count %u pre %d prog %d ps %08X blend %u %X %X op %X wmask %X zen %u "
                     "zw %u zf %X sten %u cull %X front %X tex %08X %08X rt %08X ds %08X idx %u\n", st_.drawn, prim, count,
                     a.pretransformed, prog, s.ps ? s.ps->handle : 0, k.blend, k.src, k.dst, k.op, k.wmask, k.zen,
                     k.zwrite, k.zfunc, k.sten, s.rs[kRsCullMode], s.rs[kRsFrontFace], s.textures[0], s.textures[1],
                     s.rt.data, ds ? s.zs.data : 0, a.index_count);
    if (int(presents_) == g_step_frame) {
        TextureDesc d0;
        bool h0 = s.textures[0] && Describe(s.textures[0], d0);
        if (h0 && !dump_dir_.empty() && st_.drawn <= 40 && !from_target[0]) {
            char name[64];
            std::snprintf(name, sizeof(name), "step_%05u_%04u_tex0", presents_, st_.drawn);
            const uint32_t* pal = d0.format == 0x0B && s.palettes[0]
                ? static_cast<const uint32_t*>(HostPtr(ResourceDataOf(s.palettes[0]))) : nullptr;
            DumpTexture(d0, Format(d0.format), static_cast<const uint8_t*>(HostPtr(d0.data)), pal, dump_dir_.c_str(), name);
        }
        std::fprintf(stderr, "       rt format %08X zs format %08X tfactor %08X\n", s.rt.format, s.zs.format, s.rs[kRsTextureFactor]);
        std::fprintf(stderr, "       regs %04X light %u tss0 cop %u %u %u aop %u %u %u tci %u | tex0 fmt %X %ux%u lin %d view %d "
                     "tss1 cop %u | ps prog %d texmodes %X\n", a.regs, s.rs[kRsLighting], s.tss[0][kTssColorOp],
                     s.tss[0][kTssColorArg1], s.tss[0][kTssColorArg2], s.tss[0][kTssAlphaOp], s.tss[0][kTssAlphaArg1],
                     s.tss[0][kTssAlphaArg2], s.tss[0][kTssTexCoordIndex], h0 ? d0.format : 0, h0 ? d0.width : 0,
                     h0 ? d0.height : 0, h0 ? d0.linear : 0, views[0] != VK_NULL_HANDLE ? (from_target[0] ? 2 : 1) : 0, s.tss[1][kTssColorOp],
                     s.ps != nullptr, s.rs[kRsPsTextureModes]);
        if (info[0].shadow) {
            std::fprintf(stderr, "       tss0 raw:");
            for (int j = 0; j < 32; j++) std::fprintf(stderr, " %X", s.tss[0][j]);
            std::fprintf(stderr, "\n       tfactor %08X psmodes %08X\n", s.rs[kRsTextureFactor], s.rs[kRsPsTextureModes]);
            std::fprintf(stderr, "       shadow: func %X (vk %u) tex0 data %08X shadow %d viewport %u %u %u %u zscale %g\n",
                         s.rs[kRsShadowFunc], unsigned(Cmp(s.rs[kRsShadowFunc])), h0 ? d0.data : 0, info[0].shadow,
                         s.viewport.x, s.viewport.y, s.viewport.w, s.viewport.h, s.zscale);
            static uint32_t dumped_frame;
            if (!dump_dir_.empty() && dumped_frame != presents_) {
                dumped_frame = presents_;
                auto tit = FindRead(uint64_t(d0.data & 0x7FFFFFFFu) << 1 | 1);
                if (tit != targets_.end()) {
                    char name[64];
                    std::snprintf(name, sizeof(name), "step_%05u_%04u_shadowmap", presents_, st_.drawn);
                    Dump(tit->second, name);
                    // rendering is over now: the draw's state is re-bound by the next draw
                }
            }
        }
        if (!prog) {
            std::fprintf(stderr, "       fixed light %X types %X enable %X ambient %08X mat d %g %g %g a %g %g %g e %g %g %g\n",
                         fk.light, fk.types, s.light_enable, s.rs[kRsAmbient], s.material[0], s.material[1], s.material[2],
                         s.material[4], s.material[5], s.material[6], s.material[12], s.material[13], s.material[14]);
            for (int i = 0; i < 8; i++)
                if ((fk.types >> (i * 2)) & 3) {
                    float f[26];
                    std::memcpy(f, s.lights[size_t(i)].data(), sizeof f);
                    std::fprintf(stderr, "       light %d type %g dif %g %g %g amb %g %g %g pos %g %g %g dir %g %g %g range %g att %g %g %g\n",
                                 i, f[0], f[1], f[2], f[3], f[9], f[10], f[11], f[13], f[14], f[15], f[16], f[17], f[18],
                                 f[19], f[21], f[22], f[23]);
                }
        }
        std::fprintf(stderr, "       vs %08X decl:", s.vs_handle);
        for (int r = 0; r < 16; r++)
            if ((a.regs >> r) & 1) {
                const VertexElement& e = a.elements[size_t(r)];
                uint32_t first = 0;
                if (a.buffers[e.buffer].src) std::memcpy(&first, a.buffers[e.buffer].src + e.offset, 4);
                std::fprintf(stderr, " v%d fmt %u off %u stride %u decode %X [%08X];", r, e.format, e.offset,
                             a.buffers[e.buffer].stride, unsigned((a.decode >> (4 * r)) & 15), first);
            }
        std::fprintf(stderr, "\n");
    }
    if (int(presents_) == g_step_frame && step_every > 0 && !dump_dir_.empty() && rt && (st_.drawn % step_every) == 0) {
        char name[64];
        std::snprintf(name, sizeof(name), "step_%05u_%04u_%08X", presents_, st_.drawn, s.rt.data);
        Dump(*rt, name);
    }
}

void VulkanBackend::Copy(const Surface& src, const Surface& dst, uint32_t count, const uint8_t* src_rects,
                         const uint8_t* dst_points) {
    if (ContinuousGlowEnabled()) InvalidateContinuousGlow(dst.data);
    Target* a = EnsureTarget(src, false);
    Target* b = EnsureTarget(dst, false);
    if (!a || !b || a == b) return;
    if (b->samples > 1) b->ms_stale = true;          // a copy into it: the plain image's picture, for MSAA too
    EndRendering();
    Barrier(a->img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    Barrier(b->img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    std::vector<VkImageBlit> rs;
    auto add = [&](int x0, int y0, int x1, int y1, int dx, int dy) {
        VkImageBlit r{};
        r.srcSubresource = r.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        float sa = float(a->img.w) / a->gw, sb = float(b->img.w) / b->gw;
        r.srcOffsets[0] = {int(x0 * sa), int(y0 * sa), 0};
        r.srcOffsets[1] = {int(x1 * sa), int(y1 * sa), 1};
        r.dstOffsets[0] = {int(dx * sb), int(dy * sb), 0};
        r.dstOffsets[1] = {int((dx + x1 - x0) * sb), int((dy + y1 - y0) * sb), 1};
        rs.push_back(r);
    };
    if (count && src_rects) {
        for (uint32_t i = 0; i < count; i++) {
            int32_t r[4], p[2];
            std::memcpy(r, src_rects + i * 16, 16);
            if (dst_points) std::memcpy(p, dst_points + i * 8, 8);
            int x0 = r[0], y0 = r[1], x1 = r[2], y1 = r[3];
            int dx = dst_points ? p[0] : x0;
            int dy = dst_points ? p[1] : y0;
            add(x0, y0, x1, y1, dx, dy);
        }
    } else {
        add(0, 0, int(std::min(a->gw, b->gw)), int(std::min(a->gh, b->gh)), 0, 0);
    }
    d_.vkCmdBlitImage(cmd_, a->img.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, b->img.image,
                      VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, uint32_t(rs.size()), rs.data(), VK_FILTER_LINEAR);
    b->drawn = true;
    NativeDrawn(b);
    b->split_due = true;
}

void VulkanBackend::Dump(Target& t, const char* name) {
    EndRendering();
    VkBuffer buf;
    VmaAllocation mem;
    VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bci.size = VkDeviceSize(t.img.w) * t.img.h * 4;
    bci.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VmaAllocationCreateInfo aci{};
    aci.usage = VMA_MEMORY_USAGE_AUTO;
    aci.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    VmaAllocationInfo info;
    if (vmaCreateBuffer(vma_, &bci, &aci, &buf, &mem, &info) != VK_SUCCESS) return;
    Barrier(t.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    VkBufferImageCopy c{};
    c.imageSubresource = {t.img.depth ? VK_IMAGE_ASPECT_DEPTH_BIT : VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    c.imageExtent = {t.img.w, t.img.h, 1};
    d_.vkCmdCopyImageToBuffer(cmd_, t.img.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buf, 1, &c);
    Submit();
    char path[1024];
    if (name)
        std::snprintf(path, sizeof(path), "%s/%s.ppm", dump_dir_.c_str(), name);
    else
        std::snprintf(path, sizeof(path), "%s/frame_%05u%s.ppm", dump_dir_.c_str(), presents_,
                      !replay_ ? "" : replay_index_ == 1 ? "i" : replay_index_ == 2 ? "i2" : replay_index_ == 3 ? "i3" : "i4");
    if (FILE* f = std::fopen(path, "wb")) {
        std::fprintf(f, "P6\n%u %u\n255\n", t.img.w, t.img.h);
        const uint8_t* p = static_cast<const uint8_t*>(info.pMappedData);
        std::vector<uint8_t> row(size_t(t.img.w) * 3);
        for (uint32_t y = 0; y < t.img.h; y++) {
            for (uint32_t x = 0; x < t.img.w; x++) {
                const uint8_t* q = p + (size_t(y) * t.img.w + x) * 4;   // B G R A, or a depth value
                if (t.img.depth) {
                    // debugging: the depth as grey (24-bit fixed point in the low bits, or a float)
                    uint32_t v;
                    std::memcpy(&v, q, 4);
                    float z;
                    if (t.img.format == VK_FORMAT_D32_SFLOAT_S8_UINT) std::memcpy(&z, q, 4);
                    else z = float(v & 0xFFFFFF) / 16777215.0f;
                    row[x * 3] = row[x * 3 + 1] = row[x * 3 + 2] = uint8_t(std::min(255.0f, z * 255.0f));
                    continue;
                }
                row[x * 3] = q[2];
                row[x * 3 + 1] = q[1];
                row[x * 3 + 2] = q[0];
            }
            std::fwrite(row.data(), 1, row.size(), f);
        }
        std::fclose(f);
        static bool alpha = std::getenv("NGB_D3D_DUMP_ALPHA") != nullptr;   // debugging: the alpha too, as PGM
        if (alpha && !t.img.depth) {
            std::string ap = std::string(path) + ".alpha.pgm";
            if (FILE* g = std::fopen(ap.c_str(), "wb")) {
                std::fprintf(g, "P5\n%u %u\n255\n", t.img.w, t.img.h);
                const uint8_t* q = static_cast<const uint8_t*>(info.pMappedData);
                for (size_t i = 0; i < size_t(t.img.w) * t.img.h; i++) std::fputc(q[i * 4 + 3], g);
                std::fclose(g);
            }
        }
    }
    vmaDestroyBuffer(vma_, buf, mem);
}

// Where a HUD element keeps to, by its box (guest pixels): about the middle when it is about the middle
// (subtitles, a message box), else the nearer side (the health bar and karma left, a prompt right, the breath
// bar at its side); the top when it starts near the top (the health bar, with the karma window open below it
// too), the bottom when it ends near the bottom, else the middle (on a narrower screen).
static void hud_side(float x0, float x1, float y0, float y1, float w, float h, float& ax, float& ay) {
    float cx = (x0 + x1) / 2;
    ax = std::fabs(cx - w / 2) < w * 0.12f ? w / 2 : cx < w / 2 ? 0.0f : w;
    bool top = y0 < h * 0.25f, bottom = y1 > h * 0.75f;
    // along the top, by the edge it starts from: the health bar grown long (its middle near the screen's, #219)
    // still the left's -- near one edge, much farther from the other (what is about the middle is as far from both)
    float gl = std::max(x0, 0.0f), gr = std::max(w - x1, 0.0f);   // (what reaches past both sides: about the middle)
    if (ax == w / 2 && top && !bottom) ax = gl < w * 0.15f && gl * 2 < gr ? 0.0f : gr < w * 0.15f && gr * 2 < gl ? w : ax;
    ay = top && !bottom ? 0.0f : bottom && !top ? h : h / 2;
}

// A picture over play (HudPlace): not a tall gauge, taller than 30% of the height
static bool hud_picture(float x0, float x1, float y0, float y1, float w, float h) {
    return y1 - y0 > h * 0.3f && x1 - x0 >= w * 0.1f;
}

// A tall gauge at a side (the breath bar under water), or a piece in its column (its caps, its fill however
// low): an element of its own, never one with a window drawn over it (karma's, which reaches down over the
// bar's top -- together they spanned the screen's height and kept to its middle, the whole HUD moving).
static bool hud_gauge_piece(float x0, float x1, float y0, float y1, float w, float h, float gx0, float gx1,
                            float gy0, float gy1) {
    if (y1 - y0 > h * 0.15f && x1 - x0 < w * 0.1f) return true;
    return gx1 > gx0 && x0 >= gx0 - 4 && x1 <= gx1 + 4 && y0 >= gy0 - 14 && y1 <= gy1 + 14;
}

// A HUD piece in play: the side of the element it was part of the frame before (the smallest whose box holds
// its middle); a piece new this frame, along the top by its own box (the health bar as it appears), else
// about the middle until the next frame groups it.
void VulkanBackend::HudPlace(float x0, float x1, float y0, float y1, float w, float h, float& ax, float& ay, bool glow) {
    hud_known_ = false;
    hud_bottom_ = false;
    hud_edge_ = -1;
    hud_bottom_y_ = -1;
    // a screen of panels drawn over the game (a chapter's clear, an item's picture) whole, about the middle, as
    // a 2D screen
    float cx = (x0 + x1) / 2, cy = (y0 + y1) / 2, best = 1e30f;
    if (covered_now_ || (item_backdrop_ && ngb_pc_setting(53))) {   // over an opaque cover (an item's screen) -- or
        // its backdrop as it fades in, with Menus and Screens Corrected: no game, no HUD, the screen's art whole
        ax = w / 2;
        ay = h / 2;
        return;
    }
    // a picture over play, taller than the HUD's pieces (the karma window's, the tallest, 134): the Talisman of
    // Rebirth's, about the middle and breaking to the corners (#219) -- as drawn, never an element's
    if (hud_picture(x0, x1, y0, y1, w, h)) {
        ax = w / 2;
        ay = h / 2;
        return;
    }
    // what is as wide as the screen or wider, as drawn: an item's or a tip's screen fading in or out over play, before
    // its cover is opaque -- its lines across the screen (-0.5 to 719.5: by the rule along the top, nearer the left
    // edge, so the left corner's) and its band of scrolling kanji (each piece wider than the screen, the bottom's) were
    // narrowed toward a side for those frames, #287. No piece of the HUD is that wide.
    if (x1 - x0 >= w - 1) {
        ax = w / 2;
        ay = h / 2;
        return;
    }
    // The two rules below (a picture's words, a panel's labels) skip what is in an element of the frame before kept
    // to a top corner from the screen's edge, and no larger than the karma window: the window and the health bar.
    // The Talisman of Rebirth's picture and flash, about the middle and as large as a panel, reach over the window,
    // and its figures were drawn as the picture's, apart from its words (#219); a panel's own labels start further in.
    // (The health bar at its longest with the window is two thirds of the width: with a limit of 60%, the window
    // split again on a revival late in the story, #219.)
    bool sided = false;
    for (const HudElem& e : hud_elems_)
        if (!e.gauge && e.ay == 0.0f && (e.ax == 0.0f ? e.x0 < w * 0.1f : e.ax == w && e.x1 > w * 0.9f) &&
            e.x1 - e.x0 < w * 0.8f && e.y1 < h * 0.5f &&
            cx >= e.x0 && cx <= e.x1 && cy >= e.y0 && cy <= e.y1)
            sided = true;
    // what is on a picture about the middle (hud_picture_boxes_: a window's words) with it
    for (const HudBox& p : hud_picture_boxes_)
        if (!sided && cx >= p.x0 && cx <= p.x1 && cy >= p.y0 && cy <= p.y1) {
            ax = w / 2;
            ay = h / 2;
            return;
        }
    // what is inside a panel screen's panel (its labels and figures, wherever in it) about the middle with it;
    // the HUD around it (the health bar, karma, prompts) where it is
    if (hud_panel_ && !sided && cx >= hud_panel_box_.x0 - 8 && cx <= hud_panel_box_.x1 + 8 &&
        cy >= hud_panel_box_.y0 - 8 && cy <= hud_panel_box_.y1 + 8) {
        ax = w / 2;
        ay = h / 2;
        return;
    }
    // a gauge's pieces to the gauge's element, the rest to the others: a gauge piece is tall, or one of the
    // frame before's gauge pieces (its fill shrinks slowly), or new in a gauge's column where no other
    // element is (a window sliding across the column is not the gauge's)
    bool gauge = hud_gauge_piece(x0, x1, y0, y1, w, h, 0, 0, 0, 0);
    for (const HudBox& g : hud_gauge_boxes_)
        if (!gauge && std::fabs(g.x0 - x0) <= 3 && std::fabs(g.x1 - x1) <= 3 && std::fabs(g.y0 - y0) <= 3 &&
            std::fabs(g.y1 - y1) <= 3)
            gauge = true;
    if (!gauge) {
        bool column = false, other = false;
        for (const HudElem& e : hud_elems_) {
            if (e.gauge && hud_gauge_piece(x0, x1, y0, y1, w, h, e.x0, e.x1, e.y0, e.y1)) column = true;
            if (!e.gauge && cx >= e.x0 - 2 && cx <= e.x1 + 2 && cy >= e.y0 - 2 && cy <= e.y1 + 2) other = true;
        }
        gauge = column && !other;
    }
    // (never a picture's element kept to a side's middle, which a piece of the HUD is not -- the Talisman of
    // Rebirth's, sliding in from the left, was the smallest around the karma window's lower lines and took them to
    // its own height, apart from "Karma", #219. The karma window is as large, but kept to the top)
    const HudElem* hit = nullptr;
    for (const HudElem& e : hud_elems_) {
        if (e.gauge != gauge || (e.ay != 0.0f && hud_picture(e.x0, e.x1, e.y0, e.y1, w, h))) continue;
        if (cx < e.x0 - 2 || cx > e.x1 + 2 || cy < e.y0 - 2 || cy > e.y1 + 2) continue;
        float area = (e.x1 - e.x0) * (e.y1 - e.y0);
        if (area < best) { best = area; hit = &e; }
    }
    if (!hit)   // an element come back (a prompt shown again): where it was within the last half minute
        for (const HudElem& e : hud_memory_) {
            if (e.gauge != gauge || (e.ay != 0.0f && hud_picture(e.x0, e.x1, e.y0, e.y1, w, h))) continue;
            if (cx < e.x0 - 2 || cx > e.x1 + 2 || cy < e.y0 - 2 || cy > e.y1 + 2) continue;
            float area = (e.x1 - e.x0) * (e.y1 - e.y0);
            if (area < best) { best = area; hit = &e; }
        }
    if (hit) {
        hud_bottom_ = hit->ay == h && !hit->gauge;
        ax = hit->ax;
        ay = hit->ay;
        hud_known_ = true;
        hud_edge_ = ax == 0.0f ? (tl_held_ok_ && TlHeldElem(*hit) ? std::max(tl_held_, 0.0f) : hit->edge)
                  : ax == w ? hit->edge : -1;
        hud_bottom_y_ = hit->y1;
        return;
    }
    hud_side(x0, x1, y0, y1, w, h, ax, ay);
    // a prompt new this frame (Interact: not seen in the last half minute), at the bottom by a side: as HudGroup will
    // group it at the frame's end -- with this frame's pieces of it so far, each keeping the side, edge and bottom
    // the first was given -- so it is drawn from its first frame as from the next (it showed full size for a frame)
    if (y0 > h * 0.5f && !gauge) {
        float u0 = x0, u1 = x1, v0 = y0, v1 = y1;
        for (const HudBox& b : hud_boxes_)
            if (b.at >= last3d_now_ && b.x1 >= x0 - 10 && b.x0 <= x1 + 10 && b.y1 >= y0 - 14 && b.y0 <= y1 + 14) {
                u0 = std::min(u0, b.edge >= 0 ? std::min(b.x0, b.edge) : b.x0);
                u1 = std::max(u1, b.edge >= 0 ? std::max(b.x1, b.edge) : b.x1);
                v0 = std::min(v0, b.y0);
                v1 = std::max(v1, b.bottom >= 0 ? std::max(b.y1, b.bottom) : b.y1);
            }
        float bx = w / 2, by = h / 2;
        hud_side(u0, u1, v0, v1, w, h, bx, by);
        const float ucx = (u0 + u1) / 2;   // (by a side, not just off the middle: a centred line's first words are not one)
        if (by == h && bx != w / 2 && !hud_picture(u0, u1, v0, v1, w, h) &&
            (bx == 0.0f ? ucx <= w * 0.35f : ucx >= w * 0.65f)) {
            ax = bx;
            ay = by;
            hud_bottom_ = true;
            hud_edge_ = ax == 0.0f ? u0 : u1;
            hud_bottom_y_ = v1;
            return;
        }
    }
    if (y1 >= h * 0.3f) ax = w / 2;
    // (an element new this frame, not grouped yet: its outer edge so far -- this frame's pieces before this one that
    // touch it -- so its pieces keep together on its first frame too, as from the next)
    // (each box keeps the edge it was given, so a chain of pieces drawn one after another shares the first one's;
    // only the HUD's, drawn after the 3D. Not a light added over it: the count beside the explosive arrow, drawn after
    // the glow, stood by the glow's edge for its first frame. Lights alone, a glowing word's letters, keep together)
    float e0 = x0, e1 = x1;
    if (ax == 0.0f || ax == w)
        for (const HudBox& b : hud_boxes_)
            if ((!b.glow || glow) && b.at >= last3d_now_ && b.x1 >= x0 - 4 && b.x0 <= x1 + 4 && b.y1 >= y0 - 4 && b.y0 <= y1 + 4) {
                e0 = std::min(e0, b.edge >= 0 && ax == 0.0f ? std::min(b.x0, b.edge) : b.x0);
                e1 = std::max(e1, b.edge >= 0 && ax == w ? std::max(b.x1, b.edge) : b.x1);
            }
    // and the element of the frame before it will join at the frame's end, within HudGroup's distances (the karma
    // window, coming in under the health bar, joins the bar's: on its first frame it took its own edge, then the
    // bar's, a jump with HUD Aspect Corrected)
    if ((ax == 0.0f || ax == w) && !gauge)
        for (const HudElem& e : hud_elems_)
            if (!e.gauge && e.ax == ax && !hud_picture(e.x0, e.x1, e.y0, e.y1, w, h) && e.x1 >= x0 - 10 &&
                e.x0 <= x1 + 10 && e.y1 >= y0 - 14 && e.y0 <= y1 + 14) {
                e0 = std::min(e0, ax == 0.0f && tl_held_ok_ && TlHeldElem(e) ? std::max(tl_held_, 0.0f) : e.edge);
                e1 = std::max(e1, e.edge);
            }
    hud_edge_ = ax == 0.0f ? e0 : ax == w ? e1 : -1;
    // (a piece coming in under the bar -- the karma window, sliding in from off the screen, joins the bar's element
    // within a frame or two: its edge from the first)
    if (ax == 0.0f && ay == 0.0f && !gauge && tl_held_ok_ && tl_box_[0] < 1e29f && y0 >= tl_box_[2] &&
        y0 <= tl_box_[3] + 14 && x0 <= tl_box_[0] + 10)
        hud_edge_ = std::max(tl_held_, 0.0f);
    hud_bottom_y_ = y1;
}

// Each frame's end: this frame's HUD pieces into elements -- pieces within a few pixels of each other (the
// letters of a word, a gauge, its caps and the words under it), together -- each with its side.
void VulkanBackend::HudGroup(float w, float h) {
    hud_boxes_prev_.assign(hud_boxes_.begin(), hud_boxes_.end());   // (all of them: those before the 3D too, same_quad)
    // (the HUD's: what was drawn after the 3D, in the frames of the last two seconds that drew some -- not the frame
    // before's alone: through a weapon's load the frames are not play's, the held picture's or the long wait's, and the
    // first frame after it matched none of theirs, without its blur's place for that frame)
    if (last3d_now_) {
        for (const HudBox& b : quick_hud_now_) {
            if (b.at <= last3d_now_) continue;
            HudBox* known = nullptr;
            for (HudBox& k : quick_hud_prev_)
                if (std::fabs(k.x0 - b.x0) <= 2 && std::fabs(k.x1 - b.x1) <= 2 && std::fabs(k.y0 - b.y0) <= 2 &&
                    std::fabs(k.y1 - b.y1) <= 2) { known = &k; break; }
            if (known) known->at = presents_;
            else if (quick_hud_prev_.size() < 256) quick_hud_prev_.push_back({b.x0, b.x1, b.y0, b.y1, presents_});
        }
        quick_hud_prev_.erase(std::remove_if(quick_hud_prev_.begin(), quick_hud_prev_.end(),
                                             [&](const HudBox& k) { return presents_ - k.at > 120; }),
                              quick_hud_prev_.end());
    }
    quick_hud_now_.clear();
    last3d_prev_ = last3d_now_;
    if (last3d_now_) last3d_known_ = last3d_now_;
    // only what was drawn after the 3D: the HUD (the 3D's screen-space pieces are not the HUD's)
    if (last3d_now_)
        hud_boxes_.erase(std::remove_if(hud_boxes_.begin(), hud_boxes_.end(),
                                        [&](const HudBox& b) { return b.at < last3d_now_; }), hud_boxes_.end());
    last3d_now_ = 0;
    size_t n = hud_boxes_.size();
    float cover = 0;
    for (const HudBox& b : hud_boxes_)
        cover += (std::clamp(b.x1, 0.0f, w) - std::clamp(b.x0, 0.0f, w)) * (std::clamp(b.y1, 0.0f, h) - std::clamp(b.y0, 0.0f, h));
    hud_box_cover_ = cover / (w * h);
    std::vector<int> up(n);
    for (size_t i = 0; i < n; i++) up[i] = int(i);
    auto root = [&](int i) { while (up[size_t(i)] != i) i = up[size_t(i)] = up[size_t(up[size_t(i)])]; return i; };
    const float gx = 10, gy = 14;
    // the tall gauges, then the pieces in their columns drawn with them (hud_gauge_piece; a few draws
    // apart -- not a window's letters sliding across -- or the fill at the tube's foot): grouped only among themselves
    std::vector<char> gauge(n, 0);
    for (size_t i = 0; i < n; i++) {
        const HudBox& b = hud_boxes_[i];
        gauge[i] = hud_gauge_piece(b.x0, b.x1, b.y0, b.y1, w, h, 0, 0, 0, 0);
    }
    for (size_t i = 0; i < n; i++)
        for (size_t j = 0; j < n && !gauge[i]; j++) {
            const HudBox &b = hud_boxes_[i], &g = hud_boxes_[j];
            if (j != i && g.y1 - g.y0 > h * 0.15f && g.x1 - g.x0 < w * 0.1f &&
                hud_gauge_piece(b.x0, b.x1, b.y0, b.y1, w, h, g.x0, g.x1, g.y0, g.y1) &&
                ((b.at + 6 >= g.at && g.at + 6 >= b.at) ||
                 // or, drawn further apart, its fill: across the tube's inside and down to its foot -- the breath
                 // bar's fill under 15% of the height was an element of its own about the middle, and Compact drew
                 // it up the tube (#219); a window's letters sliding across are narrower or end elsewhere
                 (b.x1 - b.x0 >= (g.x1 - g.x0) * 0.4f && std::fabs(b.y1 - g.y1) <= 16)))
                gauge[i] = 1;
        }
    hud_gauge_boxes_.clear();
    hud_picture_boxes_.clear();
    for (const HudBox& b : hud_boxes_)
        if (hud_picture(b.x0, b.x1, b.y0, b.y1, w, h) && std::fabs((b.x0 + b.x1) / 2 - w / 2) < w * 0.12f &&
            hud_picture_boxes_.size() < 16)
            hud_picture_boxes_.push_back(b);
    for (size_t i = 0; i < n; i++)
        if (gauge[i]) hud_gauge_boxes_.push_back(hud_boxes_[i]);
    for (size_t i = 0; i < n; i++)
        for (size_t j = i + 1; j < n; j++) {
            const HudBox &a = hud_boxes_[i], &b = hud_boxes_[j];
            // a line of text's words (letters of one height, side by side) together across a space of up to
            // 0.6 letter heights (an item's name, "Great Spirit Elixir", was split in two at a 10-pixel gap)
            float g = std::fabs(a.y0 - b.y0) <= 2 && std::fabs(a.y1 - b.y1) <= 2 ? std::max(gx, (a.y1 - a.y0) * 0.6f) : gx;
            // what starts in the upper 40% of the height (the health bar, the karma window -- its picture reaching
            // far below its words) never with what starts lower (an area's name, #219: the HUD went about the middle
            // with it); one line, so nothing between joins them either
            // and a picture (HudPlace) only with pictures: never with the HUD, though a panel's pieces together;
            // a gauge's pieces whole across that line (the breath gauge's cap and tube: Compact drew them apart)
            bool apart = (!(gauge[i] && gauge[j]) && (a.y0 < h * 0.4f) != (b.y0 < h * 0.4f)) ||
                         hud_picture(a.x0, a.x1, a.y0, a.y1, w, h) != hud_picture(b.x0, b.x1, b.y0, b.y1, w, h);
            if (gauge[i] == gauge[j] && !apart && a.x0 - g <= b.x1 && b.x0 - g <= a.x1 && a.y0 - gy <= b.y1 &&
                b.y0 - gy <= a.y1)
                up[size_t(root(int(i)))] = root(int(j));
        }
    std::vector<HudElem> elems;
    std::vector<int> slot(n, -1);
    for (size_t i = 0; i < n; i++) {
        int r = root(int(i));
        const HudBox& b = hud_boxes_[i];
        if (slot[size_t(r)] < 0) {
            slot[size_t(r)] = int(elems.size());
            elems.push_back({b.x0, b.x1, b.y0, b.y1, 0, 0, 0, gauge[i] != 0});
        } else {
            HudElem& e = elems[size_t(slot[size_t(r)])];
            e.x0 = std::min(e.x0, b.x0); e.x1 = std::max(e.x1, b.x1);
            e.y0 = std::min(e.y0, b.y0); e.y1 = std::max(e.y1, b.y1);
        }
        if (!b.glow) {
            HudElem& e = elems[size_t(slot[size_t(r)])];
            e.s0 = std::min(e.s0, b.x0); e.s1 = std::max(e.s1, b.x1);
            const float a = (b.x1 - b.x0) * (b.y1 - b.y0);
            if (a > e.pic) {
                e.next = e.pic;
                e.pic = a; e.pic0 = b.x0; e.pic1 = b.x1;
            } else {
                e.next = std::max(e.next, a);
            }
        }
    }
    bool panel = false;
    HudBox pbox{1e30f, -1e30f, 1e30f, -1e30f, 0};
    for (HudElem& e : elems) {
        hud_side(e.x0, e.x1, e.y0, e.y1, w, h, e.ax, e.ay);
        e.seen = presents_;
        float ew = std::min(e.x1, w) - std::max(e.x0, 0.0f), eh = std::min(e.y1, h) - std::max(e.y0, 0.0f);
        // (tall and across the screen's middle: an area's name, a wide picture in a band, is not one; its
        // middle the on-screen part's -- an item's screen scrolls its background in pieces far past the sides)
        if (ew > w * 0.35f && eh > h * 0.45f && e.y0 < h * 0.35f && e.y1 > h * 0.65f &&
            std::fabs((std::max(e.x0, 0.0f) + std::min(e.x1, w)) / 2 - w / 2) < w * 0.12f) {
            panel = true;
            pbox.x0 = std::min(pbox.x0, e.x0); pbox.x1 = std::max(pbox.x1, e.x1);
            pbox.y0 = std::min(pbox.y0, e.y0); pbox.y1 = std::max(pbox.y1, e.y1);
        }
    }
    // what sits in a side element's column, inside it or just under it (the Ultimate Technique's and Intercept's
    // bonus under the karma window's Time, #219 -- apart from it at the upper band's line), keeps to its corner with
    // it: about its own middle Compact drew it lower than the window, a gap between
    // (lined up with it -- its near edge by the element's, so not an area name's first letters, which start
    // further in -- not a picture, and only by an element at its corner of its own: no chain)
    {
        std::vector<char> pull(elems.size(), 0);
        for (size_t i = 0; i < elems.size(); i++) {
            const HudElem& e = elems[i];
            if (e.gauge || e.ax == w / 2 || e.ay != h / 2 || hud_picture(e.x0, e.x1, e.y0, e.y1, w, h)) continue;
            for (const HudElem& kq : elems) {
                if (&kq == &e || kq.gauge || kq.ax != e.ax || kq.ay != 0.0f) continue;
                if ((kq.x1 - kq.x0) * (kq.y1 - kq.y0) <= (e.x1 - e.x0) * (e.y1 - e.y0)) continue;
                const bool lined = e.ax == 0.0f ? std::fabs(e.x0 - kq.x0) < w * 0.08f : std::fabs(e.x1 - kq.x1) < w * 0.08f;
                if (lined && e.x0 >= kq.x0 - w * 0.03f && e.x1 <= kq.x1 + w * 0.05f && e.y0 >= kq.y0 &&
                    e.y0 <= kq.y1 + 14) {
                    pull[i] = 1;
                    break;
                }
            }
        }
        // and what is beside or just under what moved, in the side's outer 35% (the bonus is in pieces: its words
        // apart, "Techniques" past the window's column, its points under them)
        for (int pass = 0; pass < 3; pass++)
            for (size_t i = 0; i < elems.size(); i++) {
                const HudElem& e = elems[i];
                const float cx = (e.x0 + e.x1) / 2;
                if (pull[i] || e.gauge || e.ax == w / 2 || e.ay != h / 2 || hud_picture(e.x0, e.x1, e.y0, e.y1, w, h) ||
                    (e.ax == 0.0f ? cx > w * 0.35f : cx < w * 0.65f))
                    continue;
                for (size_t j = 0; j < elems.size() && !pull[i]; j++) {
                    const HudElem& m = elems[j];
                    if (pull[j] && m.ax == e.ax && e.x0 <= m.x1 + 10 && m.x0 <= e.x1 + 10 && e.y0 <= m.y1 + 14 &&
                        m.y0 <= e.y1 + 14)
                        pull[i] = 1;
                }
            }
        for (size_t i = 0; i < elems.size(); i++)
            if (pull[i]) elems[i].ay = 0.0f;
    }
    // Each side element's outer edge. A small element of one picture and smaller pieces beside it -- an item's picture
    // at the top right and its count, left-aligned after it -- by the picture's: by its own the count's digits moved it
    // (narrowed toward that end with HUD Aspect Corrected), going from 10 to 9 or shown first with one digit or two.
    // Any other by its reach, as drawn as pictures: a light added over it (the explosive arrow's glow, 584 to 693 of
    // 720 around the picture from 604 to 658) is no part of it to place by. (An element of lights alone: theirs.)
    // That edge held while it only comes in, its inner edge, top and bottom where they were the frame before (a
    // line's last word going); a slide, or another element there, moves its inner edge too and takes its own.
    for (HudElem& e : elems) {
        if (e.s0 > e.s1) { e.s0 = e.x0; e.s1 = e.x1; }
        e.edge = e.ax == 0.0f ? e.s0 : e.s1;
        if (e.gauge || (e.ax != 0.0f && e.ax != w)) continue;
        if (e.s1 - e.s0 < w * 0.15f && e.next > 0 && e.pic >= e.next * 2) {
            e.edge = e.ax == 0.0f ? e.pic0 : e.pic1;
            continue;
        }
        for (const HudElem& p : hud_elems_) {
            if (p.gauge || p.ax != e.ax || p.edge < 0 || std::fabs(p.y0 - e.y0) > 2 || std::fabs(p.y1 - e.y1) > 2)
                continue;
            if (e.ax == 0.0f ? std::fabs(p.s1 - e.s1) <= 1 && p.edge < e.edge : std::fabs(p.s0 - e.s0) <= 1 && p.edge > e.edge) {
                e.edge = p.edge;
                break;
            }
        }
    }
    if (panel) {   // the panel's reach while it is seen (it slides and grows in)
        if (!hud_panel_ && hud_panel_count_ == 0) hud_panel_seen_ = pbox;
        hud_panel_seen_.x0 = std::min(hud_panel_seen_.x0, pbox.x0); hud_panel_seen_.x1 = std::max(hud_panel_seen_.x1, pbox.x1);
        hud_panel_seen_.y0 = std::min(hud_panel_seen_.y0, pbox.y0); hud_panel_seen_.y1 = std::max(hud_panel_seen_.y1, pbox.y1);
        hud_panel_box_ = hud_panel_seen_;
    }
    if (panel != hud_panel_) {
        if (++hud_panel_count_ >= (panel ? 4 : 8)) {
            hud_panel_ = panel;
            hud_panel_count_ = 0;
        }
    } else {
        hud_panel_count_ = 0;
    }
    if (!hud_panel_) {   // remembered: each element, the newest where they overlap
        for (const HudElem& e : elems) {
            hud_memory_.erase(std::remove_if(hud_memory_.begin(), hud_memory_.end(), [&](const HudElem& m) {
                return m.gauge == e.gauge && m.x0 < e.x1 && e.x0 < m.x1 && m.y0 < e.y1 && e.y0 < m.y1;
            }), hud_memory_.end());
            hud_memory_.push_back(e);
        }
        hud_memory_.erase(std::remove_if(hud_memory_.begin(), hud_memory_.end(),
                                         [&](const HudElem& m) { return presents_ - m.seen > 1800; }),
                          hud_memory_.end());
        if (hud_memory_.size() > 64) hud_memory_.erase(hud_memory_.begin(), hud_memory_.end() - 64);
    }
    static int trace = std::getenv("NGB_HUD_GROUP_TRACE") != nullptr;
    if (trace) {   // debugging: each change in what the HUD keeps to
        std::string sig = std::to_string(n) + (hud_panel_ ? " PANEL" : "");
        for (const HudElem& e : elems) {
            char b[96];
            std::snprintf(b, sizeof b, " [%.0f..%.0f,%.0f..%.0f %c%c%s]", e.x0, e.x1, e.y0, e.y1,
                          e.ax == 0 ? 'L' : e.ax == w ? 'R' : 'M', e.ay == 0 ? 'T' : e.ay == h ? 'B' : 'C',
                          e.gauge ? " gauge" : "");
            sig += b;
        }
        static std::string last;
        if (sig != last) std::fprintf(stderr, "[HUDTRACE] %u cover %.2f %s\n", presents_, hud_box_cover_, sig.c_str());
        last = sig;
    }
    static int log = std::getenv("NGB_HUD_GROUP_LOG") != nullptr;
    if (log && presents_ % 120 == 0)
        std::fprintf(stderr, "[HUDGROUP] cover %.2f\n", hud_box_cover_);
    if (log && presents_ % 120 == 0)
        for (const HudElem& e : elems)
            std::fprintf(stderr, "[HUDGROUP] %.0f..%.0f x %.0f..%.0f -> %s %s\n", e.x0, e.x1, e.y0, e.y1,
                         e.ax == 0 ? "left" : e.ax == w ? "right" : "middle", e.ay == 0 ? "top" : e.ay == h ? "bottom" : "centre");
    hud_elems_ = std::move(elems);
    hud_boxes_.clear();
    // the top left's outermost element: its edge held (tl_held_, above)
    const HudElem* tl = nullptr;
    // (the topmost: the bar's, the karma window joined below it or not -- joined, the element is as tall as a picture)
    // (the one held before if it is still there, by its top -- something else at the very top, another mode's
    // figures, takes the hold only once the held one has been gone for 10 frames)
    if (tl_held_ok_ && presents_ - tl_seen_ <= 10) {   // (the held one only, or none this frame)
        for (const HudElem& e : hud_elems_)
            if (!e.gauge && e.ax == 0.0f && e.ay == 0.0f && std::fabs(e.y0 - tl_y0_) <= 4) {
                tl = &e;
                break;
            }
    } else {
        for (const HudElem& e : hud_elems_)
            if (!e.gauge && e.ax == 0.0f && e.ay == 0.0f && (!tl || e.y0 < tl->y0))
                tl = &e;
    }
    if (tl) {
        tl_box_[0] = tl->x0; tl_box_[1] = tl->x1; tl_box_[2] = tl->y0; tl_box_[3] = tl->y1;
        if (!tl_held_ok_ || presents_ - tl_seen_ > 10) {
            tl_held_ = tl_cand_ = tl->x0;
            tl_since_ = presents_;
            tl_held_ok_ = true;
        } else if (std::fabs(tl->x0 - tl_cand_) >= 0.5f) {
            tl_cand_ = tl->x0;
            tl_since_ = presents_;
        } else if (presents_ - tl_since_ >= 30) {
            tl_held_ = tl->x0;
        }
        tl_seen_ = presents_;
        tl_y0_ = tl->y0;
    } else {
        tl_box_[0] = tl_box_[1] = tl_box_[2] = tl_box_[3] = 1e30f;
    }
}

void VulkanBackend::TraceFrame(Target& t) {
    const uint32_t w = 360, h = 240;
    if (!trace_img_.image)
        CreateImage(trace_img_, kColorFormat, w, h, 1, 1, false, false,
                    VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
    if (!trace_img_.image) return;
    EndRendering();
    Barrier(t.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    Barrier(trace_img_, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    VkImageBlit b{};
    b.srcSubresource = b.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    b.srcOffsets[1] = {int32_t(t.img.w), int32_t(t.img.h), 1};
    b.dstOffsets[1] = {int32_t(w), int32_t(h), 1};
    d_.vkCmdBlitImage(cmd_, t.img.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, trace_img_.image,
                      VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_LINEAR);
    std::string saved = dump_dir_;
    dump_dir_ = trace_dir_;
    Target tt;
    tt.img = trace_img_;
    Dump(tt, nullptr);
    trace_img_.layout = tt.img.layout;
    dump_dir_ = saved;
}

}  // namespace gpu::vk_internal
