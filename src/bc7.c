/* The BC7 block decoder (bc7.h), from the format's description in the Khronos Data Format Specification. */
#include "bc7.h"

#include <string.h>

/* Which of two subsets each texel is in, a bit a texel; of three, two bits a texel */
static const uint16_t k_part2[64] = {
    0xCCCC, 0x8888, 0xEEEE, 0xECC8, 0xC880, 0xFEEC, 0xFEC8, 0xEC80, 0xC800, 0xFFEC, 0xFE80, 0xE800, 0xFFE8, 0xFF00,
    0xFFF0, 0xF000, 0xF710, 0x008E, 0x7100, 0x08CE, 0x008C, 0x7310, 0x3100, 0x8CCE, 0x088C, 0x3110, 0x6666, 0x366C,
    0x17E8, 0x0FF0, 0x718E, 0x399C, 0xAAAA, 0xF0F0, 0x5A5A, 0x33CC, 0x3C3C, 0x55AA, 0x9696, 0xA55A, 0x73CE, 0x13C8,
    0x324C, 0x3BDC, 0x6996, 0xC33C, 0x9966, 0x0660, 0x0272, 0x04E4, 0x4E40, 0x2720, 0xC936, 0x936C, 0x39C6, 0x639C,
    0x9336, 0x9CC6, 0x817E, 0xE718, 0xCCF0, 0x0FCC, 0x7744, 0xEE22,
};
static const uint32_t k_part3[64] = {
    0xAA685050, 0x6A5A5040, 0x5A5A4200, 0x5450A0A8, 0xA5A50000, 0xA0A05050, 0x5555A0A0, 0x5A5A5050,
    0xAA550000, 0xAA555500, 0xAAAA5500, 0x90909090, 0x94949494, 0xA4A4A4A4, 0xA9A59450, 0x2A0A4250,
    0xA5945040, 0x0A425054, 0xA5A5A500, 0x55A0A0A0, 0xA8A85454, 0x6A6A4040, 0xA4A45000, 0x1A1A0500,
    0x0050A4A4, 0xAAA59090, 0x14696914, 0x69691400, 0xA08585A0, 0xAA821414, 0x50A4A450, 0x6A5A0200,
    0xA9A58000, 0x5090A0A8, 0xA8A09050, 0x24242424, 0x00AA5500, 0x24924924, 0x24499224, 0x50A50A50,
    0x500AA550, 0xAAAA4444, 0x66660000, 0xA5A0A5A0, 0x50A050A0, 0x69286928, 0x44AAAA44, 0x66666600,
    0xAA444444, 0x54A854A8, 0x95809580, 0x96969600, 0xA85454A8, 0x80959580, 0xAA141414, 0x96960000,
    0xAAAA1414, 0xA05050A0, 0xA0A5A5A0, 0x96000000, 0x40804080, 0xA9A8A9A8, 0xAAAAAA44, 0x2A4A5254,
};
/* The texel whose index is a bit shorter: the second subset's of two, the second's and the third's of three (the
 * first subset's is always texel 0) */
static const uint8_t k_anchor2[64] = {
    15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 2, 8, 2, 2, 8, 8, 15, 2, 8, 2, 2, 8, 8, 2, 2,
    15, 15, 6, 8, 2, 8, 15, 15, 2, 8, 2, 2, 2, 15, 15, 6, 6, 2, 6, 8, 15, 15, 2, 2, 15, 15, 15, 15, 15, 2, 2, 15,
};
static const uint8_t k_anchor3a[64] = {
    3, 3, 15, 15, 8, 3, 15, 15, 8, 8, 6, 6, 6, 5, 3, 3, 3, 3, 8, 15, 3, 3, 6, 10, 5, 8, 8, 6, 8, 5, 15, 15,
    8, 15, 3, 5, 6, 10, 8, 15, 15, 3, 15, 5, 15, 15, 15, 15, 3, 15, 5, 5, 5, 8, 5, 10, 5, 10, 8, 13, 15, 12, 3, 3,
};
static const uint8_t k_anchor3b[64] = {
    15, 8, 8, 3, 15, 15, 3, 8, 15, 15, 15, 15, 15, 15, 15, 8, 15, 8, 15, 3, 15, 8, 15, 8, 3, 15, 6, 10, 15, 15, 10, 8,
    15, 3, 15, 10, 10, 8, 9, 10, 6, 15, 8, 15, 3, 6, 6, 8, 15, 3, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 3, 15, 15, 8,
};
static const uint8_t k_weight2[4] = { 0, 21, 43, 64 }, k_weight3[8] = { 0, 9, 18, 27, 37, 46, 55, 64 },
                     k_weight4[16] = { 0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64 };

/* What each mode has: subsets, the partition's bits, rotation, index selection, the colour's and alpha's bits, a low
 * bit for each endpoint or one for each subset, and the bits of its one or two index sets */
static const struct { uint8_t ns, pb, rb, isb, cb, ab, epb, spb, ib, ib2; } k_mode[8] = {
    { 3, 4, 0, 0, 4, 0, 1, 0, 3, 0 }, { 2, 6, 0, 0, 6, 0, 0, 1, 3, 0 }, { 3, 6, 0, 0, 5, 0, 0, 0, 2, 0 },
    { 2, 6, 0, 0, 7, 0, 1, 0, 2, 0 }, { 1, 0, 2, 1, 5, 6, 0, 0, 2, 3 }, { 1, 0, 2, 0, 7, 8, 0, 0, 2, 2 },
    { 1, 0, 0, 0, 7, 7, 1, 0, 4, 0 }, { 2, 6, 0, 0, 5, 5, 1, 0, 2, 0 },
};

typedef struct { uint64_t lo, hi; } Bits;

static unsigned take(Bits *b, unsigned n)
{
    if (!n)
        return 0;
    unsigned v = (unsigned)(b->lo & ((1u << n) - 1));
    b->lo = b->lo >> n | b->hi << (64 - n);
    b->hi >>= n;
    return v;
}

static uint8_t mix(unsigned a, unsigned b, unsigned index, unsigned bits)
{
    unsigned w = bits == 2 ? k_weight2[index] : bits == 3 ? k_weight3[index] : k_weight4[index];
    return (uint8_t)((a * (64 - w) + b * w + 32) >> 6);
}

void ngb_bc7_block(const uint8_t block[16], uint8_t rgba[64])
{
    Bits b = { 0, 0 };
    for (int i = 0; i < 8; i++) {
        b.lo |= (uint64_t)block[i] << (8 * i);
        b.hi |= (uint64_t)block[8 + i] << (8 * i);
    }
    unsigned mode = 0;
    while (mode < 8 && !(block[0] >> mode & 1))
        mode++;
    if (mode == 8) {
        memset(rgba, 0, 64);
        return;
    }
    take(&b, mode + 1);
    const unsigned ns = k_mode[mode].ns, ib = k_mode[mode].ib, ib2 = k_mode[mode].ib2;
    unsigned cb = k_mode[mode].cb, ab = k_mode[mode].ab;
    const unsigned part = take(&b, k_mode[mode].pb), rot = take(&b, k_mode[mode].rb), sel = take(&b, k_mode[mode].isb);
    unsigned e[6][4];
    for (int c = 0; c < 3; c++)
        for (unsigned i = 0; i < 2 * ns; i++)
            e[i][c] = take(&b, cb);
    for (unsigned i = 0; i < 2 * ns; i++)
        e[i][3] = ab ? take(&b, ab) : 255;
    if (k_mode[mode].epb || k_mode[mode].spb) {
        unsigned p[6];
        for (unsigned i = 0; i < 2 * ns; i++)
            p[i] = k_mode[mode].epb || !(i & 1) ? take(&b, 1) : p[i - 1];
        for (unsigned i = 0; i < 2 * ns; i++)
            for (int c = 0; c < (ab ? 4 : 3); c++)
                e[i][c] = e[i][c] << 1 | p[i];
        cb++;
        if (ab)
            ab++;
    }
    for (unsigned i = 0; i < 2 * ns; i++)      /* to 8 bits: the top ones again below */
        for (int c = 0; c < (ab ? 4 : 3); c++) {
            unsigned n = c == 3 ? ab : cb;
            e[i][c] = e[i][c] << (8 - n);
            e[i][c] |= e[i][c] >> n;
        }
    uint8_t subset[16], first[16], second[16];
    for (unsigned i = 0; i < 16; i++) {
        subset[i] = ns == 2 ? k_part2[part] >> i & 1 : ns == 3 ? k_part3[part] >> (2 * i) & 3 : 0;
        int anchor = i == 0 || (ns == 2 && i == k_anchor2[part]) ||
                     (ns == 3 && (i == k_anchor3a[part] || i == k_anchor3b[part]));
        first[i] = (uint8_t)take(&b, ib - (unsigned)anchor);
    }
    for (unsigned i = 0; ib2 && i < 16; i++)
        second[i] = (uint8_t)take(&b, ib2 - (i == 0));
    for (unsigned i = 0; i < 16; i++) {
        const unsigned *a = e[2 * subset[i]], *z = e[2 * subset[i] + 1];
        unsigned ci = first[i], cn = ib, ai = ci, an = cn;
        if (ib2) {
            ai = second[i];
            an = ib2;
            if (sel) {
                ai = ci; an = cn;
                ci = second[i]; cn = ib2;
            }
        }
        uint8_t *o = rgba + 4 * i;
        for (int c = 0; c < 3; c++)
            o[c] = mix(a[c], z[c], ci, cn);
        o[3] = mix(a[3], z[3], ai, an);
        if (rot) {
            uint8_t t = o[3];
            o[3] = o[rot - 1];
            o[rot - 1] = t;
        }
    }
}
