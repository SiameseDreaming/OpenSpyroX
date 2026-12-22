#ifndef OPENSPYROX_XBOX_RENDER_GPU_H
#define OPENSPYROX_XBOX_RENDER_GPU_H
#include <stdint.h>
/* Additional read-only counters; existing Xbox_write_GpuStats API remains ABI-compatible. */
uint32_t xbox_render_g3_count(void);
uint32_t xbox_render_f3_count(void);
uint32_t xbox_render_f3_pixels(void);
uint32_t xbox_render_flat_rgb(void);
uint32_t xbox_render_flat_xy(uint32_t index);
uint32_t xbox_render_last_consumed(void);
#endif
