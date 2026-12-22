#pragma once
/* BC7 (BPTC) pictures decoded on the CPU: a texture pack's on a GPU without BC formats, and where the port draws a
 * pack's picture itself (src/d3d/vk/pack_loader.cpp, src/pause_tab.c). */
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
/* One 16-byte block to its 4 x 4 texels, R G B A, a row after another. A block of no mode (its first byte 0) is
 * all zero, as on a GPU. */
void ngb_bc7_block(const uint8_t block[16], uint8_t rgba[64]);
#ifdef __cplusplus
}
#endif
