/* Xbox_preview: read-only, downsampled diagnostic preview of existing Xbox_vram PS1 VRAM.
 * 15-bit: one 16-bit RGB555 word per displayed pixel.
 * 24-bit: packed RGB bytes across consecutive 16-bit VRAM words; a 512-pixel
 *         line occupies 768 16-bit VRAM words (as seen on Xbox_input/20 hardware).
 * Xbox NV2A is used ONLY for pbkit's debug preview rectangles. There is still
 * no PS1 primitive rasterization, MDEC decoder, or real-time game presentation.
 */
#include "preview_preview.h"
#include <stddef.h>

#define XBOX_preview_VRAM_WORDS 1024u
#define XBOX_preview_VRAM_ROWS 512u

static uint8_t xbox_preview_byte(Xbox_preview_ReadWord rd, void *ctx,
                           uint32_t row, uint32_t byte_offset) {
    uint16_t w = rd(ctx, byte_offset / 2u, row);
    return (uint8_t)((byte_offset & 1u) ? (w >> 8) : (w & 0xffu));
}

uint32_t xbox_preview_preview_rgb(Xbox_preview_ReadWord rd, void *ctx,
                            uint32_t dx, uint32_t dy,
                            uint32_t width, uint32_t height,
                            uint32_t rgb24, uint32_t x, uint32_t y) {
    uint32_t row, v;
    if (!rd || !width || !height || x >= width || y >= height) return 0;
    if (dy >= XBOX_preview_VRAM_ROWS || y >= XBOX_preview_VRAM_ROWS - dy) return 0;
    row = dy + y;
    if (rgb24) {
        /* VRAM X is measured in 16-bit words even for RGB24 displays. */
        uint32_t offset;
        uint8_t r, g, b;
        if (dx >= XBOX_preview_VRAM_WORDS || x > 682u) return 0;
        offset = 2u * dx + 3u * x;
        if (offset > 2u * XBOX_preview_VRAM_WORDS - 3u) return 0;
        r = xbox_preview_byte(rd, ctx, row, offset);
        g = xbox_preview_byte(rd, ctx, row, offset + 1u);
        b = xbox_preview_byte(rd, ctx, row, offset + 2u);
        return ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
    }
    if (dx >= XBOX_preview_VRAM_WORDS || x >= XBOX_preview_VRAM_WORDS - dx) return 0;
    v = rd(ctx, dx + x, row);
    /* RGB555: red is in bits 0..4, green 5..9, blue 10..14. */
    return ((((v & 31u) * 255u + 15u) / 31u) << 16) |
           (((((v >> 5) & 31u) * 255u + 15u) / 31u) << 8) |
           ((((v >> 10) & 31u) * 255u + 15u) / 31u);
}

uint32_t xbox_preview_preview_sample(Xbox_preview_ReadWord rd, void *ctx,
                               uint32_t dx, uint32_t dy,
                               uint32_t width, uint32_t height,
                               uint32_t rgb24, uint32_t col, uint32_t row) {
    uint32_t x, y;
    if (col >= XBOX_preview_PREVIEW_COLS || row >= XBOX_preview_PREVIEW_ROWS ||
        width == 0 || height == 0 || width > 640u || height > 512u) return 0;
    /* Sample cell centres. Restricted widths avoid overflow in this product. */
    x = ((2u * col + 1u) * width) / (2u * XBOX_preview_PREVIEW_COLS);
    y = ((2u * row + 1u) * height) / (2u * XBOX_preview_PREVIEW_ROWS);
    if (x >= width) x = width - 1u;
    if (y >= height) y = height - 1u;
    return xbox_preview_preview_rgb(rd, ctx, dx, dy, width, height, rgb24, x, y);
}

Xbox_preview_Probe xbox_preview_preview_probe(Xbox_preview_ReadWord rd, void *ctx,
                                 uint32_t dx, uint32_t dy,
                                 uint32_t width, uint32_t height,
                                 uint32_t rgb24) {
    Xbox_preview_Probe p = {0u, 0u, 2166136261u, 0u};
    uint32_t x, y;
    if (!rd || !width || !height || width > 640u || height > 512u ||
        dx >= XBOX_preview_VRAM_WORDS || dy >= XBOX_preview_VRAM_ROWS ||
        (height > XBOX_preview_VRAM_ROWS - dy) ||
        (rgb24 ? (2u * dx + width * 3u > 2u * XBOX_preview_VRAM_WORDS)
               : (width > XBOX_preview_VRAM_WORDS - dx))) {
        p.invalid = 1u;
        return p;
    }
    for (y = 0u; y < XBOX_preview_PREVIEW_ROWS; ++y) {
        for (x = 0u; x < XBOX_preview_PREVIEW_COLS; ++x) {
            uint32_t c = xbox_preview_preview_sample(rd, ctx, dx, dy,
                                                width, height, rgb24, x, y);
            ++p.sampled;
            if (c) ++p.nonblack;
            p.checksum = (p.checksum ^ c) * 16777619u;
        }
    }
    return p;
}
