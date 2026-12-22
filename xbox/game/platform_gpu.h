#ifndef XBOX_gpu_GPU_H
#define XBOX_gpu_GPU_H
#include <stdint.h>
#include "platform_decode.h"
#include "platform_probe_point.h"
typedef struct Xbox_gpu_GpuStats {
    uint32_t ready,alloc_fail,packets,vertices,arrays,runs;
    uint32_t atlas_cycles,decode_cycles;
    uint32_t decode_ms,atlas_ms,submit_ms,frames;
    uint32_t unsupported,invalid,alpha_skipped,overflow;
    uint32_t textured_packets,valid_textured,missing_textures,patches,atlas_height;
    uint32_t texture_window_packets,fade_count,fade_rgb,additive;
    uint32_t culled,batches,probes,layers,covered,opaque_hits,alternate;
    uint32_t clipped,in_span,out_span,clip_fallback,hidden_vertices;
} Xbox_gpu_GpuStats;
/* UI thread ONLY while cooperative guest worker is paused at VSync. */
extern uint32_t x_live_splits,x_live_groups;
extern int x_live_cache,x_live_drawn;
extern uint32_t x_live_bright;
int busy_wait(void);
extern unsigned retired_wait,wait_cycles_wait,lookups_wait;
extern uint32_t x_live_breaks,x_live_reuse,x_live_waits,x_live_wait_ms,x_live_timeouts;
int xbox_gpu_gpu_capture_frame(uint32_t packet_count);
int xbox_gpu_gpu_render(void);
Xbox_gpu_GpuStats xbox_gpu_gpu_stats(void);
#endif
