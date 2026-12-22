#ifndef OPENSPYROX_XBOX_TRIANGLE_TRIANGLE_H
#define OPENSPYROX_XBOX_TRIANGLE_TRIANGLE_H
#include <stdint.h>
#include <stddef.h>
/* Xbox_triangle: diagnostic, bounded CPU raster preview of captured GP0 0x30.
 * NOT a substitute for the full PS1 GPU backend/VRAM primitive submission.
 * Coordinates use signed 16-bit PS1 vertex fields; colours are RGB888.
 */
typedef struct Xbox_triangle_Vertex { int16_t x,y; uint8_t r,g,b; } Xbox_triangle_Vertex;
typedef struct Xbox_triangle_G3 { Xbox_triangle_Vertex v[3]; uint32_t opcode; } Xbox_triangle_G3;
typedef struct Xbox_triangle_Stats { uint32_t drawn_pixels, accepted, unsupported, degenerate, clipped; } Xbox_triangle_Stats;
typedef void (*Xbox_triangle_PixelFn)(void *ctx, int32_t x, int32_t y, uint32_t rgb);
int xbox_triangle_decode_g3(const uint32_t *words, uint32_t word_count, Xbox_triangle_G3 *out);
Xbox_triangle_Stats xbox_triangle_raster_g3(const Xbox_triangle_G3 *tri,
    int32_t clip_x0, int32_t clip_y0, int32_t clip_x1, int32_t clip_y1,
    int32_t offset_x, int32_t offset_y, Xbox_triangle_PixelFn pixel, void *ctx);
/* Drawing callback for magnified preview; no Xbox SDK dependency. */
typedef struct Xbox_triangle_Backbuffer { uint8_t *data; uint32_t pitch, width, height;
    int32_t origin_x,origin_y,min_source_x,min_source_y,scale; } Xbox_triangle_Backbuffer;
void xbox_triangle_preview_pixel(void *ctx,int32_t x,int32_t y,uint32_t rgb);
void xbox_triangle_clear_backbuffer(Xbox_triangle_Backbuffer *dst,uint32_t rgb);
#endif
