#ifndef OPENSPYROX_XBOX_VRAM_VRAM_H
#define OPENSPYROX_XBOX_VRAM_VRAM_H
#include <stdint.h>

/* CPU-side PS1 1024x512, 16-bit VRAM backing store.  Exactly 1 MiB.
   This stage does not submit rendering to the Xbox NV2A. */
#define XBOX_vram_VRAM_WIDTH 1024u
#define XBOX_vram_VRAM_HEIGHT 512u
#define XBOX_vram_VRAM_BYTES (XBOX_vram_VRAM_WIDTH * XBOX_vram_VRAM_HEIGHT * 2u)

void xbox_vram_vram_reset(void);
uint32_t xbox_vram_clear_calls(void);
uint32_t xbox_vram_load_calls(void);
uint32_t xbox_vram_store_calls(void);
uint32_t xbox_vram_move_calls(void);
uint32_t xbox_vram_bad_rects(void);
uint32_t xbox_vram_last_x(void);
uint32_t xbox_vram_last_y(void);
uint32_t xbox_vram_last_w(void);
uint32_t xbox_vram_last_h(void);
uint32_t xbox_vram_last_colour(void);
uint32_t xbox_vram_last_pixels(void);
uint16_t xbox_vram_pixel(uint32_t x, uint32_t y);

#endif
