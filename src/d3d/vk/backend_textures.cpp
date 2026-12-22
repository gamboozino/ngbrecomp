// Vulkan backend: texture upload/eviction, samplers, shaders, pipelines, and cache.
#include "vk/backend_internal.h"

namespace gpu::vk_internal {

// A map's pack picture with its doors painted on (#356): each texel of the game's map whose palette entry is a
// door's (kMapDoorFirst..kMapDoorLast) fills its part of the picture with that entry's colour now. A copy, top
// level only (a .dds decoded first): the loader's picture stays door-free for the next state.
static constexpr uint32_t kMapDoorFirst = 224, kMapDoorLast = 254;
static std::shared_ptr<const PackPic> PaintMapDoors(const std::shared_ptr<const PackPic>& src, const TextureDesc& d,
                                                    const uint8_t* guest, const uint32_t* palette) {
    if (src->w < d.width || src->h < d.height || src->off.empty()) {
        static int told;
        if (told < 8 && ++told)
            std::fprintf(stderr, "[D3D] texture pack: a map's picture of %ux%u is smaller than the map: drawn without its doors\n",
                         src->w, src->h);
        return src;
    }
    static const uint32_t* ident = [] {   // a palette whose colours are their own index: the texels' entries
        static uint32_t p[256];
        for (uint32_t i = 0; i < 256; i++) p[i] = i;
        return p;
    }();
    std::vector<uint8_t> idx;
    uint32_t pitch = 0;
    DecodeLevel(d, 0, 0, guest, ident, idx, pitch);
    if (idx.size() != size_t(d.width) * d.height * 4) return src;
    auto p = std::make_shared<PackPic>();
    p->ok = true;
    p->host = Host::BGRA8;
    p->w = src->w;
    p->h = src->h;
    p->levels = 1;
    p->off.push_back(0);
    if (src->host == Host::BGRA8)
        p->bytes.assign(src->bytes.begin() + src->off[0], src->bytes.begin() + src->off[0] + size_t(p->w) * p->h * 4);
    else
        DecodeBC(src->host, src->bytes.data() + src->off[0], p->w, p->h, p->bytes);
    if (p->bytes.size() != size_t(p->w) * p->h * 4) return src;
    for (uint32_t y = 0; y < d.height; y++) {
        const uint32_t y0 = uint32_t(uint64_t(y) * p->h / d.height), y1 = uint32_t(uint64_t(y + 1) * p->h / d.height);
        for (uint32_t x = 0; x < d.width; x++) {
            const uint8_t e = idx[(size_t(y) * d.width + x) * 4];
            if (e < kMapDoorFirst || e > kMapDoorLast) continue;
            const uint32_t c = palette[e];
            const uint32_t x0 = uint32_t(uint64_t(x) * p->w / d.width), x1 = uint32_t(uint64_t(x + 1) * p->w / d.width);
            for (uint32_t yy = y0; yy < y1; yy++)
                for (uint32_t xx = x0; xx < x1; xx++) std::memcpy(&p->bytes[(size_t(yy) * p->w + xx) * 4], &c, 4);
        }
    }
    p->opaque = true;
    for (size_t i = 3; i < p->bytes.size() && p->opaque; i += 4) p->opaque = p->bytes[i] == 0xFF;
    return p;
}

// The port's own pages at High (src/pause_tab.c, Menu Resolution, #356): a larger picture drawn in place of a texture
// of theirs, by its address, while the texture's first texel has the mark given with it. 0xAARRGGBB; px null: none
// any more. From the title's thread; the renderer's reads them as it binds the texture.
struct LargePic {
    uint32_t mark = 0;
    std::shared_ptr<const PackPic> pic;
};
static std::mutex g_large_lock;
static std::unordered_map<uint32_t, LargePic> g_large;
static std::atomic<int> g_large_n{0};

static std::shared_ptr<const PackPic> LargeFor(const TextureDesc& d, const uint8_t* guest) {
    if (!g_large_n.load(std::memory_order_acquire) || d.format != 0x06 || d.cube) return nullptr;   // (A8R8G8B8, swizzled)
    std::lock_guard l(g_large_lock);
    auto it = g_large.find(d.data & 0x0FFFFFFF);
    if (it == g_large.end()) return nullptr;
    uint32_t first;
    std::memcpy(&first, guest, 4);
    return (first & 0xFFFFFF) == it->second.mark ? it->second.pic : nullptr;
}

extern "C" void ngb_texture_hd(uint32_t data, uint32_t mark, const uint32_t* px, int w, int h) {
    const uint32_t at = data & 0x0FFFFFFF;
    if (!px && !g_large_n.load(std::memory_order_acquire)) return;
    LargePic n;
    if (px) {
        auto p = std::make_shared<PackPic>();
        p->ok = true;
        p->w = uint32_t(w);
        p->h = uint32_t(h);
        p->opaque = false;   // (one level: made larger or as it is, hardly ever smaller)
        p->off.push_back(0);
        p->bytes.resize(size_t(w) * size_t(h) * 4);
        std::memcpy(p->bytes.data(), px, p->bytes.size());   // (BGRA in memory, as the image's)
        n.mark = mark;
        n.pic = std::move(p);
    }
    std::lock_guard l(g_large_lock);
    if (px) g_large[at] = std::move(n);
    else g_large.erase(at);
    g_large_n.store(int(g_large.size()), std::memory_order_release);
}

// Textures not used for a while give their memory back (#81). Each texture the game puts at a new address made
// an image that stayed for the rest of the session, so a long one -- the game streaming area after area into
// different memory -- filled the card's memory until an image could no longer be made and that texture was drawn
// black, which nothing but a restart cleared (the game's soft reset keeps the renderer). Retired, not destroyed:
// a frame still in flight may read it. Returns how many went.
size_t VulkanBackend::EvictTextures(uint32_t idle_frames) {
    static const bool off = std::getenv("NGB_D3D_NO_EVICT") != nullptr;   // NGB_D3D_NO_EVICT=1: kept, as before 0.9.29
    if (off) return 0;
    size_t n = 0;
    for (auto it = textures_.begin(); it != textures_.end();) {
        if (it->second.img.image && frame_ - it->second.used > idle_frames) {
            Retire(it->second.img);
            it = textures_.erase(it);
            n++;
        } else {
            ++it;
        }
    }
    return n;
}

// a texture stage: a target the title draws into and reads back, or a texture from guest memory
VkImageView VulkanBackend::BindTexture(const State& s, int stage, TexInfo& info, bool& from_target) {
    info = TexInfo{};
    from_target = false;
    uint32_t hdr = s.textures[size_t(stage)];
    TextureDesc d;
    if (!hdr || !Describe(hdr, d)) return VK_NULL_HANDLE;
    const FormatInfo& fi = Format(d.format);
    info.kind = d.cube ? kTexCube : d.depth > 1 ? kTex3D : kTex2D;
    info.rect = d.linear;
    // a render target read as a texture
    // (targets are keyed by the surface's physical address, the description has the virtual one)
    auto tit = FindRead(uint64_t(d.data & 0x7FFFFFFFu) << 1 | (fi.depth ? 1 : 0));
    // A bump map (V8U8: nothing renders into that) or a mip chain is never a target: the game has put a
    // texture where it once drew, and the target left behind is not it (#16: the pond's ripple maps,
    // read as the target that memory had held, a picture of something else).
    // DXT and P8 are never drawn into either (#81: DXT backdrops read as the target once there, black).
    bool never_target = d.format == 0x28 || d.format == 0x17 || d.levels > 1 || fi.compressed || d.format == 0x0B;
    // And a target whose memory the CPU has written since it was last drawn into holds a texture now (#81):
    // the target goes, and the texture is read from memory.
    static const bool keep_stale = std::getenv("NGB_D3D_KEEP_STALE_TARGETS") != nullptr;
    if (tit != targets_.end() && !keep_stale && tit->second.stamped && &tit->second != draw_rt_ &&
        &tit->second != bound_rt_ && &tit->second != bound_ds_) {
        uint64_t now;
        if (TargetStamp(tit->second, now) && now != tit->second.stamp) {
            Target& t = tit->second;
            static int told;
            if (told < 32 && ++told)
                std::fprintf(stderr, "[D3D] target @%08X %ux%u: memory rewritten since drawn, read as texture fmt %X %ux%u\n",
                             t.addr, t.gw, t.gh, d.format, d.width, d.height);
            Retire(t.img);
            if (t.ms.image) Retire(t.ms);
            if (t.fb.image) Retire(t.fb);
            const uint64_t base = tit->first & ~kReplayBits;   // the other passes' (frame interpolation) go too
            targets_.erase(tit);
            tit = targets_.end();
            for (uint64_t i = 0; i <= kReplaysMost; i++) {
                auto tw = targets_.find(base | i << kReplayShift);
                if (tw != targets_.end() && &tw->second != draw_rt_ && &tw->second != bound_rt_ &&
                    &tw->second != bound_ds_) {
                    Retire(tw->second.img);
                    if (tw->second.ms.image) Retire(tw->second.ms);
                    if (tw->second.fb.image) Retire(tw->second.fb);
                    targets_.erase(tw);
                }
            }
        }
    }
    if (tit != targets_.end() && !d.cube && d.depth == 1 && never_target) {
        static std::set<uint32_t> told;
        if (told.size() < 32 && told.insert(d.data).second)
            std::fprintf(stderr, "[D3D] texture @%08X fmt %X %ux%u levels %u: a target's memory (%ux%u), read as the texture\n",
                         d.data, d.format, d.width, d.height, d.levels, tit->second.gw, tit->second.gh);
    } else if (tit != targets_.end() && !d.cube && d.depth == 1) {
        Target& t = tit->second;
        if ((d.width != t.gw || d.height != t.gh) && told_size_.size() < 32 && told_size_.insert(d.data).second)
            std::fprintf(stderr, "[D3D] texture @%08X fmt %X %ux%u reads a target of %ux%u\n", d.data, d.format, d.width,
                         d.height, t.gw, t.gh);
        if (&t == bound_rt_ || &t == bound_ds_) EndRendering();
        if (&t == draw_rt_ && !t.img.depth) {
            // The draw reads the target it draws into (a glow or water pass building on its last picture):
            // Vulkan leaves sampling an image while it is the colour attachment undefined (validation VUID
            // 00344; AMD read the old picture, other drivers need not). It reads a copy of the picture as
            // it is before the draw, which is what such a pass can count on the console too.
            if (!t.fb.image && told_size_.size() < 64 && told_size_.insert(d.data | 1).second)
                std::fprintf(stderr, "[D3D] target @%08X %ux%u read by a draw into it: from a copy\n", d.data, t.gw, t.gh);
            if (t.fb.image && (t.fb.w != t.img.w || t.fb.h != t.img.h)) Retire(t.fb);
            if (!t.fb.image && !CreateImage(t.fb, t.img.format, t.img.w, t.img.h, 1, 1, false, false,
                                            VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, 1, false))
                return VK_NULL_HANDLE;
            Barrier(t.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
            Barrier(t.fb, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
            VkImageCopy c{};
            c.srcSubresource = c.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
            c.extent = {t.img.w, t.img.h, 1};
            d_.vkCmdCopyImage(cmd_, t.img.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, t.fb.image,
                              VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
            Barrier(t.fb, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
            from_target = true;
            return t.fb.view;
        }
        if (t.img.depth) info.shadow = (d.format == 0x2C || d.format == 0x30) ? 2 : 1;
        static const bool shbar = std::getenv("NGB_D3D_SHADOW_BARRIER") != nullptr;   // #50 test: everything before, done
        if (shbar && t.img.depth) {
            EndRendering();
            VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER};
            mb.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT;
            mb.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
            d_.vkCmdPipelineBarrier(cmd_, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 1, &mb,
                                    0, nullptr, 0, nullptr);
        }
        Barrier(t.img, t.img.depth ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL : VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
        from_target = true;
        return t.img.view;
    }
    if (fi.host == Host::None || info.kind == kTex3D) return VK_NULL_HANDLE;
    // the texture's bytes and palette
    uint32_t bytes = TotalSize(d);
    const uint8_t* guest = static_cast<const uint8_t*>(HostPtr(d.data));
    // its bytes' signature, once a frame: hashed again at every draw that used it, it was a tenth of the
    // game thread's time in busy scenes (#17); a texture rewritten between two draws of one frame is seen
    // changed from the next frame on. And hashed again only when its pages were written since: every texture
    // of a frame hashed whole each frame was the game thread's largest cost in busy scenes on older CPUs (#69).
    // The stamp comes first -- it protects the pages, so a write while hashing changes the next one.
    uint64_t sig;
    {
        uint64_t mk = uint64_t(d.data) << 32 ^ uint64_t(d.format) << 24 ^ uint64_t(d.width) << 12 ^ d.height ^
                      uint64_t(bytes) << 40;
        auto& m = sig_memo_[mk];
        if (m.frame == frame_ + 1) {
            sig = m.sig;
        } else {
            uint64_t stamp = 0;
            bool stamped = nv2a_dirty_stamp(guest, bytes, &stamp) != 0;
            static const int check = [] { const char* e = std::getenv("NGB_D3D_STAMP_CHECK"); return e ? std::atoi(e) : 0; }();
            static const bool off = [] { const char* e = std::getenv("NGB_D3D_TEX_STAMP"); return e && *e == '0'; }();
            if (off || !(stamped && m.stamped && m.stamp == stamp && m.frame)) {
                m.sig = Hash(guest, bytes, uint64_t(d.format) << 32 | d.width << 16 | d.height);
            } else if (check) {   // NGB_D3D_STAMP_CHECK=1: a texture the stamp calls unchanged, hashed anyway
                static unsigned long checked, wrong;
                uint64_t h = Hash(guest, bytes, uint64_t(d.format) << 32 | d.width << 16 | d.height);
                checked++;
                if (h != m.sig) {
                    wrong++;
                    std::fprintf(stderr, "[STAMP] changed unseen: %08X %ux%u fmt %02X (%u bytes)\n", d.data, d.width,
                                 d.height, d.format, bytes);
                    m.sig = h;
                }
                if (checked % 20000 == 0)
                    std::fprintf(stderr, "[STAMP] %lu reused, %lu changed unseen\n", checked, wrong);
            }
            sig = m.sig;
            m.frame = frame_ + 1;
            m.stamp = stamp;
            m.stamped = stamped;
        }
        if (sig_memo_.size() > 65536) sig_memo_.clear();
    }
    const uint32_t* palette = nullptr;
    const uint64_t sig_bytes = sig;   // (before the palette: a map's id hashes its own part of it, below)
    if (d.format == 0x0B && s.palettes[size_t(stage)]) {
        uint32_t pal = s.palettes[size_t(stage)];
        palette = static_cast<const uint32_t*>(HostPtr(ResourceDataOf(pal)));
        sig = Hash(palette, 1024, sig);
    }
    const bool pack_en = pgraph_vk_texpack_enabled();
    if (pack_en != pack_enabled_last_) {
        pack_enabled_last_ = pack_en;
        for (auto& kv : textures_) {
            Tex& t = kv.second;
            if (!t.img.image) continue;
            if (!pack_en) {
                if (!pgraph_vk_texpack_is_mem(t.pack_id ? t.pack_id : t.sig)) {
                    t.pack_wait = false;
                    if (t.pack)
                        t.sig = 0;
                }
            } else if (!t.pack && (pgraph_vk_texpack_has(t.sig) || (t.map_id && pgraph_vk_texpack_has(t.map_id)))) {
                t.sig = 0;
            }
        }
    }
    uint64_t key = uint64_t(d.data) << 8 | d.format;
    Tex& tx = textures_[key];
    // a bump map (the next stage's texture mode 6 or 7 reads this one): V8U8, its signed bytes decoded
    // texel by texel in the shader (gpu/shaders.cpp bumpduv), not by the sampler's filter
    bool bump_src = s.ps && stage < 3 && (d.format == 0x28 || d.format == 0x17) && [&] {
        uint32_t m = (s.rs[kRsPsTextureModes] >> ((stage + 1) * 5)) & 0x1F;
        return m == 6 || m == 7;
    }();
    // Anisotropic filtering on: a texture the game gives no smaller levels gets them made, as xemu's
    // smooth filtering does -- sampled at its top level only, a detailed texture (gold leaf, rock, wood)
    // sparkles and shimmers in the distance whenever the camera moves. Opaque ones only: averaging a
    // cut-out's alpha would thin it away with distance.
    auto pow2 = [](uint32_t v) { return v && !(v & (v - 1)); };
    bool bc = fi.host == Host::BC1 || fi.host == Host::BC2 || fi.host == Host::BC3;
    bool mip_candidate = aniso_level_ > 0 && d.levels == 1 && !d.cube && (TextureFormat(fi.host) == kColorFormat || bc) &&
                         d.width >= 8 && d.height >= 8 && pow2(d.width) && pow2(d.height) &&
                         d.format != 0x28 && d.format != 0x17;
    if (tx.img.image && tx.sig == sig && (tx.pack || (tx.img.w == d.width && tx.img.h == d.height)) &&
        (tx.gen == 2 || tx.gen == (mip_candidate ? 1 : 0)) &&
        !(tx.pack_wait && pack_loader_ && pack_loader_->Ready(tx.pack_id))) {   // (its pack picture now ready: made again)
        tx.used = frame_;
        if (bump_src) {
            info.flags |= kTexSigned;
            bump_key_ = key;
        }
        return tx.img.view;
    }
    // The level maps (#356): 512x512 P8, their art in palette entries 0..223 and each door, wall or switch an entry
    // of 224..254 the game recolours as it changes (yellow, red, blue), the pixels never. Every door state made a
    // texture id of its own, hundreds a map for a pack to cover; map_id leaves those entries out, so one picture
    // serves every state, the doors painted onto it in their colours of the moment (PaintMapDoors). Worked out
    // here, past the reuse above: a changed signature always comes this far, an unchanged one never needs it.
    uint64_t map_id = 0;
    if (palette && d.width == 512 && d.height == 512 && d.levels == 1 && !d.cube && !d.linear && d.depth == 1)
        map_id = Hash(palette, kMapDoorFirst * 4, sig_bytes ^ 0x4D41500000000000ull);
    // A map is told from the menus' sheets (512x512 P8 too, entries 224..254 plain art in them) only by those entries
    // changing: seen once with other colours there, it is dumped under map_id (NV2A_TEX_DUMP), its first state under
    // its own id as before. Looked up, map_id is only ever a picture a pack put there.
    static std::unordered_map<uint64_t, uint64_t> map_first;   // map_id: the first full signature seen
    static std::set<uint64_t> map_changed;                     // map_ids seen with their doors changed
    static const bool map_dump = [] { const char* e = std::getenv("NV2A_TEX_DUMP"); return e && *e; }();
    if (map_id && map_dump) {
        if (map_first.size() > 4096) map_first.clear();
        auto [it, fresh] = map_first.emplace(map_id, sig);
        if (!fresh && it->second != sig) map_changed.insert(map_id);
    }
    if (tx.img.image) Retire(tx.img);   // made again: the old one goes when no frame in flight uses it
    uint32_t faces = d.cube ? 6 : 1;
    VkFormat fmt = TextureFormat(fi.host);
    bool decode_bc = bc && !bc_;
    if (decode_bc) fmt = kColorFormat;
    uint32_t levels = d.levels;
    std::vector<uint8_t> top;
    tx.gen = 0;
    tx.pack = false;
    // Texture packs (#249): a texture's id is its signature (its bytes, palette, format and size), the picture
    // <id>.png in NV2A_TEX_REPLACE's folder (<data>/textures, src/main.c) is drawn in its place at its own size
    // (the same aspect ratio: coordinates are fractions of it), and NV2A_TEX_DUMP=<dir> writes each one as the
    // game has it, under that name. Plain 2D colour textures only: not cube maps, bump maps, nor linear ones,
    // whose coordinates count texels.
    static const bool pack_on = pgraph_vk_texpack_active();
    static const bool pack_dump = [] { const char* e = std::getenv("NV2A_TEX_DUMP"); return e && *e; }();
    bool pack_candidate = pack_on && !d.cube && !d.linear && !bump_src && (fi.host == Host::BGRA8 || bc);
    uint32_t tw = d.width, th = d.height;   // the top level's size
    static std::set<uint64_t> pack_failed;   // pictures the GPU could not hold: the game's own, not read again
    std::shared_ptr<const PackPic> pic;      // the pack's picture drawn
    bool pack_wait = false, pack_blit = false;   // (blit: its chain made here, from its top level)
    // the id the pack's picture is under: the texture's own, else a map's without its doors (painted on below)
    uint64_t pack_id = sig;
    bool doors = false;
    if (pack_candidate && map_id && !pgraph_vk_texpack_has(sig) && pgraph_vk_texpack_has(map_id)) {
        pack_id = map_id;
        doors = true;
    }
    tx.pack_id = pack_id;
    tx.map_id = map_id;
    if (auto large = LargeFor(d, guest); large && !pack_failed.count(pack_id) && large->w <= image_max_ && large->h <= image_max_) {
        pic = std::move(large);
        tw = pic->w;
        th = pic->h;
        tx.pack = true;
        tx.gen = 2;
        fmt = kColorFormat;
        levels = 1;
    } else if (pack_candidate && !pack_failed.count(pack_id) && pgraph_vk_texpack_has(pack_id)) {
        if (!pack_loader_) {
            const char* e = std::getenv("NGB_TEXPACK_CACHE_MB");
            const size_t mb = e && std::atoi(e) > 0 ? size_t(std::atoi(e)) : 1024;
            pack_loader_ = std::make_unique<PackLoader>(bc_, mb << 20);
        }
        // read here and now: NGB_TEXPACK_SYNC=1, and a replacement made at run time (in memory already)
        static const bool sync = [] { const char* e = std::getenv("NGB_TEXPACK_SYNC"); return e && *e == '1'; }();
        auto got = pack_loader_->Get(pack_id, sync || pgraph_vk_texpack_is_mem(pack_id));
        bool src_chain = false;   // a .dds's chain, made again from the painted top level
        bool painted_on = false;
        if (got && got->ok && doors) {
            // the last few door states painted kept (a door blinking between two is painted twice, not each time)
            struct Painted { uint64_t sig, id; std::shared_ptr<const PackPic> pic; };
            static std::vector<Painted> painted;
            src_chain = got->levels > 1;
            auto hit = std::find_if(painted.begin(), painted.end(), [&](const Painted& p) { return p.sig == sig && p.id == pack_id; });
            if (hit != painted.end()) {
                got = hit->pic;
                painted_on = true;
            } else {
                const auto t0 = std::chrono::steady_clock::now();
                auto src = got;
                got = PaintMapDoors(src, d, guest, palette);
                painted_on = got != src;
                static int told;
                if (painted_on && told < 16 && ++told)
                    std::fprintf(stderr, "[D3D] texture pack: map %016llx doors painted in %.1f ms\n", (unsigned long long)pack_id,
                                 std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count());
                if (painted_on && got->bytes.size() <= (16u << 20)) {   // up to 2048x2048: 64 MB at most
                    if (painted.size() >= 4) painted.erase(painted.begin());
                    painted.push_back({sig, pack_id, got});
                }
            }
        }
        // at most 8192 a side (and the GPU's own limit)
        const uint32_t pack_max = std::min(image_max_, 8192u);
        if (!got) pack_wait = true;
        else if (got->ok && got->w <= pack_max && got->h <= pack_max) {
            pic = got;
            tw = pic->w;
            th = pic->h;
            tx.pack = true;
            tx.gen = 2;
            fmt = pic->host == Host::BGRA8 ? kColorFormat : TextureFormat(pic->host);
            // a .dds's chain as it has it; a picture's made as for the game's own textures (above): opaque ones,
            // and those the game gave its own (its cut-outs thin with distance on the console too); averaging the
            // alpha of a cut-out the game drew from one level would thin it away, so that one stays one level
            levels = pic->levels;
            if (levels == 1 && pic->host == Host::BGRA8 && (pic->opaque || d.levels > 1 || src_chain)) {
                while ((std::max(tw, th) >> levels) > 0) levels++;
                pack_blit = levels > 1;
            }
            static int told;
            if (told < 16 && ++told)
                std::fprintf(stderr, "[D3D] texture pack: %016llx (%ux%u fmt %X) drawn from %ux%u%s%s\n",
                             (unsigned long long)pack_id, d.width, d.height, d.format, tw, th,
                             pic->host == Host::BGRA8 ? "" : pic->host == Host::BC1 ? " DXT1" : pic->host == Host::BC2 ? " DXT3" : pic->host == Host::BC7 ? " BC7" : " DXT5",
                             painted_on ? ", the map's doors painted on" : "");
        } else {
            pack_failed.insert(pack_id);
            if (got->ok) {
                static int told;
                if (told < 16 && ++told)
                    std::fprintf(stderr, "[D3D] texture pack: %016llx is %ux%u, past %u: the game's own is drawn\n",
                                 (unsigned long long)pack_id, got->w, got->h, pack_max);
            }
        }
    }
    static const bool miplog = std::getenv("NGB_D3D_MIPLOG") != nullptr;
    if (miplog) {   // debugging: which textures have one level, and their format
        static int n;
        if (d.levels == 1 && !d.cube && n < 300) {
            n++;
            std::fprintf(stderr, "[MIP] tex %08X fmt %X %ux%u host %d candidate %d\n", d.data, d.format, d.width, d.height,
                         int(fi.host), mip_candidate);
        }
    }
    if (mip_candidate && !tx.pack) {
        uint32_t pitch = 0;
        DecodeLevel(d, 0, 0, guest, palette, top, pitch);
        if (bc && !top.empty()) {   // DXT: decoded here, the chain made from the texels
            std::vector<uint8_t> raw;
            raw.swap(top);
            DecodeBC(fi.host, raw.data(), d.width, d.height, top);
        }
        bool opaque = !top.empty();
        for (size_t i = 3; opaque && i < top.size(); i += 4) opaque = top[i] == 0xFF;
        if (opaque) {
            levels = 1;
            while ((std::max(d.width, d.height) >> levels) > 0) levels++;
            tx.gen = 1;
            fmt = kColorFormat;
        } else {
            tx.gen = 2;        // not to be made: the same whatever the setting
        }
    }
    auto make = [&] {
        return CreateImage(tx.img, fmt, tw, th, faces, levels, false, d.cube,
                           VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT |
                               (tx.gen == 1 || tx.pack ? VK_IMAGE_USAGE_TRANSFER_SRC_BIT : 0), 1, false);
    };
    if (!make()) {   // out of memory: what this frame and the last didn't use goes, and once more (#81)
        size_t gone = EvictTextures(2);
        std::fprintf(stderr, "[D3D] texture %08X %ux%u: no memory, %zu idle textures freed\n", d.data, d.width, d.height,
                     gone);
        if (!gone || !make()) {
            if (tx.pack) {   // a pack's picture too big for what is free: the game's own texture from now on
                pack_failed.insert(pack_id);
                std::fprintf(stderr, "[D3D] texture pack: %016llx (%ux%u) left out, no memory for it\n",
                             (unsigned long long)pack_id, tw, th);
            }
            tx.pack = false;
            return VK_NULL_HANDLE;
        }
    }
    tx.sig = sig;
    tx.used = frame_;
    tx.pack_wait = pack_wait;
    // NGB_D3D_TEXDUMP=dir: the first textures' top level, as DDS (DXT) or PPM (BGRA), to check the data
    static const char* texdump = std::getenv("NGB_D3D_TEXDUMP");
    static int texdumped;
    if (texdump && texdumped < 40) {
        texdumped++;
        DumpTexture(d, fi, guest, palette, texdump, nullptr);
    }
    if (pack_dump && pack_candidate && !tx.pack && !pack_wait && !pgraph_vk_texpack_is_own(d.data)) {   // written once an id, by texpack.c's own thread
        std::vector<uint8_t> px;
        if (tx.gen == 1) px = top;
        else {
            uint32_t pitch = 0;
            DecodeLevel(d, 0, 0, guest, palette, px, pitch);
            if (bc && !px.empty()) {
                std::vector<uint8_t> raw;
                raw.swap(px);
                DecodeBC(fi.host, raw.data(), d.width, d.height, px);
            }
        }
        // a map whose doors were seen to change: under its door-free id too, one picture for all their states (#356)
        if (map_id && map_changed.count(map_id) && px.size() == size_t(d.width) * d.height * 4)
            pgraph_vk_texpack_dump(map_id, px.data(), int(d.width), int(d.height), VK_FORMAT_B8G8R8A8_UNORM,
                                   VkComponentMapping{VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
                                                      VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY});
        if (px.size() == size_t(d.width) * d.height * 4)
            pgraph_vk_texpack_dump(sig, px.data(), int(d.width), int(d.height), VK_FORMAT_B8G8R8A8_UNORM,
                                   VkComponentMapping{VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY,
                                                      VK_COMPONENT_SWIZZLE_IDENTITY, VK_COMPONENT_SWIZZLE_IDENTITY});
    }
    EndRendering();
    Barrier(tx.img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    std::vector<uint8_t> out;
    if (pic) {   // the pack's picture, each level it has in bands of rows the upload ring holds (DXT: rows of blocks)
        const bool blocks = pic->host != Host::BGRA8;
        for (uint32_t l = 0; l < (pack_blit ? 1u : levels); l++) {
            const uint32_t lw = std::max(tw >> l, 1u), lh = std::max(th >> l, 1u);
            const uint32_t unit = blocks ? 4 : 1;                       // pixel rows a row of the data holds
            const size_t row = PackPic::LevelBytes(pic->host, lw, unit);  // its bytes
            const uint32_t units = (lh + unit - 1) / unit;
            const uint32_t per = std::max(1u, uint32_t((kRingSize / 4) / row));
            for (uint32_t u = 0; u < units; u += per) {
                const uint32_t n = std::min(per, units - u);
                VkDeviceSize at = Upload(pic->bytes.data() + pic->off[l] + size_t(u) * row, VkDeviceSize(n) * row, 16);
                VkBufferImageCopy c{};
                c.bufferOffset = at;
                c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, l, 0, 1};
                c.imageOffset = {0, int32_t(u * unit), 0};
                c.imageExtent = {lw, std::min(n * unit, lh - u * unit), 1};
                d_.vkCmdCopyBufferToImage(cmd_, ring_, tx.img.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
            }
        }
    }
    for (uint32_t f = 0; f < (tx.pack ? 0 : faces); f++)
        for (uint32_t l = 0; l < d.levels; l++) {
            uint32_t pitch = 0;
            if (tx.gen == 1) out = top;   // the top level as decoded above (BGRA)
            else {
                DecodeLevel(d, l, f, guest, palette, out, pitch);
                if (decode_bc && !out.empty()) {
                    std::vector<uint8_t> raw;
                    raw.swap(out);
                    DecodeBC(fi.host, raw.data(), std::max(d.width >> l, 1u), std::max(d.height >> l, 1u), out);
                }
            }
            if (out.empty()) continue;
            if (bump_src && l == 0 && f == 0 && bumpcheck_) tx.check = out;
            if (bump_src && f == 0 && (l == 0 || std::getenv("NGB_D3D_BUMPLOG"))) {   // a bump map's first upload: its values, in the log (#16: they differ by machine)
                static int n;
                if (n++ < (std::getenv("NGB_D3D_BUMPLOG") ? 24 : 8)) {
                    int umin = 127, umax = -128, vmin = 127, vmax = -128;
                    for (size_t i = 0; i < out.size(); i += 4) {
                        umin = std::min(umin, int(int8_t(out[i]))); umax = std::max(umax, int(int8_t(out[i])));
                        vmin = std::min(vmin, int(int8_t(out[i + 1]))); vmax = std::max(vmax, int(int8_t(out[i + 1])));
                    }
                    std::fprintf(stderr, "[D3D] bump map @%08X %ux%u levels %u (level %u at +%X): u %d..%d v %d..%d, first bytes %02X%02X %02X%02X %02X%02X %02X%02X\n",
                                 d.data, d.width, d.height, d.levels, l, LevelOffset(d, l), umin, umax, vmin, vmax,
                                 guest[0], guest[1], guest[2], guest[3], guest[4], guest[5], guest[6], guest[7]);
                }
            }
            VkDeviceSize at = Upload(out.data(), out.size(), 16);
            VkBufferImageCopy c{};
            c.bufferOffset = at;
            c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, l, f, 1};
            c.imageExtent = {std::max(d.width >> l, 1u), std::max(d.height >> l, 1u), 1};
            d_.vkCmdCopyBufferToImage(cmd_, ring_, tx.img.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
        }
    if ((tx.gen == 1 || pack_blit) && levels > 1) {   // the rest of the chain, each level a 2:1 linear blit (a box filter) of the one above
        VkImageMemoryBarrier2 b{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2};
        b.srcStageMask = b.dstStageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT;
        b.srcAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        b.dstAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
        b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        b.image = tx.img.image;
        VkDependencyInfo di{VK_STRUCTURE_TYPE_DEPENDENCY_INFO};
        di.imageMemoryBarrierCount = 1;
        di.pImageMemoryBarriers = &b;
        for (uint32_t l = 1; l < levels; l++) {
            b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, l - 1, 1, 0, 1};
            d_.vkCmdPipelineBarrier2(cmd_, &di);
            VkImageBlit bl{};
            bl.srcSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, l - 1, 0, 1};
            bl.dstSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, l, 0, 1};
            bl.srcOffsets[1] = {int32_t(std::max(tw >> (l - 1), 1u)), int32_t(std::max(th >> (l - 1), 1u)), 1};
            bl.dstOffsets[1] = {int32_t(std::max(tw >> l, 1u)), int32_t(std::max(th >> l, 1u)), 1};
            d_.vkCmdBlitImage(cmd_, tx.img.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, tx.img.image,
                              VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &bl, VK_FILTER_LINEAR);
        }
        // all levels to TRANSFER_DST (the last is there already), then as one to shader reading
        b.subresourceRange = {VK_IMAGE_ASPECT_COLOR_BIT, 0, levels - 1, 0, 1};
        b.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL;
        b.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        b.srcAccessMask = VK_ACCESS_2_TRANSFER_READ_BIT;
        b.dstAccessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT;
        d_.vkCmdPipelineBarrier2(cmd_, &di);
    }
    Barrier(tx.img, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    tx.info = info;
    if (bump_src) {
        info.flags |= kTexSigned;
        bump_key_ = key;
        if (bumpcheck_) BumpCheck(tx, "after its upload");
    }
    return tx.img.view;
}

// NGB_D3D_BUMPCHECK=1: a bump map's top level read back from the GPU and compared with the bytes that were
// uploaded (#16: on Nvidia the water's shader sees other values than the texture holds in memory)
void VulkanBackend::BumpCheck(Tex& tx, const char* when) {
    static int n;
    if (n >= 12 || tx.check.empty() || !tx.img.image) return;
    n++;
    EndRendering();
    VkBuffer buf;
    VmaAllocation mem;
    VkBufferCreateInfo bci{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    bci.size = tx.check.size();
    bci.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    VmaAllocationCreateInfo aci{};
    aci.usage = VMA_MEMORY_USAGE_AUTO;
    aci.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_RANDOM_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    VmaAllocationInfo ai;
    if (vmaCreateBuffer(vma_, &bci, &aci, &buf, &mem, &ai) != VK_SUCCESS) return;
    VkImageLayout was = tx.img.layout;
    Barrier(tx.img, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL);
    VkBufferImageCopy c{};
    c.imageSubresource = {VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1};
    c.imageExtent = {tx.img.w, tx.img.h, 1};
    d_.vkCmdCopyImageToBuffer(cmd_, tx.img.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, buf, 1, &c);
    Barrier(tx.img, was);
    Submit();
    vmaInvalidateAllocation(vma_, mem, 0, VK_WHOLE_SIZE);
    const uint8_t* gpu = static_cast<const uint8_t*>(ai.pMappedData);
    const uint8_t* cpu = tx.check.data();
    size_t texels = tx.check.size() / 4, differ = 0;
    int umin = 127, umax = -128, vmin = 127, vmax = -128;
    for (size_t i = 0; i < texels; i++) {
        if (gpu[i * 4] != cpu[i * 4] || gpu[i * 4 + 1] != cpu[i * 4 + 1]) differ++;
        umin = std::min(umin, int(int8_t(gpu[i * 4]))); umax = std::max(umax, int(int8_t(gpu[i * 4])));
        vmin = std::min(vmin, int(int8_t(gpu[i * 4 + 1]))); vmax = std::max(vmax, int(int8_t(gpu[i * 4 + 1])));
    }
    VkMemoryPropertyFlags imf = 0, rf = 0;
    vmaGetAllocationMemoryProperties(vma_, tx.img.mem, &imf);
    vmaGetAllocationMemoryProperties(vma_, ring_mem_, &rf);
    std::fprintf(stderr,
                 "[D3D] bump map %s: the GPU's copy %s the upload (%zu of %zu texels differ; GPU u %d..%d v %d..%d; "
                 "first bytes GPU %02X%02X %02X%02X CPU %02X%02X %02X%02X; image %ux%u levels %u memory %X, ring memory %X)\n",
                 when, differ ? "DIFFERS from" : "matches", differ, texels, umin, umax, vmin, vmax, gpu[0], gpu[1], gpu[4], gpu[5],
                 cpu[0], cpu[1], cpu[4], cpu[5], tx.img.w, tx.img.h, tx.img.levels, imf, rf);
    vmaDestroyBuffer(vma_, buf, mem);
}

VkSampler VulkanBackend::Sampler(const State& s, int stage, const TexInfo& info) {
    const auto& t = s.tss[size_t(stage)];
    // D3DTEXF: 1 point, 2 linear, 3 anisotropic, 4 quincunx, 5 gaussian
    uint32_t mag = t[kTssMagFilter], min = t[kTssMinFilter], mip = t[kTssMipFilter];
    uint32_t au = t[kTssAddressU], av = t[kTssAddressV], aw = t[kTssAddressW], border = t[kTssBorderColor];
    // the console tests texel OP reference; Vulkan tests reference OP texel, so the sides swap
    static const uint8_t swap[8] = {0, 4, 2, 6, 1, 5, 3, 7};
    uint32_t cmp = info.shadow ? swap[uint32_t(Cmp(s.rs[kRsShadowFunc]))] : 0;
    // anisotropic filtering (a quality setting): linear with anisotropy, trilinear between levels
    bool smooth = aniso_level_ > 0 && !info.shadow;
    if (smooth) {
        mag = 2;
        min = 3;
        if (mip == 1) mip = 2;
    }
    uint64_t key = uint64_t(mag) | uint64_t(min) << 4 | uint64_t(mip) << 8 | uint64_t(au) << 12 | uint64_t(av) << 16 |
                   uint64_t(aw) << 20 | uint64_t(info.shadow ? 1 : 0) << 24 | uint64_t(border != 0) << 25 |
                   uint64_t(cmp) << 26 | uint64_t(t[kTssMaxMipLevel] & 15) << 30 | uint64_t(t[kTssMipLodBias]) << 34 |
                   uint64_t(smooth ? aniso_level_ : 0) << 50;
    auto it = samplers_.find(key);
    if (it != samplers_.end()) return it->second;
    VkSamplerCreateInfo ci{VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO};
    ci.magFilter = mag == 1 ? VK_FILTER_NEAREST : VK_FILTER_LINEAR;
    ci.minFilter = min == 1 ? VK_FILTER_NEAREST : VK_FILTER_LINEAR;
    ci.mipmapMode = mip == 2 ? VK_SAMPLER_MIPMAP_MODE_LINEAR : VK_SAMPLER_MIPMAP_MODE_NEAREST;
    ci.addressModeU = Address(au);
    ci.addressModeV = Address(av);
    ci.addressModeW = Address(aw);
    ci.maxLod = mip ? VK_LOD_CLAMP_NONE : 0.25f;
    static bool nomip = std::getenv("NGB_D3D_NOMIP") != nullptr;   // debugging: the top level only
    if (nomip) ci.maxLod = 0.25f;
    ci.borderColor = border ? VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE : VK_BORDER_COLOR_FLOAT_TRANSPARENT_BLACK;
    if (min == 3 && anisotropy_) {
        ci.anisotropyEnable = VK_TRUE;
        ci.maxAnisotropy = smooth ? float(aniso_level_) : 8.0f;
    }
    {
        ci.mipLodBias = std::clamp(LodBias(t[kTssMipLodBias]), -lod_bias_max_, lod_bias_max_);
        static const bool biaslog = std::getenv("NGB_D3D_BIASLOG") != nullptr;   // debugging: the biases used, once each
        static std::set<uint32_t> told;
        if (biaslog && told.size() < 64 && told.insert(t[kTssMipLodBias]).second)
            std::fprintf(stderr, "[D3D] lod bias %08X (%g) -> %g\n", t[kTssMipLodBias], Bits(t[kTssMipLodBias]), ci.mipLodBias);
    }
    ci.minLod = float(t[kTssMaxMipLevel]);
    if (!mip) ci.maxLod = ci.minLod + 0.25f;
    if (info.shadow) {
        ci.compareEnable = VK_TRUE;
        ci.compareOp = VkCompareOp(cmp);
        static const char* shmode = std::getenv("NGB_D3D_SHADOW_MODE");   // #50 test: nearest instead of linear
        if (shmode && !std::strcmp(shmode, "nearest")) ci.magFilter = ci.minFilter = VK_FILTER_NEAREST;
        ci.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;
        ci.anisotropyEnable = VK_FALSE;
    }
    VkSampler smp = VK_NULL_HANDLE;
    d_.vkCreateSampler(dev_, &ci, nullptr, &smp);
    samplers_[key] = smp;
    return smp;
}

VkShaderModule VulkanBackend::Module(uint64_t key, const std::function<std::string()>& src, bool vertex) {
    {
        std::lock_guard<std::recursive_mutex> g(cache_mu_);
        auto it = modules_.find(key);
        if (it != modules_.end()) return it->second;
    }
    std::string hlsl = src();
    // Left to the compiler thread only when it is new: a module whose SPIR-V an earlier session kept is
    // made at once (no glslang, just vkCreateShaderModule). Deferred, the draw was left out until the
    // prewarm thread got to it -- walls and effects flickering for a while after every launch (#21).
    if (Defer() && !SpirvKnown(hlsl, vertex)) {
        std::lock_guard<std::mutex> g(job_mu_);
        if (!pending_mods_.count(key) && std::getenv("NGB_D3D_HITCHLOG")) {   // NGB_D3D_HITCHLOG: what is left to the compiler thread
            static int n;
            if (n++ < 40) std::fprintf(stderr, "[DEFER] module %016llX %s (%zu chars)\n", (unsigned long long)key, vertex ? "vs" : "ps", hlsl.size());
        }
        if (!pending_mods_.count(key)) {
            pending_mods_[key] = true;
            jobs_.push_back({false, key, std::move(hlsl), vertex, PipeKey{}});
            job_cv_.notify_one();
        }
        return VK_NULL_HANDLE;
    }
    auto t0 = std::chrono::steady_clock::now();
    std::vector<uint32_t> spirv;
    VkShaderModule m = Compile(hlsl, vertex, spirv) ? MakeModule(spirv) : VK_NULL_HANDLE;
    {
        std::lock_guard<std::recursive_mutex> g(cache_mu_);
        auto it = modules_.find(key);
        if (it != modules_.end()) {          // made meanwhile by the prewarm thread
            if (m) d_.vkDestroyShaderModule(dev_, m, nullptr);
            return it->second;
        }
        modules_[key] = m;
    }
    compile_us_ += uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count());
    compiles_++;
    return m;
}

// HLSL to SPIR-V, from the cache (by the hash of the HLSL) when it has it
bool VulkanBackend::SpirvKnown(const std::string& hlsl, bool vertex) {
    uint64_t h = Hash(hlsl.data(), hlsl.size(), vertex ? 0x5653ull : 0x5053ull);
    std::lock_guard<std::recursive_mutex> g(cache_mu_);
    return spirv_by_src_.count(h) != 0;
}

bool VulkanBackend::Compile(const std::string& hlsl, bool vertex, std::vector<uint32_t>& spirv) {
    uint64_t h = Hash(hlsl.data(), hlsl.size(), vertex ? 0x5653ull : 0x5053ull);
    {
        std::lock_guard<std::recursive_mutex> g(cache_mu_);
        auto it = spirv_by_src_.find(h);
        if (it != spirv_by_src_.end()) {
            spirv = it->second;
            return true;
        }
    }
    std::string log;
    bool ok;
    {
        std::lock_guard<std::mutex> g(compile_mu_);
        ok = vkr::Compile(hlsl, vertex, spirv, &log);
    }
    if (!ok) {
        static int n;
        if (n++ < 8) std::fprintf(stderr, "[D3D] shader failed:\n%s\n--- source ---\n%s\n", log.c_str(), vkr::VulkanHlsl(hlsl).c_str());
        return false;
    }
    std::lock_guard<std::recursive_mutex> g(cache_mu_);
    spirv_by_src_[h] = spirv;
    if (spirv_) {
        uint32_t n = uint32_t(spirv.size());
        std::fwrite(&h, 8, 1, spirv_);
        std::fwrite(&n, 4, 1, spirv_);
        std::fwrite(spirv.data(), 4, n, spirv_);
        std::fflush(spirv_);
    }
    return true;
}

VkShaderModule VulkanBackend::MakeModule(const std::vector<uint32_t>& spirv) {
    VkShaderModuleCreateInfo ci{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
    ci.codeSize = spirv.size() * 4;
    ci.pCode = spirv.data();
    VkShaderModule m = VK_NULL_HANDLE;
    d_.vkCreateShaderModule(dev_, &ci, nullptr, &m);
    return m;
}

VkPipeline VulkanBackend::Pipeline(const PipeKey& k) {
    VkShaderModule vs, ps;
    {
        std::lock_guard<std::recursive_mutex> g(cache_mu_);
        auto it = pipelines_.find(k);
        if (it != pipelines_.end()) return it->second;
        auto a = modules_.find(k.vs), b = modules_.find(k.ps);
        vs = a != modules_.end() ? a->second : VK_NULL_HANDLE;
        ps = b != modules_.end() ? b->second : VK_NULL_HANDLE;
    }
    if (!vs || !ps) return VK_NULL_HANDLE;
    bool known;
    {
        std::lock_guard<std::recursive_mutex> g(cache_mu_);
        known = known_pipes_.count(k) != 0;
    }
    // The same for a pipeline: one the seed or an earlier session made is made at once (the driver's
    // cache has it); a new one too while the frame's budget lasts, past it the compiler thread's, its draw
    // left out meanwhile.
    if (Defer() && !known) {
        std::lock_guard<std::mutex> g(job_mu_);
        if (!pending_pipes_.count(k) && std::getenv("NGB_D3D_HITCHLOG")) {   // NGB_D3D_HITCHLOG: what is left to the compiler thread
            static int n;
            if (n++ < 40) std::fprintf(stderr, "[DEFER] pipeline vs %016llX ps %016llX\n", (unsigned long long)k.vs, (unsigned long long)k.ps);
        }
        if (!pending_pipes_.count(k)) {
            pending_pipes_[k] = true;
            jobs_.push_back({true, 0, {}, false, k});
            job_cv_.notify_one();
        }
        return VK_NULL_HANDLE;
    }
    auto t0 = std::chrono::steady_clock::now();
    VkPipeline pipe = MakePipeline(k, vs, ps);
    {
        std::lock_guard<std::recursive_mutex> g(cache_mu_);
        auto it = pipelines_.find(k);
        if (it != pipelines_.end()) {
            if (pipe) d_.vkDestroyPipeline(dev_, pipe, nullptr);
            return it->second;
        }
        pipelines_[k] = pipe;
    }
    if (pipe) {
        CacheRecord('K', 0, &k, sizeof(k));
        pipes_since_save_++;
    }
    compile_us_ += uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - t0).count());
    pipes_made_++;
    return pipe;
}

// Lines, or triangles drawn as their edges: the pipelines with a line width.
VkPipeline VulkanBackend::MakePipeline(const PipeKey& k, VkShaderModule vs, VkShaderModule ps) {
    VkPipeline pipe = VK_NULL_HANDLE;
    if (vs && ps) {
        VkPipelineShaderStageCreateInfo st[2] = {{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO},
                                                 {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO}};
        st[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
        st[0].module = vs;
        st[0].pName = "main";
        st[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        st[1].module = ps;
        st[1].pName = "main";
        VkVertexInputBindingDescription vb[16];
        VkVertexInputAttributeDescription va[16];
        uint32_t nb = 0, na = 0;
        bool used[16] = {};
        for (uint32_t r = 0; r < 16; r++) {
            if (!((k.regs >> r) & 1)) continue;
            uint32_t e = k.elements[r];
            uint32_t buf = (e >> 8) & 0xFF;
            va[na++] = {r, buf, VertexFormat(uint8_t(e & 0xFF)), e >> 16};
            used[buf] = true;
        }
        for (uint32_t b = 0; b < 16; b++)
            if (used[b]) vb[nb++] = {b, k.strides[b], VK_VERTEX_INPUT_RATE_VERTEX};
        VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
        vi.vertexBindingDescriptionCount = nb;
        vi.pVertexBindingDescriptions = vb;
        vi.vertexAttributeDescriptionCount = na;
        vi.pVertexAttributeDescriptions = va;
        VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
        ia.topology = k.topo == 0 ? VK_PRIMITIVE_TOPOLOGY_POINT_LIST
                      : k.topo == 1 ? (k.strip ? VK_PRIMITIVE_TOPOLOGY_LINE_STRIP : VK_PRIMITIVE_TOPOLOGY_LINE_LIST)
                      : (k.strip ? VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP : VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST);
        VkPipelineViewportStateCreateInfo vp{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        vp.viewportCount = 1;
        vp.scissorCount = 1;
        VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
        rs.polygonMode = k.fill == 0x1B01 ? VK_POLYGON_MODE_LINE : k.fill == 0x1B00 ? VK_POLYGON_MODE_POINT : VK_POLYGON_MODE_FILL;
        rs.cullMode = !k.cull ? VK_CULL_MODE_NONE : k.cullfront ? VK_CULL_MODE_FRONT_BIT : VK_CULL_MODE_BACK_BIT;
        // Direct3D's winding is in its y-down screen space, Vulkan's in the framebuffer after the
        // viewport transform: with the flipped viewport the two agree, so no inversion
        rs.frontFace = k.ccw ? VK_FRONT_FACE_COUNTER_CLOCKWISE : VK_FRONT_FACE_CLOCKWISE;
        rs.depthBiasEnable = k.zbias || k.zslope || (k.has_ds & kDsDynamicBias);
        rs.depthBiasConstantFactor = float(k.zbias);
        rs.depthBiasSlopeFactor = k.zslope;
        rs.lineWidth = 1.0f;
        VkPipelineMultisampleStateCreateInfo ms{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
        ms.rasterizationSamples = VkSampleCountFlagBits(k.samples ? k.samples : 1);
        VkPipelineDepthStencilStateCreateInfo ds{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        ds.depthTestEnable = k.zen;
        ds.depthWriteEnable = k.zen && k.zwrite;
        ds.depthCompareOp = k.zen ? Cmp(k.zfunc) : VK_COMPARE_OP_ALWAYS;
        ds.stencilTestEnable = k.sten;
        VkStencilOpState so{StencilOp(k.sfail), StencilOp(k.spass), StencilOp(k.szfail), Cmp(k.sfunc), k.smask, k.swmask, 0};
        ds.front = ds.back = so;
        VkPipelineColorBlendAttachmentState cb{};
        cb.blendEnable = k.blend;
        cb.srcColorBlendFactor = Blend(k.src, false);
        cb.dstColorBlendFactor = Blend(k.dst, false);
        cb.colorBlendOp = BlendOp(k.op);
        cb.srcAlphaBlendFactor = Blend(k.src, true);
        cb.dstAlphaBlendFactor = Blend(k.dst, true);
        cb.alphaBlendOp = BlendOp(k.op);
        cb.colorWriteMask = k.wmask;
        VkPipelineColorBlendStateCreateInfo cbs{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
        cbs.attachmentCount = k.has_rt ? 1 : 0;
        cbs.pAttachments = &cb;
        // the line width only on the line pipelines: the others, nearly all, stay as the caches have them
        VkDynamicState dyn[6] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_BLEND_CONSTANTS,
                                 VK_DYNAMIC_STATE_STENCIL_REFERENCE};
        VkPipelineDynamicStateCreateInfo dy{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
        dy.dynamicStateCount = 4;
        if (Lines(k)) dyn[dy.dynamicStateCount++] = VK_DYNAMIC_STATE_LINE_WIDTH;
        if (k.has_ds & kDsDynamicBias) dyn[dy.dynamicStateCount++] = VK_DYNAMIC_STATE_DEPTH_BIAS;
        dy.pDynamicStates = dyn;
        VkFormat cf = kColorFormat;
        VkPipelineRenderingCreateInfo pr{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
        pr.colorAttachmentCount = k.has_rt ? 1 : 0;
        pr.pColorAttachmentFormats = &cf;
        pr.depthAttachmentFormat = k.has_ds ? ds_format_ : VK_FORMAT_UNDEFINED;
        pr.stencilAttachmentFormat = k.has_ds ? ds_format_ : VK_FORMAT_UNDEFINED;
        VkGraphicsPipelineCreateInfo ci{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
        ci.pNext = &pr;
        ci.stageCount = 2;
        ci.pStages = st;
        ci.pVertexInputState = &vi;
        ci.pInputAssemblyState = &ia;
        ci.pViewportState = &vp;
        ci.pRasterizationState = &rs;
        ci.pMultisampleState = &ms;
        ci.pDepthStencilState = &ds;
        ci.pColorBlendState = &cbs;
        ci.pDynamicState = &dy;
        ci.layout = pipe_layout_;
        if (d_.vkCreateGraphicsPipelines(dev_, pcache_, 1, &ci, nullptr, &pipe) != VK_SUCCESS) pipe = VK_NULL_HANDLE;
    }
    return pipe;
}

// ---- the shader cache ----
//
// Making a shader (HLSL to SPIR-V with glslang) and its pipelines takes milliseconds: the first time a
// draw needs one, the frame waited (a hitch when an effect first shows). So each module's inputs
// (recipes.bin: the vertex program's words, the fixed function or pixel key) and each pipeline's key are
// kept, with the SPIR-V by the hash of its HLSL (spirv.bin), under $NV2A_SHADER_CACHE/d3d; and Vulkan's
// pipeline cache (pipelines.bin). At startup a thread makes them all again before the game needs them --
// from the HLSL the current code generates, so a changed generator only recompiles. A seed shipped with
// the program (share/NinjaGaidenBlack/d3d-seed.bin, NGB_D3D_SEED) holds the same records from test runs,
// the vertex programs as places in the player's own default.xbe: a first start has them all too.
// NGB_D3D_SEED_RECORD=<file> writes such a seed. Records: kind (1), key (8), length (4), data.
//   V vertex program: regs (2) decode (8) quad (1) words (4 n)     W the same, the words at an XBE offset:
//   F fixed function: regs (2) pretransformed (1) decode (8) FixedKey     regs decode quad offset (4) n (4)
//   P pixel: PixelKey                                                     K pipeline: PipeKey

static const char kCacheMagic[8] = {'N', 'G', 'B', 'D', '3', 'D', 'C', '1'};

static std::vector<uint8_t> ReadFile(const std::string& path) {
    std::vector<uint8_t> v;
    if (FILE* f = std::fopen(path.c_str(), "rb")) {
        std::fseek(f, 0, SEEK_END);
        long n = std::ftell(f);
        std::fseek(f, 0, SEEK_SET);
        if (n > 0) {
            v.resize(size_t(n));
            if (std::fread(v.data(), 1, v.size(), f) != v.size()) v.clear();
        }
        std::fclose(f);
    }
    return v;
}

// SPIR-V as it was made: its magic, and instructions that end exactly at its end
static bool SpirvWhole(const std::vector<uint32_t>& w) {
    if (w.size() < 5 || w[0] != 0x07230203u) return false;
    size_t p = 5;
    while (p < w.size()) {
        uint32_t words = w[p] >> 16;
        if (!words) return false;
        p += words;
    }
    return p == w.size();
}

static FILE* OpenAppend(const std::string& path) {
    FILE* f = std::fopen(path.c_str(), "ab");
    // At the end first: Windows' ftell says 0 for a file just opened to append, and the header went in
    // again at every start -- the readers stopped at it, so nothing past the first session was ever
    // used again (shaders made anew at each launch, draws left out meanwhile: #21).
    if (f) std::fseek(f, 0, SEEK_END);
    if (f && std::ftell(f) == 0) std::fwrite(kCacheMagic, 1, 8, f);
    return f;
}

void VulkanBackend::CacheOpen() {
    if (std::getenv("NGB_D3D_NO_CACHE")) return;
    const char* base = std::getenv("NGB_D3D_CACHE");
    std::string dir;
    if (base) dir = base;
    else if (const char* sc = std::getenv("NV2A_SHADER_CACHE")) dir = std::string(sc) + "/d3d";
    if (!dir.empty()) {
        ngb_mkdir(dir.c_str());
        cache_dir_ = dir;
        // the SPIR-V known, read now (lookups only)
        std::vector<uint8_t> sp = ReadFile(dir + "/spirv.bin");
        if (sp.size() >= 8 && !std::memcmp(sp.data(), kCacheMagic, 8)) {
            size_t o = 8;
            while (o + 12 <= sp.size()) {
                if (!std::memcmp(&sp[o], kCacheMagic, 8)) {   // a header again (written by older Windows builds)
                    o += 8;
                    continue;
                }
                uint64_t h;
                uint32_t n;
                std::memcpy(&h, &sp[o], 8);
                std::memcpy(&n, &sp[o + 8], 4);
                if (o + 12 + size_t(n) * 4 > sp.size()) break;
                std::vector<uint32_t> w(n);
                std::memcpy(w.data(), &sp[o + 12], size_t(n) * 4);
                if (!SpirvWhole(w)) break;
                spirv_by_src_[h] = std::move(w);
                o += 12 + size_t(n) * 4;
            }
            // A record cut short -- the disk full, the game killed while writing -- and the ones appended
            // after it were read as one: another record's bytes as a shader's SPIR-V, and the driver
            // crashed making it at the next start. The file is kept up to the last whole record.
            if (o < sp.size()) {
                std::fprintf(stderr, "[D3D] shader cache: spirv.bin damaged at %zu of %zu bytes, kept up to there\n",
                             o, sp.size());
                std::string tmp = dir + "/spirv.bin.tmp", dst = dir + "/spirv.bin";
                if (FILE* f = std::fopen(tmp.c_str(), "wb")) {
                    bool ok = std::fwrite(sp.data(), 1, o, f) == o;
                    ok = std::fclose(f) == 0 && ok;
#if defined(_WIN32)
                    if (ok) std::remove(dst.c_str());
#endif
                    if (ok) std::rename(tmp.c_str(), dst.c_str());
                    else std::remove(dst.c_str());
                }
            }
        } else if (!sp.empty()) {
            std::remove((dir + "/spirv.bin").c_str());
        }
        std::vector<uint8_t> rec = ReadFile(dir + "/recipes.bin");
        if (!rec.empty() && (rec.size() < 8 || std::memcmp(rec.data(), kCacheMagic, 8))) {
            std::remove((dir + "/recipes.bin").c_str());
        } else if (!rec.empty()) {
            // The same for the recipes: past a record cut short the reading stops, so everything recorded after it
            // -- each launch appending again what it had to make -- was never known, and made late at every start
            // (a draw left out until then: walls and effects popping in). Kept up to the last whole record.
            size_t o = 8;
            while (o + 13 <= rec.size()) {
                if (!std::memcmp(&rec[o], kCacheMagic, 8)) {
                    o += 8;
                    continue;
                }
                uint32_t n;
                std::memcpy(&n, &rec[o + 9], 4);
                if (!std::strchr("VWFPK", char(rec[o])) || !rec[o] || o + 13 + size_t(n) > rec.size()) break;
                o += 13 + size_t(n);
            }
            if (o < rec.size()) {
                std::fprintf(stderr, "[D3D] shader cache: recipes.bin damaged at %zu of %zu bytes, kept up to there\n",
                             o, rec.size());
                std::string tmp = dir + "/recipes.bin.tmp", dst = dir + "/recipes.bin";
                if (FILE* f = std::fopen(tmp.c_str(), "wb")) {
                    bool ok = std::fwrite(rec.data(), 1, o, f) == o;
                    ok = std::fclose(f) == 0 && ok;
#if defined(_WIN32)
                    if (ok) std::remove(dst.c_str());
#endif
                    if (ok) std::rename(tmp.c_str(), dst.c_str());
                    else std::remove(dst.c_str());
                }
            }
        }
        recipes_ = OpenAppend(dir + "/recipes.bin");
        spirv_ = OpenAppend(dir + "/spirv.bin");
    }
    // Vulkan's pipeline cache, with what was saved
    std::vector<uint8_t> pc = dir.empty() ? std::vector<uint8_t>() : ReadFile(dir + "/pipelines.bin");
    VkPipelineCacheCreateInfo pci{VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO};
    pci.initialDataSize = pc.size();
    pci.pInitialData = pc.empty() ? nullptr : pc.data();
    if (d_.vkCreatePipelineCache(dev_, &pci, nullptr, &pcache_) != VK_SUCCESS) {
        pci.initialDataSize = 0;
        pci.pInitialData = nullptr;
        d_.vkCreatePipelineCache(dev_, &pci, nullptr, &pcache_);
    }
    if (const char* sr = std::getenv("NGB_D3D_SEED_RECORD")) seed_out_ = OpenAppend(sr);
    if (!std::getenv("NGB_D3D_NO_PREWARM")) prewarm_ = std::thread([this] { Prewarm(); });
    async_ = !std::getenv("NGB_D3D_SYNC_COMPILE");
    if (const char* b = std::getenv("NGB_D3D_COMPILE_BUDGET_MS")) compile_budget_us_ = uint64_t(std::max(0.0, std::atof(b)) * 1000);
    if (async_) compiler_ = std::thread([this] { Compiler(); });
}

void VulkanBackend::CacheRecord(char kind, uint64_t key, const void* data, size_t n, FILE* only) {
    std::lock_guard<std::recursive_mutex> g(cache_mu_);
    auto put = [&](FILE* f, char k, const void* d, uint32_t len) {
        if (!f) return;
        std::fwrite(&k, 1, 1, f);
        std::fwrite(&key, 8, 1, f);
        std::fwrite(&len, 4, 1, f);
        std::fwrite(d, 1, len, f);
        std::fflush(f);
    };
    if (only) {
        put(only, kind, data, uint32_t(n));
        return;
    }
    put(recipes_, kind, data, uint32_t(n));
    if (!seed_out_) return;
    if (kind != 'V') {
        put(seed_out_, kind, data, uint32_t(n));
        return;
    }
    // the seed keeps no program, only where it is in the player's default.xbe
    static std::vector<uint8_t> xbe;
    if (xbe.empty())
        if (const char* xp = std::getenv("NV2A_SHADER_SEED_XBE")) xbe = ReadFile(xp);
    const uint8_t* d = static_cast<const uint8_t*>(data);
    uint32_t words;
    std::memcpy(&words, d + 11, 4);
    const uint8_t* prog = d + 15;
    if (xbe.empty() || !words) return;
    auto it = std::search(xbe.begin(), xbe.end(), prog, prog + size_t(words) * 4);
    if (it == xbe.end()) return;
    uint8_t w[19];
    std::memcpy(w, d, 11);
    uint32_t off = uint32_t(it - xbe.begin());
    std::memcpy(w + 11, &off, 4);
    std::memcpy(w + 15, &words, 4);
    put(seed_out_, 'W', w, sizeof(w));
}

std::string VulkanBackend::CurrentVertexProgramRecipe(const std::vector<uint32_t>& prog, uint16_t regs, uint64_t decode,
                                                      uint32_t quad, std::vector<uint8_t>& out) {
    uint32_t n = uint32_t(prog.size());
    out.resize(15 + size_t(n) * 4);
    std::memcpy(&out[0], &regs, 2);
    std::memcpy(&out[2], &decode, 8);
    out[10] = uint8_t(quad);
    std::memcpy(&out[11], &n, 4);
    std::memcpy(&out[15], prog.data(), size_t(n) * 4);
    return {};
}

// The periodic save, on a thread of its own. Made on the frame it stalled that frame: the driver's
// cache data is tens of MB on Nvidia (a few hundred KB on RADV), copied out and written while the game
// waited -- a hitch every 10-20 s in play, with the frame counter still saying 60 and the audio
// crackling (issue #17). A Vulkan pipeline cache may be read while pipelines are made with it.
void VulkanBackend::CacheSavePipelinesSoon() {
    if (saving_.exchange(true)) return;   // the last one still writing: next frame, then
    if (saver_.joinable()) saver_.join();
    pcache_saved_ = presents_;
    pipes_since_save_ = 0;
    saver_ = std::thread([this] {
        CacheWritePipelines();
        saving_ = false;
    });
}

void VulkanBackend::CacheSavePipelines() {
    pcache_saved_ = presents_;
    pipes_since_save_ = 0;
    CacheWritePipelines();
}

void VulkanBackend::CacheWritePipelines() {
    if (cache_dir_.empty() || !pcache_) return;
    // Written from a copy: the driver's cache stays locked while its data is copied out (Mesa serializes every
    // entry under the lock, twice: size, then data), and a pipeline made meanwhile -- on the drawing thread,
    // within its compile budget -- waited for all of it. A merge into an empty cache only takes references
    // (Mesa) or copies (others) under the lock; the copy is then serialized with nobody waiting on it.
    VkPipelineCache src = pcache_, copy = VK_NULL_HANDLE;
    VkPipelineCacheCreateInfo pci{VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO};
    if (d_.vkCreatePipelineCache(dev_, &pci, nullptr, &copy) == VK_SUCCESS) {
        if (d_.vkMergePipelineCaches(dev_, copy, 1, &pcache_) == VK_SUCCESS) src = copy;
    }
    struct Drop {
        VulkanBackend* b; VkPipelineCache c;
        ~Drop() { if (c) b->d_.vkDestroyPipelineCache(b->dev_, c, nullptr); }
    } drop{this, copy};
    size_t n = 0;
    if (d_.vkGetPipelineCacheData(dev_, src, &n, nullptr) != VK_SUCCESS || !n) return;
    std::vector<uint8_t> v(n);
    if (d_.vkGetPipelineCacheData(dev_, src, &n, v.data()) != VK_SUCCESS) return;
    std::string tmp = cache_dir_ + "/pipelines.bin.tmp";
    if (FILE* f = std::fopen(tmp.c_str(), "wb")) {
        bool ok = std::fwrite(v.data(), 1, n, f) == n;
        ok = std::fclose(f) == 0 && ok;
        if (ok) {
            std::string dst = cache_dir_ + "/pipelines.bin";
#if defined(_WIN32)
            std::remove(dst.c_str());   // Windows' rename does not replace: the cache was never updated there
#endif
            std::rename(tmp.c_str(), dst.c_str());
        }
    }
}

// The prewarm thread: every module and pipeline the cache and the seed know, made before they are needed.
// The thread making what draws asked for (Module and Pipeline while async_now_), in order.
void VulkanBackend::Compiler() {
    for (;;) {
        Job j;
        {
            std::unique_lock<std::mutex> g(job_mu_);
            job_cv_.wait(g, [&] { return stop_ || !jobs_.empty(); });
            if (stop_) return;
            j = std::move(jobs_.front());
            jobs_.pop_front();
        }
        if (!j.pipeline) {
            std::vector<uint32_t> spirv;
            VkShaderModule m = Compile(j.hlsl, j.vertex, spirv) ? MakeModule(spirv) : VK_NULL_HANDLE;
            {
                std::lock_guard<std::recursive_mutex> g(cache_mu_);
                if (modules_.count(j.key)) {
                    if (m) d_.vkDestroyShaderModule(dev_, m, nullptr);
                } else {
                    modules_[j.key] = m;
                }
            }
            std::lock_guard<std::mutex> g(job_mu_);
            pending_mods_.erase(j.key);
        } else {
            VkShaderModule vs, ps;
            {
                std::lock_guard<std::recursive_mutex> g(cache_mu_);
                vs = modules_[j.pk.vs];
                ps = modules_[j.pk.ps];
            }
            VkPipeline p = vs && ps ? MakePipeline(j.pk, vs, ps) : VK_NULL_HANDLE;
            bool made = false;
            {
                std::lock_guard<std::recursive_mutex> g(cache_mu_);
                if (pipelines_.count(j.pk)) {
                    if (p) d_.vkDestroyPipeline(dev_, p, nullptr);
                } else {
                    pipelines_[j.pk] = p;      // a failed one too: the draw is not asked for again
                    made = p != VK_NULL_HANDLE;
                }
            }
            if (made) {
                CacheRecord('K', 0, &j.pk, sizeof(j.pk));
                pipes_since_save_++;
            }
            std::lock_guard<std::mutex> g(job_mu_);
            pending_pipes_.erase(j.pk);
        }
        async_made_++;
    }
}

void VulkanBackend::Prewarm() {
#ifdef __ANDROID__
    // Below the game's threads: on a phone it runs for 10 to 25 s after a start, on the cores the game needs (#155)
    setpriority(PRIO_PROCESS, 0, 10);   // (Linux: this thread alone)
#endif
    struct Rec { char kind; uint64_t key; std::vector<uint8_t> data; };
    std::vector<Rec> recs;
    auto parse = [&](const std::vector<uint8_t>& b) {
        if (b.size() < 8 || std::memcmp(b.data(), kCacheMagic, 8)) return;
        size_t o = 8;
        while (o + 13 <= b.size()) {
            if (!std::memcmp(&b[o], kCacheMagic, 8)) {   // a header again (written by older Windows builds)
                o += 8;
                continue;
            }
            Rec r;
            r.kind = char(b[o]);
            std::memcpy(&r.key, &b[o + 1], 8);
            uint32_t n;
            std::memcpy(&n, &b[o + 9], 4);
            if (o + 13 + n > b.size()) break;
            r.data.assign(b.begin() + long(o + 13), b.begin() + long(o + 13 + n));
            recs.push_back(std::move(r));
            o += 13 + n;
        }
    };
    std::string seed;
    if (const char* e = std::getenv("NGB_D3D_SEED")) seed = e;
    else {
        char exe[4096];
        if (ngb_exe_path(exe, sizeof exe) > 0) {
            if (char* sl = std::strrchr(exe, '/')) {
                *sl = 0;
                seed = std::string(exe) + "/../share/NinjaGaidenBlack/d3d-seed.bin";
                if (FILE* f = std::fopen(seed.c_str(), "rb")) std::fclose(f);   // (Windows: beside the .exe)
                else seed = std::string(exe) + "/share/NinjaGaidenBlack/d3d-seed.bin";
            }
        }
    }
    if (!seed.empty()) parse(ReadFile(seed));
    size_t from_seed = recs.size();
    if (!cache_dir_.empty()) parse(ReadFile(cache_dir_ + "/recipes.bin"));
    // the seed's pipelines already in recipes.bin: not copied there again (it grew by the whole seed at
    // every launch)
    std::unordered_map<PipeKey, bool, PipeHash> recorded;
    for (size_t i = from_seed; i < recs.size(); i++)
        if (recs[i].kind == 'K' && recs[i].data.size() == sizeof(PipeKey)) {
            PipeKey k;
            std::memcpy(&k, recs[i].data.data(), sizeof(k));
            recorded[k] = true;
        }
    {   // what is known, before any of it is made: a draw needing one makes it at once (Pipeline)
        std::lock_guard<std::recursive_mutex> g(cache_mu_);
        for (const Rec& r : recs)
            if (r.kind == 'K' && r.data.size() == sizeof(PipeKey)) {
                PipeKey k;
                std::memcpy(&k, r.data.data(), sizeof(k));
                known_pipes_[k] = true;
            }
    }
    std::vector<uint8_t> xbe;
    auto t0 = std::chrono::steady_clock::now();
    uint32_t made = 0, pipes = 0;
    for (int pass = 0; pass < 2; pass++)   // the modules, then the pipelines
        for (const Rec& r : recs) {
            if (stop_) return;
            if ((r.kind == 'K') != (pass == 1)) continue;
            if (r.kind == 'K') {
                if (r.data.size() != sizeof(PipeKey)) continue;
                PipeKey k;
                std::memcpy(&k, r.data.data(), sizeof(k));
                VkShaderModule vs, ps;
                {
                    std::lock_guard<std::recursive_mutex> g(cache_mu_);
                    if (pipelines_.count(k)) continue;
                    auto a = modules_.find(k.vs), b = modules_.find(k.ps);
                    if (a == modules_.end() || b == modules_.end() || !a->second || !b->second) continue;
                    vs = a->second;
                    ps = b->second;
                }
                VkPipeline p = MakePipeline(k, vs, ps);
                std::lock_guard<std::recursive_mutex> g(cache_mu_);
                if (pipelines_.count(k)) {
                    if (p) d_.vkDestroyPipeline(dev_, p, nullptr);
                } else {
                    pipelines_[k] = p;
                    pipes++;
                    if (&r - recs.data() < long(from_seed) && !recorded.count(k))
                        CacheRecord('K', 0, r.data.data(), r.data.size(), recipes_);
                }
                continue;
            }
            {
                std::lock_guard<std::recursive_mutex> g(cache_mu_);
                if (modules_.count(r.key)) continue;
            }
            std::string hlsl;
            bool vertex = true;
            const uint8_t* d = r.data.data();
            if ((r.kind == 'V' && r.data.size() >= 15) || (r.kind == 'W' && r.data.size() == 19)) {
                uint16_t regs;
                uint64_t decode;
                uint32_t n;
                std::memcpy(&regs, d, 2);
                std::memcpy(&decode, d + 2, 8);
                std::vector<uint32_t> words;
                if (r.kind == 'V') {
                    std::memcpy(&n, d + 11, 4);
                    if (r.data.size() != 15 + size_t(n) * 4) continue;
                    words.resize(n);
                    std::memcpy(words.data(), d + 15, size_t(n) * 4);
                } else {
                    uint32_t off;
                    std::memcpy(&off, d + 11, 4);
                    std::memcpy(&n, d + 15, 4);
                    if (xbe.empty())
                        if (const char* xp = std::getenv("NV2A_SHADER_SEED_XBE")) xbe = ReadFile(xp);
                    if (size_t(off) + size_t(n) * 4 > xbe.size()) continue;
                    words.resize(n);
                    std::memcpy(words.data(), &xbe[off], size_t(n) * 4);
                }
                // the key as Draw makes it: a different copy of the game makes no match, and is skipped
                uint64_t key = Hash(&decode, 8, (Hash(words.data(), words.size() * 4) | 1) ^ regs);
                if (d[10]) key ^= 0xC3C30000;
                if (key != r.key) continue;
                hlsl = VertexProgramHlsl(words, regs, decode);
                if (d[10]) hlsl = QuadHlsl(std::move(hlsl));   // as Draw makes a screen quad's
            } else if (r.kind == 'F' && r.data.size() == 11 + sizeof(FixedKey)) {
                uint16_t regs;
                uint64_t decode;
                FixedKey fk;
                std::memcpy(&regs, d, 2);
                std::memcpy(&decode, d + 3, 8);
                std::memcpy(&fk, d + 11, sizeof(fk));
                hlsl = FixedVertexHlsl(regs, d[2] != 0, decode, fk);
                if (d[2]) hlsl = QuadHlsl(std::move(hlsl));    // pretransformed: as Draw makes it
            } else if (r.kind == 'P' && r.data.size() == sizeof(PixelKey)) {
                PixelKey pk;
                std::memcpy(&pk, d, sizeof(pk));
                hlsl = PixelHlsl(pk);
                vertex = false;
            } else {
                continue;
            }
            std::vector<uint32_t> spirv;
            VkShaderModule m = Compile(hlsl, vertex, spirv) ? MakeModule(spirv) : VK_NULL_HANDLE;
            std::lock_guard<std::recursive_mutex> g(cache_mu_);
            if (modules_.count(r.key)) {
                if (m) d_.vkDestroyShaderModule(dev_, m, nullptr);
            } else {
                modules_[r.key] = m;
                made++;
            }
        }
    std::fprintf(stderr, "[D3D] shader cache: %u shaders and %u pipelines made ahead in %.1f s\n", made, pipes,
                 std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    // the pipelines again for the anti-aliasing in use: each was kept with the sample count it was made
    // for (the shipped seed's without MSAA), and a pipeline is one sample count's only
    int sc = 1, ms = 1;
    nv2a_quality_get(&sc, &sc, &sc, &ms);
    while (ms > 1 && !(ms_counts_ & uint32_t(ms))) ms /= 2;
    warm_want_ = uint32_t(ms);
    WarmSamples(uint32_t(ms));
    prewarm_done_ = 1;
}

// Every pipeline made so far again for a sample count (anti-aliasing), in the background: a change of
// the setting otherwise made each again as the draws first needed it.
void VulkanBackend::WarmSamples(uint32_t samples) {
    std::vector<PipeKey> keys;
    {
        std::lock_guard<std::recursive_mutex> g(cache_mu_);
        for (auto& [k, p] : pipelines_)
            if (k.samples != samples && (k.samples > 1 || samples > 1)) {
                PipeKey v = k;
                v.samples = samples;
                if (!pipelines_.count(v)) keys.push_back(v);
            }
    }
    auto t0 = std::chrono::steady_clock::now();
    uint32_t n = 0;
    for (const PipeKey& k : keys) {
        if (stop_ || warm_want_ != samples) return;
        VkShaderModule vs, ps;
        {
            std::lock_guard<std::recursive_mutex> g(cache_mu_);
            if (pipelines_.count(k)) continue;
            auto a = modules_.find(k.vs), b = modules_.find(k.ps);
            if (a == modules_.end() || b == modules_.end() || !a->second || !b->second) continue;
            vs = a->second;
            ps = b->second;
        }
        VkPipeline p = MakePipeline(k, vs, ps);
        std::lock_guard<std::recursive_mutex> g(cache_mu_);
        if (pipelines_.count(k)) {
            if (p) d_.vkDestroyPipeline(dev_, p, nullptr);
        } else {
            pipelines_[k] = p;
            n++;
        }
    }
    if (n)
        std::fprintf(stderr, "[D3D] shader cache: %u pipelines made for %ux anti-aliasing in %.1f s\n", n, samples,
                     std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
}

}  // namespace gpu::vk_internal

// A game texture's texture pack picture, for the port's own pages (src/pause_tab.c): they are drawn on the CPU from
// the game's textures in its memory (the menu letters), which the pack's pictures, put in at the GPU, never reach.
// The id is the one BindTexture gives the texture (its bytes, format, size and palette); 0xAARRGGBB texels, top
// level, malloc'd (free()); NULL with no pack, or none for it.
extern "C" uint32_t* ngb_texpack_picture(uint32_t hdr, uint32_t pal_hdr, int* w, int* h) {
    using namespace gpu;
    using namespace gpu::vk_internal;
    TextureDesc d;
    static const bool dump = [] { const char* e = std::getenv("NV2A_TEX_DUMP"); return e && *e; }();
    if (!hdr || !(pgraph_vk_texpack_enabled() || dump) || !Describe(hdr, d) || d.cube || d.linear || d.depth > 1)
        return nullptr;
    const uint8_t* guest = static_cast<const uint8_t*>(kernel::HostPtr(d.data));
    uint64_t sig = Hash(guest, TotalSize(d), uint64_t(d.format) << 32 | d.width << 16 | d.height);
    if (d.format == 0x0B) {
        if (!pal_hdr) return nullptr;
        sig = Hash(kernel::HostPtr(ResourceDataOf(pal_hdr)), 1024, sig);
    }
    if (!pgraph_vk_texpack_has(sig)) {
        // dumping: which ids the pages read, for a pack to give them
        static int told;
        if (dump && told < 8 && ++told)
            std::fprintf(stderr, "[D3D] texture pack: the recomp's menu pages read %016llx (%ux%u), none in the pack\n",
                         (unsigned long long)sig, d.width, d.height);
        return nullptr;
    }
    std::vector<uint8_t> bgra;
    uint32_t pw = 0, ph = 0;
    if (pgraph_vk_texpack_kind(sig) == 2) {   // a .dds: its top level, decoded
        size_t n = 0;
        uint8_t* f = pgraph_vk_texpack_read(sig, &n);
        PackPic p;
        const bool ok = f && ParseDds(f, n, p) && p.ok && !p.off.empty();
        if (f) pgraph_vk_texpack_free_read(f);
        if (!ok) return nullptr;
        pw = p.w;
        ph = p.h;
        if (p.host == Host::BGRA8) bgra.assign(p.bytes.begin() + p.off[0], p.bytes.begin() + p.off[0] + size_t(pw) * ph * 4);
        else DecodeBC(p.host, p.bytes.data() + p.off[0], pw, ph, bgra);
    } else {                                 // a picture: RGBA
        int iw = 0, ih = 0;
        uint8_t* px = pgraph_vk_texpack_load(sig, &iw, &ih);
        if (!px || iw <= 0 || ih <= 0) {
            if (px) pgraph_vk_texpack_free(px);
            return nullptr;
        }
        pw = uint32_t(iw);
        ph = uint32_t(ih);
        bgra.resize(size_t(pw) * ph * 4);
        for (size_t i = 0; i < bgra.size(); i += 4) {
            bgra[i] = px[i + 2];
            bgra[i + 1] = px[i + 1];
            bgra[i + 2] = px[i];
            bgra[i + 3] = px[i + 3];
        }
        pgraph_vk_texpack_free(px);
    }
    if (pw == 0 || ph == 0 || pw > 8192 || ph > 8192 || bgra.size() != size_t(pw) * ph * 4) return nullptr;
    auto* out = static_cast<uint32_t*>(std::malloc(bgra.size()));
    if (!out) return nullptr;
    std::memcpy(out, bgra.data(), bgra.size());   // BGRA bytes are 0xAARRGGBB words
    *w = int(pw);
    *h = int(ph);
    static int told;
    if (told < 8 && ++told)
        std::fprintf(stderr, "[D3D] texture pack: %016llx (%ux%u) used for the recomp's menu pages at %ux%u\n",
                     (unsigned long long)sig, d.width, d.height, pw, ph);
    return out;
}
