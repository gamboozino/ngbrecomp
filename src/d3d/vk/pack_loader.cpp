// Texture pack picture decoding helpers (split from backend.cpp).
#include "vk/pack_loader.h"

#include "bc7.h"

namespace gpu::vk_internal {

// DXT1-5 or BC7 blocks (w x h texels, rows of 4x4 blocks) to BGRA8, for a texture whose mipmaps are made here
void DecodeBC(Host h, const uint8_t* src, uint32_t w, uint32_t h_, std::vector<uint8_t>& out) {
    out.assign(size_t(w) * h_ * 4, 0);
    uint32_t bw = (w + 3) / 4, bh = (h_ + 3) / 4, bsize = h == Host::BC1 ? 8 : 16;
    for (uint32_t by = 0; by < bh; by++)
        for (uint32_t bx = 0; bx < bw; bx++) {
            const uint8_t* b = src + (size_t(by) * bw + bx) * bsize;
            if (h == Host::BC7) {
                uint8_t px[64];
                ngb_bc7_block(b, px);
                for (int i = 0; i < 16; i++) {
                    uint32_t x = bx * 4 + uint32_t(i & 3), y = by * 4 + uint32_t(i >> 2);
                    if (x >= w || y >= h_) continue;
                    uint8_t* o = &out[(size_t(y) * w + x) * 4];
                    o[0] = px[4 * i + 2];
                    o[1] = px[4 * i + 1];
                    o[2] = px[4 * i];
                    o[3] = px[4 * i + 3];
                }
                continue;
            }
            const uint8_t* c = h == Host::BC1 ? b : b + 8;
            uint16_t c0 = uint16_t(c[0] | c[1] << 8), c1 = uint16_t(c[2] | c[3] << 8);
            uint8_t pal[4][4];   // B G R A
            auto rgb = [](uint16_t v, uint8_t* o) {
                o[2] = uint8_t((v >> 11) * 255 / 31);
                o[1] = uint8_t(((v >> 5) & 63) * 255 / 63);
                o[0] = uint8_t((v & 31) * 255 / 31);
                o[3] = 255;
            };
            rgb(c0, pal[0]);
            rgb(c1, pal[1]);
            bool four = h != Host::BC1 || c0 > c1;
            for (int k = 0; k < 3; k++) {
                pal[2][k] = uint8_t(four ? (2 * pal[0][k] + pal[1][k]) / 3 : (pal[0][k] + pal[1][k]) / 2);
                pal[3][k] = uint8_t(four ? (pal[0][k] + 2 * pal[1][k]) / 3 : 0);
            }
            pal[2][3] = 255;
            pal[3][3] = four ? 255 : 0;
            uint32_t idx = uint32_t(c[4] | c[5] << 8 | c[6] << 16 | uint32_t(c[7]) << 24);
            uint8_t alpha[16];
            if (h == Host::BC2) {
                for (int i = 0; i < 16; i++) alpha[i] = uint8_t(((b[i / 2] >> ((i & 1) * 4)) & 15) * 17);
            } else if (h == Host::BC3) {
                uint8_t a0 = b[0], a1 = b[1], ap[8] = {a0, a1};
                for (int i = 2; i < 8; i++)
                    ap[i] = a0 > a1 ? uint8_t(((8 - i) * a0 + (i - 1) * a1) / 7)
                            : i < 6 ? uint8_t(((6 - i) * a0 + (i - 1) * a1) / 5) : (i == 6 ? 0 : 255);
                uint64_t bits = 0;
                for (int i = 0; i < 6; i++) bits |= uint64_t(b[2 + i]) << (8 * i);
                for (int i = 0; i < 16; i++) alpha[i] = ap[(bits >> (3 * i)) & 7];
            }
            for (int i = 0; i < 16; i++) {
                uint32_t x = bx * 4 + uint32_t(i & 3), y = by * 4 + uint32_t(i >> 2);
                if (x >= w || y >= h_) continue;
                uint8_t* o = &out[(size_t(y) * w + x) * 4];
                std::memcpy(o, pal[(idx >> (2 * i)) & 3], 4);
                if (h != Host::BC1) o[3] = alpha[i];
            }
        }
}

// A .dds: DXT1/3/5 (or the DX10 header's BC1-3 and BC7), or plain 32-bit with alpha. False: not one of those.
bool ParseDds(const uint8_t* f, size_t n, PackPic& p) {
    auto u32 = [&](size_t at) { uint32_t v; std::memcpy(&v, f + at, 4); return v; };
    if (n < 128 || std::memcmp(f, "DDS ", 4) || u32(4) != 124) return false;
    p.h = u32(12);
    p.w = u32(16);
    uint32_t mips = (u32(8) & 0x20000) ? std::max(u32(28), 1u) : 1u;
    const uint32_t pf_flags = u32(80), fourcc = u32(84);
    size_t at = 128;
    bool rgba = false;       // (32-bit: R in the low byte, swapped to BGRA below)
    bool no_alpha = false;   // (32-bit with its fourth byte unused: opaque)
    if ((pf_flags & 4) && fourcc == 0x31545844) p.host = Host::BC1;
    else if ((pf_flags & 4) && fourcc == 0x33545844) p.host = Host::BC2;
    else if ((pf_flags & 4) && fourcc == 0x35545844) p.host = Host::BC3;
    else if ((pf_flags & 4) && fourcc == 0x30315844) {   // DX10: the format after the header
        if (n < 148) return false;
        const uint32_t dxgi = u32(128), dim = u32(132);
        // (a cube map, an array, 1D or 3D: none of them a 2D picture)
        if (dim == 2 || dim == 4 || (u32(136) & 4) || u32(140) > 1) return false;
        at = 148;
        if (dxgi == 71 || dxgi == 72) p.host = Host::BC1;
        else if (dxgi == 74 || dxgi == 75) p.host = Host::BC2;
        else if (dxgi == 77 || dxgi == 78) p.host = Host::BC3;
        else if (dxgi == 98 || dxgi == 99) p.host = Host::BC7;   // (99, sRGB: its texels as they are, like the others)
        else if (dxgi == 87 || dxgi == 91 || dxgi == 28 || dxgi == 29) p.host = Host::BGRA8;
        else return false;
        rgba = dxgi == 28 || dxgi == 29;
    } else if ((pf_flags & 0x40) && u32(88) == 32) {   // uncompressed 32-bit: BGRA or RGBA by its masks
        p.host = Host::BGRA8;
        rgba = u32(92) == 0x000000FF;
        no_alpha = !(pf_flags & 1);
    } else
        return false;
    if (!p.w || !p.h || p.w > 16384 || p.h > 16384) return false;
    uint32_t most = 1;
    while ((std::max(p.w, p.h) >> most) > 0) most++;
    p.levels = std::min(mips, most);
    size_t total = 0;
    for (uint32_t l = 0; l < p.levels; l++) total += PackPic::LevelBytes(p.host, std::max(p.w >> l, 1u), std::max(p.h >> l, 1u));
    if (n - at < total) {   // (fewer levels than it says: the ones there)
        p.levels = 0;
        total = 0;
        for (uint32_t l = 0; l < mips; l++) {
            size_t b = PackPic::LevelBytes(p.host, std::max(p.w >> l, 1u), std::max(p.h >> l, 1u));
            if (n - at < total + b) break;
            total += b;
            p.levels++;
        }
        if (!p.levels) return false;
    }
    p.bytes.assign(f + at, f + at + total);
    size_t o = 0;
    for (uint32_t l = 0; l < p.levels; l++) {
        p.off.push_back(o);
        o += PackPic::LevelBytes(p.host, std::max(p.w >> l, 1u), std::max(p.h >> l, 1u));
    }
    if (p.host == Host::BGRA8) {
        for (size_t i = 0; i < p.bytes.size(); i += 4) {
            if (rgba) std::swap(p.bytes[i], p.bytes[i + 2]);
            if (no_alpha) p.bytes[i + 3] = 0xFF;
            p.opaque = p.opaque && p.bytes[i + 3] == 0xFF;
        }
    } else
        p.opaque = p.host == Host::BC1;   // (DXT1's cut-out bit left aside: its chain is the file's anyway)
    p.ok = true;
    return true;
}

}  // namespace gpu::vk_internal
