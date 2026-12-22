#ifndef OPENSPYROX_XBOX_WRITE_GPU_H
#define OPENSPYROX_XBOX_WRITE_GPU_H
#include <stdint.h>
/* CPU-side PS1 GP0 0x30 path; this is not an NV2A renderer. */
#define XBOX_write_MAX_G3_PER_RUN 2048u
#define XBOX_write_ERROR_NONE 0u
#define XBOX_write_ERROR_EMPTY 1u
#define XBOX_write_ERROR_RANGE 2u
#define XBOX_write_ERROR_OPCODE 3u
#define XBOX_write_ERROR_STATE 4u
#define XBOX_write_ERROR_MASK 5u
#define XBOX_write_ERROR_BUDGET 6u
#define XBOX_write_ERROR_CAPTURE 7u
#define XBOX_write_ERROR_RASTER 8u
typedef struct Xbox_write_GpuStats {
    uint32_t calls, accepted, consumed_words, pixels, degenerate, clipped;
    uint32_t failures, last_error, last_opcode, last_guest_addr, last_max_words;
    uint32_t first_x, first_y, last_x, last_y, last_rgb555, wrote_pixels;
} Xbox_write_GpuStats;
void xbox_write_gpu_reset(void);
Xbox_write_GpuStats xbox_write_gpu_snapshot(void);
uint32_t xbox_write_gpu_accepted(void);
uint32_t xbox_write_push_prim(uint32_t guest_addr, uint32_t max_words);
uint16_t xbox_write_vram_plot_rgb(int32_t x,int32_t y,uint32_t rgb);
#endif
