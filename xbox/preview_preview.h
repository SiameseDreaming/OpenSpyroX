#ifndef OPENSPYROX_XBOX_PREVIEW_PREVIEW_H
#define OPENSPYROX_XBOX_PREVIEW_PREVIEW_H
#include <stdint.h>
/* Read-only snapshot from the existing 1024x512 PS1 VRAM. No new 1MiB buffer. */
#define XBOX_preview_PREVIEW_COLS 40u
#define XBOX_preview_PREVIEW_ROWS 30u
/* Caller supplies the Xbox_vram VRAM pixel accessor. */
typedef uint16_t (*Xbox_preview_ReadWord)(void *, uint32_t, uint32_t);
typedef struct Xbox_preview_Probe {
    uint32_t sampled;
    uint32_t nonblack;
    uint32_t checksum;
    uint32_t invalid;
} Xbox_preview_Probe;
uint32_t xbox_preview_preview_rgb(Xbox_preview_ReadWord readword, void *opaque,
                            uint32_t display_x, uint32_t display_y,
                            uint32_t display_width, uint32_t display_height,
                            uint32_t is_24bpp, uint32_t x, uint32_t y);
uint32_t xbox_preview_preview_sample(Xbox_preview_ReadWord readword, void *opaque,
                               uint32_t display_x, uint32_t display_y,
                               uint32_t display_width, uint32_t display_height,
                               uint32_t is_24bpp, uint32_t col, uint32_t row);
Xbox_preview_Probe xbox_preview_preview_probe(Xbox_preview_ReadWord readword, void *opaque,
                                 uint32_t display_x, uint32_t display_y,
                                 uint32_t display_width, uint32_t display_height,
                                 uint32_t is_24bpp);
#endif
