// Only the carousel crosses from CPU to GPU. The game frame stays on the GPU,
// with the usual frame fences and presentation cadence in both pause modes.
// The background while the quick menu pauses the game: the frame out of focus and darker by amount (0 to 1: it
// comes and goes with the menu), as NG2's (below). On the GPU only, no readback.
void VulkanBackend::QuickMenuBackground(Image& dst, float amount) {
    // The display copy cannot be sampled: blitted first (linear) to at most 1920 wide, which the
    // averaging below reads.
    uint32_t fw = dst.w, fh = dst.h;
    if (fw > 1920) { fh = std::max(1u, uint32_t(uint64_t(fh) * 1920 / fw)); fw = 1920; }
    if (quick_full_.image && (quick_full_.w != fw || quick_full_.h != fh)) Retire(quick_full_);
    if (!quick_full_.image &&
        !CreateImage(quick_full_, kColorFormat, fw, fh, 1, 1, false, false,
                     VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT)) return;
    // The frame's focus going in steps -- the frame, then it at a half, a quarter and an eighth its
    // size (filtered blits), then a Gaussian blur -- and the amount (0 to 1) a place along them: the step there
    // drawn over the frame whole and the next over that by the rest, each step near enough the one before for that
    // not to be seen as a cross-fade, and each made as dim as the amount has it as it goes on (one pipeline: the
    // shares and the dimming the blend's constant). The blur grows with the darkness, no sharp picture through it.
    // As NG2's (measured in its own: 10 frames each way, straight): light -- sigma 4 at 720 lines, the Gaussian at
    // half its steps -- and down to 0.58 of its brightness.
    for (int i = 0; i < 3; i++) {
        uint32_t mw = std::max(1u, fw >> (i + 1)), mh = std::max(1u, fh >> (i + 1));
        if (quick_mip_[i].image && (quick_mip_[i].w != mw || quick_mip_[i].h != mh)) Retire(quick_mip_[i]);
        if (!quick_mip_[i].image &&
            !CreateImage(quick_mip_[i], kColorFormat, mw, mh, 1, 1, false, false,
                         VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT))
            return;
    }
    for (Image* im : {&quick_background_, &quick_blur_, &quick_soft_})
        if (!im->image &&
            !CreateImage(*im, kColorFormat, 640, 360, 1, 1, false, false,
                         VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT)) return;
    const uint64_t vs = 0xF113000000000001ull, down = 0xF113000000000004ull,
                   across_half = 0xF113000000000008ull, along_half = 0xF113000000000009ull,
                   over_smooth = 0xF11300000000000Aull;
    static const char* head = "Texture2D tex0 : register(t0);\nSamplerState smp0 : register(s0);\n"
                              "struct VO { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n";
    Module(down, [] {   // 4 x 4 linear taps over the source area of one small pixel
        return std::string(head) +
            "float4 main(VO i) : SV_Target { float w, h; tex0.GetDimensions(w, h);\n"
            "float2 cell = float2(1.0 / 640.0, 1.0 / 360.0), c0 = i.uv - cell * 0.375; float3 c = 0;\n"
            "for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++)\n"
            "c += tex0.SampleLevel(smp0, c0 + cell * float2(x, y) * 0.25, 0).rgb;\n"
            "return float4(c / 16, 1); }\n";
    }, false);
    auto blur = [&](uint64_t key, const char* dir) {   // sigma 4 of d's steps
        Module(key, [&] {
            return std::string(head) + "float4 main(VO i) : SV_Target { float2 d = " + dir + ";\n"
                "float3 c = tex0.Sample(smp0, i.uv).rgb * 0.099908;\n"
    "c += (tex0.Sample(smp0, i.uv + d * 1.476580).rgb + tex0.Sample(smp0, i.uv - d * 1.476580).rgb) * 0.185003;\n"
    "c += (tex0.Sample(smp0, i.uv + d * 3.445530).rgb + tex0.Sample(smp0, i.uv - d * 3.445530).rgb) * 0.136012;\n"
    "c += (tex0.Sample(smp0, i.uv + d * 5.414899).rgb + tex0.Sample(smp0, i.uv - d * 5.414899).rgb) * 0.078177;\n"
    "c += (tex0.Sample(smp0, i.uv + d * 7.384912).rgb + tex0.Sample(smp0, i.uv - d * 7.384912).rgb) * 0.035128;\n"
    "c += (tex0.Sample(smp0, i.uv + d * 9.355775).rgb + tex0.Sample(smp0, i.uv - d * 9.355775).rgb) * 0.012338;\n"
    "c += (tex0.Sample(smp0, i.uv + d * 11.327668).rgb + tex0.Sample(smp0, i.uv - d * 11.327668).rgb) * 0.003387;\n"
                "return float4(c, 1); }\n";
        }, false);
    };
    blur(across_half, "float2(0.5 / 640.0, 0)");
    blur(along_half, "float2(0, 0.5 / 360.0)");
    // A small picture drawn back large (up to 4 times each way at 1440 lines) through a cubic B-spline, from four
    // linear taps, not linearly: linear leaves its grid as a staircase along a bright edge -- a blade -- through
    // the blur (Sigg and Hadwiger's fast third-order filtering)
    Module(over_smooth, [] {
        return std::string(head) +
            "float4 main(VO i) : SV_Target { float w, h; tex0.GetDimensions(w, h); float2 sz = float2(w, h);\n"
            "float2 t = i.uv * sz - 0.5, f = frac(t), c = t - f + 0.5, f2 = f * f, f3 = f2 * f;\n"
            "float2 w0 = (1 - 3 * f + 3 * f2 - f3) / 6, w1 = (4 - 6 * f2 + 3 * f3) / 6;\n"
            "float2 w2 = (1 + 3 * f + 3 * f2 - 3 * f3) / 6, w3 = f3 / 6;\n"
            "float2 g0 = w0 + w1, g1 = w2 + w3;\n"
            "float2 p0 = (c - 1 + w1 / g0) / sz, p1 = (c + 1 + w3 / g1) / sz;\n"
            "float3 r = g0.y * (g0.x * tex0.Sample(smp0, p0).rgb + g1.x * tex0.Sample(smp0, float2(p1.x, p0.y)).rgb)\n"
            "         + g1.y * (g0.x * tex0.Sample(smp0, float2(p0.x, p1.y)).rgb + g1.x * tex0.Sample(smp0, p1).rgb);\n"
            "return float4(r, 1); }\n";
    }, false);
    // mix: that much of it over what is there, itself made dim (1 as it is) as it goes on; keep: how much of what is
    // there stays (the rest of mix's, unless given)
    auto pass = [&](uint64_t ps, Image& in, Image& out, float mix = -1, float dim = 1, float keep = -1) {
        PipeKey k{};
        // (blended over the frame: its colour only, the frame's alpha left as it was, as the constant alpha keeps none)
        k.vs = vs; k.ps = ps; k.topo = 2; k.wmask = mix >= 0 ? 0x7 : 0xF; k.has_rt = 1; k.samples = 1;
        if (mix >= 0) { k.blend = 1; k.src = 0x8001; k.dst = 0x8003; k.op = 0x8006; }   // constant colour, alpha
        VkPipeline pipe = Pipeline(k);
        if (!pipe) return false;
        Barrier(in, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        Barrier(out, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
        VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
        ca.imageView = out.view; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        ca.loadOp = mix >= 0 ? VK_ATTACHMENT_LOAD_OP_LOAD : VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
        ri.renderArea = {{0, 0}, {out.w, out.h}}; ri.layerCount = 1;
        ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
        d_.vkCmdBeginRendering(cmd_, &ri);
        VkViewport vp{0, 0, float(out.w), float(out.h), 0, 1};
        VkRect2D sc{{0, 0}, {out.w, out.h}};
        d_.vkCmdSetViewport(cmd_, 0, 1, &vp); d_.vkCmdSetScissor(cmd_, 0, 1, &sc);
        if (mix >= 0) {
            float m = std::min(1.0f, mix);
            const float bc[4] = {m * dim, m * dim, m * dim, keep >= 0 ? keep : 1 - m};
            d_.vkCmdSetBlendConstants(cmd_, bc);
        }
        d_.vkCmdBindPipeline(cmd_, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
        VkDescriptorImageInfo im{VK_NULL_HANDLE, in.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
        VkDescriptorImageInfo sm{quick_sampler_, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED};
        VkWriteDescriptorSet w[2]{};
        for (auto& x : w) { x.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; x.descriptorCount = 1; }
        w[0].dstBinding = 2; w[0].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE; w[0].pImageInfo = &im;
        w[1].dstBinding = 6; w[1].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER; w[1].pImageInfo = &sm;
        PushSet(2, w);
        d_.vkCmdDraw(cmd_, 3, 1, 0, 0);
        d_.vkCmdEndRendering(cmd_);
        return true;
    };
    Barrier(dst, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    Barrier(quick_full_, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    VkImageBlit b{};
    b.srcSubresource = b.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    b.srcOffsets[1] = {int32_t(dst.w), int32_t(dst.h), 1};
    b.dstOffsets[1] = {int32_t(fw), int32_t(fh), 1};
    d_.vkCmdBlitImage(cmd_, dst.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                      quick_full_.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &b, VK_FILTER_LINEAR);
    Image* from = &quick_full_;
    for (Image& m : quick_mip_) {
        Barrier(*from, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
        Barrier(m, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkImageBlit h{};
        h.srcSubresource = h.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        h.srcOffsets[1] = {int32_t(from->w), int32_t(from->h), 1};
        h.dstOffsets[1] = {int32_t(m.w), int32_t(m.h), 1};
        d_.vkCmdBlitImage(cmd_, from->image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, m.image,
                          VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &h, VK_FILTER_LINEAR);
        from = &m;
    }
    bool made = pass(down, quick_full_, quick_background_) && pass(across_half, quick_background_, quick_blur_) &&
                pass(along_half, quick_blur_, quick_soft_);
    if (!made) return;
    Image* steps[] = {&dst, &quick_mip_[0], &quick_mip_[1], &quick_mip_[2], &quick_soft_};
    float a = std::min(1.0f, std::max(0.0f, amount)), at = a * 4;
    float dim = 1.0f - 0.42f * a;
    int n = std::min(4, int(at));
    // (the first step is the frame itself, left where it is and dimmed with the next drawn over it: its copy is
    // 1920 wide at most, and drawn over a larger frame it softened it whole at once as the menu began to come up)
    if (n == 0) pass(over_smooth, *steps[1], dst, at, dim, (1 - at) * dim);
    else if (pass(over_smooth, *steps[n], dst, 1, dim) && n < 4 && at > float(n))
        pass(over_smooth, *steps[n + 1], dst, at - float(n), dim);
    Barrier(dst, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
}

void VulkanBackend::QuickMenu(Image& dst) {
    int percent = qk_.percent;   // (the frame's, CaptureQuick)
    if (!percent || qk_.layer.size() != size_t(NGB_QUICK_WIDTH) * NGB_QUICK_HEIGHT) return;
    const uint32_t* pixels = qk_.layer.data();
    if (!quick_layer_.image &&
        !CreateImage(quick_layer_, kColorFormat, NGB_QUICK_WIDTH, NGB_QUICK_HEIGHT, 1, 1, false, false,
                     VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)) return;
    VkDeviceSize at = Upload(pixels, qk_.layer.size() * sizeof(uint32_t), 16);
    Barrier(quick_layer_, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    VkBufferImageCopy c{};
    c.bufferOffset = at;
    c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    c.imageExtent = {NGB_QUICK_WIDTH, NGB_QUICK_HEIGHT, 1};
    d_.vkCmdCopyBufferToImage(cmd_, ring_, quick_layer_.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
    const uint64_t vs = 0xF113000000000001ull, ps = 0xF113000000000002ull;
    Module(vs, [] {
        return std::string("struct VO { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
                           "VO main(uint id : SV_VertexID) { VO o; float2 p = float2((id << 1) & 2, id & 2);\n"
                           "o.uv = p; o.pos = float4(p * 2 - 1, 0, 1); return o; }\n");
    }, true);
    Module(ps, [] {
        return std::string("Texture2D tex0 : register(t0);\nSamplerState smp0 : register(s0);\n"
                           "struct VO { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
                           "float4 main(VO i) : SV_Target { return tex0.Sample(smp0, i.uv); }\n");
    }, false);
    PipeKey k{};
    k.vs = vs; k.ps = ps; k.topo = 2; k.wmask = 0xF; k.has_rt = 1; k.samples = 1;
    k.blend = 1; k.src = 1; k.dst = 0x303;
    VkPipeline pipe = Pipeline(k);
    if (!quick_sampler_) {
        VkSamplerCreateInfo ci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        ci.magFilter = ci.minFilter = VK_FILTER_LINEAR;
        ci.addressModeU = ci.addressModeV = ci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        d_.vkCreateSampler(dev_, &ci, nullptr, &quick_sampler_);
    }
    if (!pipe || !quick_sampler_) return;
    // Apply the background effect before the crisp menu. Waiting for an
    // action and Quick Menu Pause Off both bypass this pass entirely.
    // (not a frame without 3D while held for a weapon's load: the game's held picture, which has it already; any
    // other frame without 3D -- a picture over the screen -- has it here, or the menu was over a sharp picture)
    if (qk_.blur > 0 && !quick_blurred_ && (!qk_.held || threed_ > 0)) QuickMenuBackground(dst, qk_.blur);   // (blurred under the HUD already: Draw, #217)
    Barrier(quick_layer_, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    Barrier(dst, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    ca.imageView = dst.view; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    ca.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = {{0, 0}, {dst.w, dst.h}}; ri.layerCount = 1;
    ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
    d_.vkCmdBeginRendering(cmd_, &ri);
    /* The Xbox front buffer has non-square display pixels. Match the final
     * display aspect, so bottles, weapons and arrows retain their proportions. */
    int mode = ngb_pc_setting(7);
    float aspect = mode == 0 ? 4.0f / 3 : mode == 2 ? 16.0f / 10 : mode == 3 ? float(ngb_aspect_21_9())
                 : mode == 4 ? 32.0f / 9 : 16.0f / 9;
    float sx = float(dst.w) / (720 * aspect), sy = float(dst.h) / 720;
    float scale = percent / 100.0f;
    sx *= scale; sy *= scale;
    // Sliding in and out: up to 80 of the menu's pixels below its place (a quarter of the layer; NG2's travel)
    VkViewport vp{0, float(dst.h) - NGB_QUICK_HEIGHT * sy + qk_.shift * 80 * sy,
                  NGB_QUICK_WIDTH * sx, NGB_QUICK_HEIGHT * sy, 0, 1};
    VkRect2D sc{{0, 0}, {dst.w, dst.h}};
    d_.vkCmdSetViewport(cmd_, 0, 1, &vp); d_.vkCmdSetScissor(cmd_, 0, 1, &sc);
    d_.vkCmdBindPipeline(cmd_, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
    VkDescriptorImageInfo im{VK_NULL_HANDLE, quick_layer_.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorImageInfo sm{quick_sampler_, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED};
    VkWriteDescriptorSet w[2]{};
    for (auto& x : w) { x.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; x.descriptorCount = 1; }
    w[0].dstBinding = 2; w[0].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE; w[0].pImageInfo = &im;
    w[1].dstBinding = 6; w[1].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER; w[1].pImageInfo = &sm;
    PushSet(2, w);
    d_.vkCmdDraw(cmd_, 3, 1, 0, 0);
    d_.vkCmdEndRendering(cmd_);
    Barrier(dst, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
}

// The frame counter (F10) in the game's letters (src/fps_text.c), blended into the top left corner of the picture
// shown: a premultiplied picture uploaded when it changes, drawn as the quick menu's layer is.
// A picture of text (kFpsWidth x kFpsHeight, its text in the top left) blended over dst, its top left at x, y:
// pending, when not empty, uploaded into layer first. draw false: the upload only. False when nothing was drawn.
bool VulkanBackend::TextLayerDraw(Image& dst, Image& layer, std::vector<uint32_t>& pending, bool draw, float x,
                                  float y) {
    float sx, up;
    TextScale(dst, &sx, &up);
    return LayerDraw(dst, layer, pending, kFpsWidth, kFpsHeight, draw, x, y, kFpsWidth * sx * up, kFpsHeight * up);
}

// A premultiplied lw x lh picture blended over dst into the vw x vh rectangle at x, y (pending, when not empty,
// uploaded into layer first; draw false: the upload only). False when nothing was drawn.
bool VulkanBackend::LayerDraw(Image& dst, Image& layer, std::vector<uint32_t>& pending, uint32_t lw, uint32_t lh,
                              bool draw, float x, float y, float vw, float vh) {
    if (!layer.image) {
        if (!CreateImage(layer, kColorFormat, lw, lh, 1, 1, false, false,
                         VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)) return false;
        if (pending.empty()) pending.assign(size_t(lw) * lh, 0);   // clear until made
    }
    if (!pending.empty()) {
        VkDeviceSize at = Upload(pending.data(), pending.size() * sizeof(uint32_t), 16);
        Barrier(layer, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
        VkBufferImageCopy c{};
        c.bufferOffset = at;
        c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
        c.imageExtent = {lw, lh, 1};
        d_.vkCmdCopyBufferToImage(cmd_, ring_, layer.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
        pending.clear();
    }
    if (!draw) return false;
    const uint64_t vs = 0xF113000000000001ull, ps = 0xF113000000000002ull;   // the quick menu's shaders
    PipeKey k{};
    k.vs = vs; k.ps = ps; k.topo = 2; k.wmask = 0xF; k.has_rt = 1; k.samples = 1;
    k.blend = 1; k.src = 1; k.dst = 0x303;
    Module(vs, [] {
        return std::string("struct VO { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
                           "VO main(uint id : SV_VertexID) { VO o; float2 p = float2((id << 1) & 2, id & 2);\n"
                           "o.uv = p; o.pos = float4(p * 2 - 1, 0, 1); return o; }\n");
    }, true);
    Module(ps, [] {
        return std::string("Texture2D tex0 : register(t0);\nSamplerState smp0 : register(s0);\n"
                           "struct VO { float4 pos : SV_Position; float2 uv : TEXCOORD0; };\n"
                           "float4 main(VO i) : SV_Target { return tex0.Sample(smp0, i.uv); }\n");
    }, false);
    VkPipeline pipe = Pipeline(k);
    if (!quick_sampler_) {
        VkSamplerCreateInfo ci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
        ci.magFilter = ci.minFilter = VK_FILTER_LINEAR;
        ci.addressModeU = ci.addressModeV = ci.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
        d_.vkCreateSampler(dev_, &ci, nullptr, &quick_sampler_);
    }
    if (!pipe || !quick_sampler_) return false;
    Barrier(layer, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    Barrier(dst, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL);
    VkRenderingAttachmentInfo ca{VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO};
    ca.imageView = dst.view; ca.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    ca.loadOp = VK_ATTACHMENT_LOAD_OP_LOAD; ca.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    VkRenderingInfo ri{VK_STRUCTURE_TYPE_RENDERING_INFO};
    ri.renderArea = {{0, 0}, {dst.w, dst.h}}; ri.layerCount = 1;
    ri.colorAttachmentCount = 1; ri.pColorAttachments = &ca;
    d_.vkCmdBeginRendering(cmd_, &ri);
    VkViewport vp{x, y, vw, vh, 0, 1};
    VkRect2D sc{{0, 0}, {dst.w, dst.h}};
    d_.vkCmdSetViewport(cmd_, 0, 1, &vp); d_.vkCmdSetScissor(cmd_, 0, 1, &sc);
    d_.vkCmdBindPipeline(cmd_, VK_PIPELINE_BIND_POINT_GRAPHICS, pipe);
    VkDescriptorImageInfo im{VK_NULL_HANDLE, layer.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL};
    VkDescriptorImageInfo sm{quick_sampler_, VK_NULL_HANDLE, VK_IMAGE_LAYOUT_UNDEFINED};
    VkWriteDescriptorSet w[2]{};
    for (auto& x : w) { x.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; x.descriptorCount = 1; }
    w[0].dstBinding = 2; w[0].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE; w[0].pImageInfo = &im;
    w[1].dstBinding = 6; w[1].descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER; w[1].pImageInfo = &sm;
    PushSet(2, w);
    d_.vkCmdDraw(cmd_, 3, 1, 0, 0);
    d_.vkCmdEndRendering(cmd_);
    Barrier(dst, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    return true;
}

// Text is lettered with square pixels at the picture's height, and the picture is stretched to the display's
// aspect: *sx undoes that stretch across, *up how much larger than lettered it is drawn (at most 40 pixels tall).
void VulkanBackend::TextScale(const Image& dst, float* sx, float* up) {
    int mode = ngb_pc_setting(7);
    float aspect = mode == 0 ? 4.0f / 3 : mode == 2 ? 16.0f / 10 : mode == 3 ? float(ngb_aspect_21_9())
                 : mode == 4 ? 32.0f / 9 : 16.0f / 9;
    *sx = float(dst.w) / (float(dst.h) * aspect);
    ngb_fps_cap(int(dst.h), up);
}

void VulkanBackend::FpsCounter(Image& dst) {
    if (!qk_.fps) return;
    ngb_fps_target_h = int(dst.h);   // (lettered at this height from the next change)
    float sx, up;
    TextScale(dst, &sx, &up);
    // (not lettered yet, the game's font not loaded: the presenter's own letters meanwhile)
    if (TextLayerDraw(dst, fps_layer_, fps_pending_, fps_lettered_, dst.h * 0.012f * sx, dst.h * 0.004f))
        nv2a_fps_drawn_outside = 1;
}

// The port's version in the bottom right corner while the main menu is up (#207), in from the edges as the
// counter is from its corner.
void VulkanBackend::VersionLabel(Image& dst) {
    if (!qk_.version) {
        if (!version_pending_.empty() && version_layer_.image)
            TextLayerDraw(dst, version_layer_, version_pending_, false, 0, 0);
        return;
    }
    ngb_fps_target_h = int(dst.h);
    if (!version_w_) return;
    float sx, up;
    TextScale(dst, &sx, &up);
    float x = dst.w - dst.h * 0.012f * sx - version_w_ * sx * up;
    float y = dst.h - dst.h * 0.012f - version_h_ * up;
    TextLayerDraw(dst, version_layer_, version_pending_, true, x, y);
}

// Bow Crosshair (#228): the game's glow at an arrow's head a little right of and below the middle of the picture (where
// arrows land, #230), whatever the display's shape -- round (TextScale's sx undoes the picture's stretch to the
// display's aspect) and about 2% of the height across, a small dot as NG2's.
void VulkanBackend::Crosshair(Image& dst) {
    if (!crosshair_made_) return;
    float sx, up;   // (up: the text's, unused here)
    TextScale(dst, &sx, &up);
    float size = dst.h * 0.0275f;   // (the glow 80% of the picture: about 2.2% of the height)
    // Where arrows land (#230): a user's shot into a wall stuck 17 px right and 17 px low of the middle at 2560x1440
    // 16:9 = 1.2% of the height each way (kept in heights, so the same angle at other aspects). The Strongbow's fly
    // straight to the middle: the dot there. A wider Field of View shows that angle nearer the middle (crosshair_k).
    const bool straight = qk_.crosshair == 2;
    float right = straight ? 0.0f : dst.h * 0.012f * qk_.crosshair_k * sx, down = straight ? 0.0f : dst.h * 0.012f * qk_.crosshair_k;
    LayerDraw(dst, crosshair_layer_, crosshair_pending_, kCrosshairSize, kCrosshairSize, true,
              dst.w * 0.5f + right - size * sx * 0.5f, dst.h * 0.5f + down - size * 0.5f, size * sx, size);
}
