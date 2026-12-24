// Vulkan backend: presentation, gamma copy, edge sampling, and overlays.
#include "vk/backend_internal.h"

namespace gpu::vk_internal {

void VulkanBackend::SetGamma(const uint8_t* ramp) {
    if (!ramp) return;
    std::memcpy(gamma_, ramp, sizeof(gamma_));   // red[256], green[256], blue[256]
    bool identity = true;
    for (int c = 0; c < 3 && identity; c++)
        for (int i = 0; i < 256; i++)
            if (gamma_[c * 256 + i] != i) { identity = false; break; }
    gamma_on_ = !identity;
    gamma_dirty_ = true;
    if (std::getenv("NGB_D3D_GAMMALOG"))
        std::fprintf(stderr, "[D3D] gamma ramp %s: r %u %u %u g %u %u %u b %u %u %u\n", identity ? "identity" : "set",
                     gamma_[0], gamma_[128], gamma_[255], gamma_[256], gamma_[384], gamma_[511], gamma_[512],
                     gamma_[640], gamma_[767]);
}

// src through the gamma ramp into dst (the same size): a full screen pass looking each channel up.
void VulkanBackend::GammaCopy(Image& src, Image& dst, float bars, float bars_y) {
    if (!gamma_lut_.image) {
        CreateImage(gamma_lut_, kColorFormat, 256, 1, 1, 1, false, false,
                    VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
        gamma_dirty_ = true;
    }
    if (gamma_dirty_) {
        uint8_t texels[256 * 4];
        for (int i = 0; i < 256; i++) {          // B G R A
            texels[i * 4] = gamma_[512 + i];
            texels[i * 4 + 1] = gamma_[256 + i];
            texels[i * 4 + 2] = gamma_[i];
            texels[i * 4 + 3] = 255;
        }
        VkDeviceSize at = Upload(texels, sizeof(texels), 16);
        Barrier(gamma_lut_, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkBufferImageCopy c{};
        c.bufferOffset = at;
        c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        c.imageExtent = {256, 1, 1};
        d_.vkCmdCopyBufferToImage(cmd_, ring_, gamma_lut_.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
        gamma_dirty_ = false;
    }
    uint32_t edge = uint32_t(std::lround(std::clamp(bars, 0.0f, 0.49f) * 10000));
    uint32_t edge_y = uint32_t(std::lround(std::clamp(bars_y, 0.0f, 0.49f) * 10000));
    const uint64_t kVs = 0xF1110000F1110001ull,
                   kPs = 0xF1110000F1120000ull | uint64_t(gamma_on_) << 16 | 1ull << 17 | edge | uint64_t(edge_y) << 20 |
                         uint64_t(edge_use_ && edge_.image) << 18;
    const bool fill = edge_use_ && edge_.image;
    const std::string bar = fill ? "" : "    return float4(0, 0, 0, 1);\n";
    // both side bars in the right edge's colours: the same on both sides looks better, and the menus' left
    // edges carry ornaments (the pause menu's dragon and thorns) where the right ones have their background
    Module(kVs, [] {
        return std::string("struct VO { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
                           "VO main(uint id : SV_VertexID) {\n"
                           "    VO o; float2 p = float2((id << 1) & 2, id & 2);\n"
                           "    o.uv = p; o.pos = float4(p * 2 - 1, 0, 1); return o;\n}\n");
    }, true);
    Module(kPs, [&] {
        char e[48], ey[48];
        std::snprintf(e, sizeof e, "%.4f", edge / 10000.0);
        std::snprintf(ey, sizeof ey, "%.4f", edge_y / 10000.0);
        return std::string("Texture2D tex0 : register(t0);\nSamplerState smp0 : register(s0);\n"
                           "Texture2D tex1 : register(t1);\nSamplerState smp1 : register(s1);\n"
                           "Texture2D tex2 : register(t2);\nSamplerState smp2 : register(s2);\n"
                           "struct VO { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
                           "float ramp(float v, int c) {\n"
                           "    float4 t = tex1.SampleLevel(smp1, float2((round(saturate(v) * 255) + 0.5) / 256, 0.5), 0);\n"
                           "    return c == 0 ? t.r : c == 1 ? t.g : t.b;\n}\n"
                           "float4 main(VO i) : SV_Target {\n"
                           "    float4 c = tex0.Sample(smp0, i.uv);\n") +
               (edge ? std::string("    if (i.uv.x < ") + e + ") {\n" + bar +
                           "        return tex2.SampleLevel(smp2, float2(i.uv.y, 0.375), 0);\n    }\n"
                           "    if (i.uv.x > 1 - " + e + ") {\n" + bar +
                           "        return tex2.SampleLevel(smp2, float2(i.uv.y, 0.375), 0);\n    }\n"
                     : std::string()) +
               (edge_y ? std::string("    if (i.uv.y < ") + ey + ") {\n" + bar +
                             "        return tex2.SampleLevel(smp2, float2(i.uv.x, 0.625), 0);\n    }\n"
                             "    if (i.uv.y > 1 - " + ey + ") {\n" + bar +
                             "        return tex2.SampleLevel(smp2, float2(i.uv.x, 0.875), 0);\n    }\n"
                       : std::string()) +
               (gamma_on_ ? "    return float4(ramp(c.r, 0), ramp(c.g, 1), ramp(c.b, 2), c.a);\n}\n" : "    return c;\n}\n");
    }, false);
    PipeKey k;
    std::memset(&k, 0, sizeof(k));
    k.vs = kVs;
    k.ps = kPs;
    k.topo = 2;
    k.wmask = 0xF;
    k.has_rt = 1;
    k.samples = 1;
    VkPipeline pipe = Pipeline(k);
    if (!fill_sampler_) {
        VkSamplerCreateInfo ci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        ci.magFilter = ci.minFilter = VK_FILTER_NEAREST;
        ci.addressModeU = ci.addressModeV = ci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        d_.vkCreateSampler(dev_, &ci, nullptr, &fill_sampler_);
    }
    if (!pipe || !fill_sampler_) return;
    Barrier(src, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    Barrier(gamma_lut_, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    Barrier(fill ? edge_ : null2d_, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);   // before the pass: no layout change in it
    Barrier(dst, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    ca.imageView = dst.view;
    ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    ca.loadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = {{0, 0}, {dst.w, dst.h}};
    ri.layerCount = 1;
    ri.colorAttachmentCount = 1;
    ri.pColorAttachments = &ca;
    d_.vkCmdBeginRendering(cmd_, &ri);
    st_.passes++;
    VkViewport vpt{0, 0, float(dst.w), float(dst.h), 0, 1};
    VkRect2D sc{{0, 0}, {dst.w, dst.h}};
    d_.vkCmdSetViewport(cmd_, 0, 1, &vpt);
    d_.vkCmdSetScissor(cmd_, 0, 1, &sc);
    d_.vkCmdBindPipeline(cmd_, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
    VkDescriptorImageInfo im0{VK_NULL_HANDLE, src.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorImageInfo im1{VK_NULL_HANDLE, gamma_lut_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorImageInfo sm{fill_sampler_, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED};
    VkDescriptorImageInfo im2{VK_NULL_HANDLE, fill ? edge_.view : null2d_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorImageInfo sm2{edge_sampler_ ? edge_sampler_ : fill_sampler_, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED};
    VkWriteDescriptorSet w[6] = {};
    for (int i = 0; i < 6; i++) {
        w[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        w[i].descriptorCount = 1;
    }
    w[0].dstBinding = 2; w[0].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE; w[0].pImageInfo = &im0;
    w[1].dstBinding = 3; w[1].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE; w[1].pImageInfo = &im1;
    w[2].dstBinding = 6; w[2].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER; w[2].pImageInfo = &sm;
    w[3].dstBinding = 7; w[3].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER; w[3].pImageInfo = &sm;
    w[4].dstBinding = 4; w[4].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE; w[4].pImageInfo = &im2;
    w[5].dstBinding = 8; w[5].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER; w[5].pImageInfo = &sm2;
    PushSet(6, w);
    d_.vkCmdDraw(cmd_, 3, 1, 0, 0);
    d_.vkCmdEndRendering(cmd_);
}

#include "quick_menu.inc"

// Into edge_ (16 x 4: bands of the left, right, top and bottom edge), the picture's colours just inside
// its 16:9 part, each band an average of 32 points, blended in at 4% a frame: the fill follows a new
// screen (or a menu that fades in) within a second, too slowly for anything animated to flicker in it.
void VulkanBackend::EdgeSample(Image& src, float bars, float bars_y) {
    edge_frames_++;
    if (!edge_.image &&
        !CreateImage(edge_, kColorFormat, 16, 4, 1, 1, false, false,
                     VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT))
        return;
    if (!edge_sampler_) {
        VkSamplerCreateInfo ci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        ci.magFilter = ci.minFilter = VK_FILTER_LINEAR;
        ci.addressModeU = ci.addressModeV = ci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        d_.vkCreateSampler(dev_, &ci, nullptr, &edge_sampler_);
    }
    if (!fill_sampler_ || !edge_sampler_) return;
    uint32_t bx = uint32_t(std::lround(std::clamp(bars, 0.0f, 0.49f) * 10000));
    uint32_t by = uint32_t(std::lround(std::clamp(bars_y, 0.0f, 0.49f) * 10000));
    const uint64_t kVs = 0xF1110000F1110001ull, kPs = 0xF1130000F1130000ull | bx | uint64_t(by) << 20;
    Module(kVs, [] {
        return std::string("struct VO { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
                           "VO main(uint id : SV_VertexID) {\n"
                           "    VO o; float2 p = float2((id << 1) & 2, id & 2);\n"
                           "    o.uv = p; o.pos = float4(p * 2 - 1, 0, 1); return o;\n}\n");
    }, true);
    Module(kPs, [&] {
        char b[160];
        std::snprintf(b, sizeof b, "static const float BX = %.4f, BY = %.4f, IN = 0.05;\n", bx / 10000.0, by / 10000.0);
        return std::string("Texture2D tex0 : register(t0);\nSamplerState smp0 : register(s0);\n") + b +
               "struct VO { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
               "float4 main(VO i) : SV_Target {\n"
               "    float band = floor(i.uv.x * 16), side = floor(i.uv.y * 4);\n"
               "    float3 sum = 0;\n"
               "    for (int a = 0; a < 4; a++) for (int c = 0; c < 8; c++) {\n"
               "        float across = (a + 0.5) / 4 * IN, along = (band + (c + 0.5) / 8) / 16;\n"
               "        float2 uv = side == 0 ? float2(BX + across, along) : side == 1 ? float2(1 - BX - across, along)\n"
               "                  : side == 2 ? float2(along, BY + across) : float2(along, 1 - BY - across);\n"
               "        sum += tex0.SampleLevel(smp0, uv, 0).rgb;\n"
               "    }\n"
               "    return float4(sum / 32, 1);\n}\n";
    }, false);
    PipeKey k;
    std::memset(&k, 0, sizeof(k));
    k.vs = kVs;
    k.ps = kPs;
    k.topo = 2;
    k.wmask = 0xF;
    k.has_rt = 1;
    k.samples = 1;
    k.blend = 1;
    k.src = 0x8003;   // constant alpha: a share of the new
    k.dst = 0x8004;
    k.op = 0x8006;
    VkPipeline pipe = Pipeline(k);
    if (!pipe) return;
    Barrier(src, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    bool first = edge_frames_ == 1;
    Barrier(edge_, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    ca.imageView = edge_.view;
    ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    ca.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD;
    ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = {{0, 0}, {16, 4}};
    ri.layerCount = 1;
    ri.colorAttachmentCount = 1;
    ri.pColorAttachments = &ca;
    d_.vkCmdBeginRendering(cmd_, &ri);
    st_.passes++;
    VkViewport vpt{0, 0, 16, 4, 0, 1};
    VkRect2D sc{{0, 0}, {16, 4}};
    d_.vkCmdSetViewport(cmd_, 0, 1, &vpt);
    d_.vkCmdSetScissor(cmd_, 0, 1, &sc);
    const float bc[4] = {0, 0, 0, first ? 1.0f : edge_fast_ ? 0.3f : 0.04f};   // the first frame: as it is
    d_.vkCmdSetBlendConstants(cmd_, bc);
    d_.vkCmdBindPipeline(cmd_, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
    VkDescriptorImageInfo im0{VK_NULL_HANDLE, src.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorImageInfo sm{edge_sampler_, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED};
    VkWriteDescriptorSet w[2] = {};
    for (int i = 0; i < 2; i++) {
        w[i].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        w[i].descriptorCount = 1;
    }
    w[0].dstBinding = 2; w[0].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE; w[0].pImageInfo = &im0;
    w[1].dstBinding = 6; w[1].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER; w[1].pImageInfo = &sm;
    PushSet(2, w);
    d_.vkCmdDraw(cmd_, 3, 1, 0, 0);
    d_.vkCmdEndRendering(cmd_);
}

void VulkanBackend::Present(const Surface& front) {
    if (!pk_given_) {
        static const State none;
        CapturePeek(none, pk_);
        CaptureQuick(qk_);
    }
    if (!replay_) presents_++;   // (an interpolated picture is no frame of the game's: its timings count frames)
    id_count_ = 0;
    if (id_file_) std::fflush(id_file_);
    static const bool section_log = std::getenv("NGB_D3D_SECTION_LOG") != nullptr;
    if (SectionPull() > 0 && section_log && presents_ % 120 == 0)
        std::fprintf(stderr, "[SECTION] %u draws pulled\n", section_pulled_);
    section_pulled_ = 0;
    {   // NGB_TRACE_FILE=<file>: its appearing starts a recording too (headless tests)
        static const char* tf = std::getenv("NGB_TRACE_FILE");
        if (tf && access(tf, F_OK) == 0) {
            std::remove(tf);
            ngb_trace_request = 1;
        }
    }
    if (ngb_trace_request && !trace_) {   // F7: start recording
        ngb_trace_request = 0;
        const char* home = std::getenv("NGB_CAPTURE_DIR");   // (under a launcher, src/main.c)
        if (!home || !*home) home = ngb_home();
        for (int n = 1; n < 1000 && !trace_; n++) {
            trace_dir_ = std::string(home ? home : ".") + "/ngb-trace-" + std::to_string(n);
            if (ngb_mkdir(trace_dir_.c_str()) == 0) trace_ = std::fopen((trace_dir_ + "/draws.txt").c_str(), "w");
        }
        trace_left_ = std::getenv("NGB_TRACE_FRAMES") ? std::atoi(std::getenv("NGB_TRACE_FRAMES")) : 300;
        std::fprintf(stderr, "[TRACE] recording %d frames to %s\n", trace_left_, trace_dir_.c_str());
    }
    static bool hitchlog = std::getenv("NGB_D3D_HITCHLOG") != nullptr;   // debugging: frames held up by compiling
    if (hitchlog && skipped_)
        std::fprintf(stderr, "[HITCH] frame %u: %u draws left out while their shaders are made\n", presents_,
                     skipped_.exchange(0));
    if (hitchlog && compile_us_ > 2000)
        std::fprintf(stderr, "[HITCH] frame %u: %.1f ms making %u shaders, %u pipelines\n", presents_, compile_us_ / 1000.0,
                     compiles_, pipes_made_);
    compile_us_ = 0;
    compiles_ = pipes_made_ = 0;
    // Every five minutes at most (and at exit): even off the frame, copying out a driver cache of tens of
    // MB (Nvidia) every ten seconds left a second of doubled frames each time (#17).
    // (The first after a minute: the save at exit does not run when the process ends without taking the
    // renderer down, and a session shorter than five minutes would never keep its pipelines.)
    if (pipes_since_save_ && presents_ - pcache_saved_ > (pcache_saved_ ? 5 * 60 * 60 : 60 * 60)) CacheSavePipelinesSoon();
    ReadQuality();
    if (!dump_dir_.empty()) {
        std::string trig = dump_dir_ + "/step.now";
        if (FILE* f = std::fopen(trig.c_str(), "r")) {
            std::fclose(f);
            std::remove(trig.c_str());
            g_step_frame = int(presents_) + 1;
            ngb_nv2a_logdraws = 1200;   // the NV2A renderer logs its next draws too (NV2ADRAW)
        }
        std::string burst = dump_dir_ + "/burst.now";   // the next 40 frames, every one
        if (FILE* f = std::fopen(burst.c_str(), "r")) {
            std::fclose(f);
            std::remove(burst.c_str());
            dump_from_ = presents_ + 1;
            static const uint32_t burst_n = std::getenv("NGB_D3D_BURST") ? uint32_t(std::atoi(std::getenv("NGB_D3D_BURST"))) : 40;
            dump_count_ = burst_n;   // (NGB_D3D_BURST=n: that many)
        }
    }
    stat_frames_++;
    if (stats_ && presents_ % 60 == 0) {
        std::fprintf(stderr, "[D3D] frame %u: %u draws (%u not assembled, %u no target, %u no pipeline, %u drawn), "
                     "front %08X; draws by target:", presents_, st_.draws, st_.noasm, st_.notarget, st_.nopipe, st_.drawn,
                     front.data);
        for (auto& [k, v] : rt_draws_) std::fprintf(stderr, " %08X:%u", k, v);
        std::fprintf(stderr, "\n");
        std::fprintf(stderr, "[D3D] render passes %u; per frame over the last %u: GPU %.2f ms, %.1f waits for the GPU "
                     "(%.2f ms)\n", st_.passes, stat_frames_, stat_frames_ ? gpu_ns_ / 1e6 / stat_frames_ : 0.0,
                     stat_frames_ ? double(syncs_) / stat_frames_ : 0.0,
                     stat_frames_ ? sync_us_ / 1000.0 / stat_frames_ : 0.0);
        gpu_ns_ = sync_us_ = 0;
        syncs_ = stat_frames_ = 0;
        std::fprintf(stderr, "[D3D] constants reused %u, copied %u\n", reuse_hits_, reuse_misses_);
        reuse_hits_ = reuse_misses_ = 0;
    }
    st_ = {};
    rt_draws_.clear();
    static uint32_t every = std::getenv("NGB_D3D_DUMP_EVERY") ? uint32_t(std::atoi(std::getenv("NGB_D3D_DUMP_EVERY"))) : 1;
    if (!dump_dir_.empty() && presents_ >= dump_from_ && presents_ < dump_from_ + dump_count_ &&
        (presents_ - dump_from_) % std::max(every, 1u) == 0) {
        Target* t = EnsureTarget(front, false);
        if (t) Dump(*t);
    }
    Image* show = nullptr;
    if (shared_) {
        // the frame for the presenter: a copy, so the next frame's draws into this buffer
        // (the title has two or three in turn) never race the blit to the window
        Target* t = EnsureTarget(front, false);
        if (t) {
            Image& d = display_[size_t(display_next_)];
            if (d.image && (d.w != t->img.w || d.h != t->img.h)) {
                nv2a_present_flush_held();   // pictures the pacer holds shown before an image goes
                Submit();
                nv2a_vk_queue_lock();
                d_.vkDeviceWaitIdle(dev_);
                nv2a_vk_queue_unlock();
                DestroyImage(d);
            }
            if (!d.image)
                CreateImage(d, kColorFormat, t->img.w, t->img.h, 1, 1, false, false,
                            VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT |
                                VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);
            // the menus' 16:9 look on a wider screen (21:9): black beyond the 16:9 middle -- the game behind a
            // menu too, as at 16:9
            static int mode_log = std::getenv("NGB_MODE_LOG") ? std::atoi(std::getenv("NGB_MODE_LOG")) : 0;
            if (mode_log && (mode_log > 1 || presents_ % 30 == 0))
                std::fprintf(stderr, "[MODE] %u stretched %d screen %d 3d %u (off-screen %u) draws %d paused %d cover %.2f\n",
                             presents_, pk_.stretched, ScreenFrame(threed_), threed_, offscreen3d_,
                             ngb_frame_draws, paused_now_, paused_cover_);
            float bars = 0, bars_y = 0;
            bool fed_back = false;
            if (pk_.stretched && ScreenFrame(threed_) && t->gw >= 640) {   // (not in play: 3D the screen's shape)
                float km = pk_.menu_kx, ky = pk_.menu_ky;   // (16:9, or 3:2 with Menus and Screens Corrected)
                if (km < 0.999f) bars = (1 - km) / 2;
                if (ky < 0.999f) bars_y = (1 - ky) / 2;
                // a menu drawn over the paused game (the save statue's) shows the game around it; the menus with
                // their own art over the whole screen (the pause menu's) draw no paused game, and keep the bars
                // -- as does such a menu closing: for a dozen frames the game draws the frame before over the
                // whole screen (its fade), which is the menu's own picture again, black beyond its 16:9, not the
                // paused game. The bars stay until a frame of the game's 3D, their fill following the fade.
                // (for a fade's length at most: a menu over the paused game entered from a barred screen keeps
                // no bars after it)
                // (only after the pause menu's own picture, which covers the screen: a menu over the paused game whose
                // first frame had bars -- Muramasa's shop -- drops them at once, not after a fade's length)
                fed_back = paused_now_ && barred_last_ && barred_cover_last_ && fed_frames_ < 30;
                fed_frames_ = fed_back ? fed_frames_ + 1 : 0;
                // (not under a picture across the screen -- a chapter's clear over the level's last frame: that frame's
                // own screen effects read a render target as the paused game does, and its bars went unfilled)
                if (paused_now_ && !fed_back && !picture_now_) bars = bars_y = 0;
            }
            // A 2D screen entered straight from play, not covering the screen itself (as the pause menu's art does):
            // its bars black for its first 45 frames -- Muramasa's shop shows its board alone for a moment before the
            // paused game around it, and the bars' fill (its board's edges) came and went. A covered frame since the
            // start gives the fill at once; chapter cards and clear screens fade in from black, then have it.
            if ((bars > 0 || bars_y > 0) && !barred_last_) {
                bar_since_ = presents_;
                bar_from_play_ = presents_ - play_present_ <= 8;
            }
            if (covered_now_ || picture_now_) bar_from_play_ = false;
            const bool bar_black = bar_from_play_ && presents_ - bar_since_ < 45;
            barred_last_ = bars > 0 || bars_y > 0;
            // (with a picture of its own: a fade's black frames cover the screen too, and after them Muramasa's shop
            // over the paused game kept bars, filled with its board's colours, for those 30 frames)
            if (barred_last_ && !fed_back) barred_cover_last_ = covered_now_ && hud_cover_ >= 0.3f;
            edge_fast_ = fed_back;
            if (t->gw >= 640) HudGroup(float(t->gw), float(t->gh));
            static int edge_fill = -1;   // NGB_BAR_FILL=0: black bars
            if (edge_fill < 0) edge_fill = !(std::getenv("NGB_BAR_FILL") && *std::getenv("NGB_BAR_FILL") == '0');
            if (!(bars > 0 || bars_y > 0)) edge_frames_ = 0;   // the next 2D screen samples its own
            if (d.image && (gamma_on_ || bars > 0 || bars_y > 0)) {
                EndRendering();
                edge_use_ = edge_fill != 0 && !bar_black;
                if (edge_fill && (bars > 0 || bars_y > 0)) EdgeSample(t->img, bars, bars_y);
                GammaCopy(t->img, d, bars, bars_y);
                Barrier(d, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
                show = &d;
                display_next_ = (display_next_ + 1) % DisplayRing();
            } else if (d.image) {
                EndRendering();
                Barrier(t->img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
                Barrier(d, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
                VkImageCopy c{};
                c.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
                c.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
                c.extent = {d.w, d.h, 1};
                d_.vkCmdCopyImage(cmd_, t->img.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, d.image,
                                  VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
                Barrier(d, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
                show = &d;
                display_next_ = (display_next_ + 1) % DisplayRing();
            }
        }
    }
    if (!qk_.crosshair_px.empty()) {
        crosshair_pending_.swap(qk_.crosshair_px);
        crosshair_made_ = true;
    }
    if (show && qk_.crosshair) Crosshair(*show);   // (under the quick menu, which the game allows none of while aiming)
    if (show) QuickMenu(*show);
    quick_blurred_ = false;
    if (!replay_) {
        quick_frame_ = quick_draw_;
        quick_draw_ = {qk_.blur, qk_.held};
    }
    if (front.data != fronts_[0] && front.data != fronts_[1] && front.data != fronts_[2] && front.data != fronts_[3]) {
        std::memmove(fronts_ + 1, fronts_, sizeof fronts_ - sizeof fronts_[0]);
        fronts_[0] = front.data;
    }
    if (!qk_.fps_px.empty()) {
        fps_pending_.swap(qk_.fps_px);
        fps_lettered_ = qk_.fps_lettered;
    }
    if (show) FpsCounter(*show);
    if (!qk_.version_px.empty()) {
        version_pending_.swap(qk_.version_px);
        version_w_ = qk_.version_w;
        version_h_ = qk_.version_h;
    }
    if (show) VersionLabel(*show);
    hud_menu_ = hud_cover_ >= 0.5f && threed_ < 30;
    for (int g = 0; g < 4; g++) {
        gauge_prev_[g][0] = g < gauges_now_ ? gauge_x_[g][0] : 1e30f;
        gauge_prev_[g][1] = g < gauges_now_ ? gauge_x_[g][1] : -1e30f;
    }
    gauges_now_ = 0;
    top_left_prev_ = top_left_now_;
    top_left_now_ = -1e30f;
    mid_left_prev_ = mid_left_own_;
    mid_left_now_ = mid_left_own_ = -1e30f;
    threed_prev_ = threed_;
    threed_ = 0;
    paused_now_ = false;
    covered_now_ = false;
    span_cover_now_ = false;
    item_backdrop_ = false;
    picture_prev_ = picture_now_;
    picture_now_ = false;
    paused_cover_ = 0;
    pic_tex_ = 0;
    pic_x1_ = -1;
    offscreen3d_ = 0;
    __atomic_store_n(&ngb_frame_done_2d, ngb_frame_draws > 0 && ngb_frame_3d_draws < 30 && !play_seen_,
                     __ATOMIC_RELAXED);
    ngb_frame_draws = ngb_frame_3d_draws = 0;
    play_seen_ = false;
    hud_cover_ = 0;
    if (trace_) {
        static const char* nopic = std::getenv("NGB_TRACE_NOPIC");
        if (!nopic || (!std::strcmp(nopic, "copy") && presents_ <= trace_pic_until_))
            if (Target* t = EnsureTarget(front, false)) TraceFrame(*t);
        if (--trace_left_ <= 0) {
            std::fclose(trace_);
            trace_ = nullptr;
            std::fprintf(stderr, "[TRACE] done: %s\n", trace_dir_.c_str());
        }
    }
    if (view_seen_) {
        std::fprintf(stderr, "[VIEW] %u yaw %.2f pitch %.2f\n", presents_, view_yaw_, view_pitch_);
        view_seen_ = false;
    }
    EndFrame();
    // after the frame is on the queue: the presenter's blit, later on the same queue, waits for it
    // (its barrier on the picture)
    // interpolating: the frame's own picture held until the one made before it (the replay's) is shown
    if (show && hold_ && !replay_) held_ = show;
    else if (show && replay_ && replay_at_ > 0) nv2a_present_set_external_at(show->image, show->w, show->h, replay_at_);
    else if (show) nv2a_present_set_external(show->image, show->w, show->h);
    frame_++;
}


}  // namespace gpu::vk_internal
