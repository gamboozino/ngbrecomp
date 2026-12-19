/*
 * texpack.h -- host-side interface to the NV2A Vulkan texture pack toggle
 * (defined in xboxrecomp/src/nv2a_vk/xemu/pgraph/vk/texpack.c).
 */
#ifndef NGB_TEXPACK_H
#define NGB_TEXPACK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void pgraph_vk_texpack_set_enabled(bool enabled);
bool pgraph_vk_texpack_active(void);
bool pgraph_vk_texpack_enabled(void);
bool pgraph_vk_texpack_has(uint64_t id);
uint8_t *pgraph_vk_texpack_load(uint64_t id, int *w, int *h);
void pgraph_vk_texpack_free(uint8_t *px);
int pgraph_vk_texpack_kind(uint64_t id);
bool pgraph_vk_texpack_is_mem(uint64_t id);
uint8_t *pgraph_vk_texpack_read(uint64_t id, size_t *len);
void pgraph_vk_texpack_free_read(uint8_t *p);
void pgraph_vk_texpack_own(uint32_t addr, uint32_t len);   /* a texture the port draws: never dumped */
bool pgraph_vk_texpack_is_own(uint32_t addr);
#ifdef VK_VERSION_1_0
void pgraph_vk_texpack_dump(uint64_t id, const void *data, int w, int h,
                            VkFormat fmt, VkComponentMapping map);
#endif

#ifdef __cplusplus
}
#endif

#endif
