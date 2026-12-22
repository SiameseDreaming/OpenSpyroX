#ifndef OPENSPYROX_XBOX_DRAW_GPU_H
#define OPENSPYROX_XBOX_DRAW_GPU_H
#include <stdint.h>
/* GP0 34h opaque Gouraud textured triangle, shared VRAM, 9 words. */
uint32_t xbox_draw_gt3_count(void);
uint32_t xbox_draw_gt3_pixels(void);
uint32_t xbox_draw_gt3_transparent(void);
uint32_t xbox_draw_gt3_tpage(void);
uint32_t xbox_draw_gt3_clut(void);
uint32_t xbox_draw_gt3_depth(void);
uint32_t xbox_draw_gt3_uv(uint32_t i);
#endif
