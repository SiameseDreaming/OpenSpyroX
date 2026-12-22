#ifndef XBOX_control_BMP_H
#define XBOX_control_BMP_H
#include <stddef.h>
#include <stdint.h>
#include "preview_preview.h"

/* Callback must write all len bytes, returning len on success. */
typedef size_t (*Xbox_control_WriteChunk)(void *context, const void *bytes, size_t len);
typedef struct Xbox_control_BmpStats {
    uint32_t bytes_written;
    uint32_t image_pixels;
    uint32_t nonblack_pixels;
    uint32_t checksum;
    uint32_t reason; /* 0=success, 1=invalid PS1 frame, 2=write failure */
} Xbox_control_BmpStats;

/* Exact RGB555/RGB24 PS1 VRAM -> 24-bit BGR Windows BMP (bottom-up).
 * No heap, no secondary full-frame buffer; bounded 1923-byte row buffer.
 * This is an OFFLINE diagnostic dump of existing VRAM, not gameplay video. */
int xbox_control_bmp_write(Xbox_preview_ReadWord rd, void *readctx,
                     uint32_t dx, uint32_t dy, uint32_t width,
                     uint32_t height, uint32_t rgb24,
                     Xbox_control_WriteChunk writer, void *writectx,
                     Xbox_control_BmpStats *stats);
#endif
