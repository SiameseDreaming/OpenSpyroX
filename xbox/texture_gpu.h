#ifndef OPENSPYROX_XBOX_TEXTURE_GPU_H
#define OPENSPYROX_XBOX_TEXTURE_GPU_H
#include <stdint.h>
/* GP0 3Ch opaque shaded textured quad; uses same shared PS1 VRAM. */
void xbox_texture_vram_write555(int32_t x,int32_t y,uint16_t raw);
uint32_t xbox_texture_gt4_count(void);
uint32_t xbox_texture_gt4_pixels(void);
uint32_t xbox_texture_gt4_transparent(void);
uint32_t xbox_texture_gt4_tpage(void);
uint32_t xbox_texture_gt4_clut(void);
uint32_t xbox_texture_gt4_depth(void);
uint32_t xbox_texture_gt4_uv(uint32_t i);
#endif
