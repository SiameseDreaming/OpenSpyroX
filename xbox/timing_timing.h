#ifndef OPENSPYROX_XBOX_TIMING_TIMING_H
#define OPENSPYROX_XBOX_TIMING_TIMING_H
#include <stdint.h>
#define XBOX_timing_FPS_WINDOW 9u
/* Main-thread-owned snapshots: no unsafe guest/worker reads during execution. */
typedef struct Xbox_timing_Timing {
    uint32_t last_yield, seen_yield, resume_ms, resume_valid;
    uint32_t yield_times[XBOX_timing_FPS_WINDOW], times_count, times_head;
    uint32_t fps_x100, work_last_ms, work_peak_ms, work_frames;
    uint64_t work_total_ms;
    uint32_t draw_last_tenths_ms, draw_peak_tenths_ms, draw_share_pct;
    uint64_t draw_last_cycles, draw_total_cycles;
    uint64_t previous_draw_cycles;
    uint32_t packets_last, polygons_last, previous_packets, previous_polygons;
    uint32_t capture_last_ms, capture_peak_ms, capture_total_ms;
    uint32_t blit_last_ms, blit_peak_ms, blit_total_ms;
    uint32_t capture_samples, blit_samples;
} Xbox_timing_Timing;
void xbox_timing_timing_reset(Xbox_timing_Timing *p);
void xbox_timing_timing_resume(Xbox_timing_Timing *p, uint32_t now_ms);
/* Returns 1 only for a new, parked guest VBlank. */
int xbox_timing_timing_park(Xbox_timing_Timing *p, uint32_t now_ms, uint32_t yield,
                       uint64_t gpu_cycles, uint32_t packets, uint32_t polygons);
void xbox_timing_timing_capture(Xbox_timing_Timing *p, uint32_t duration_ms);
void xbox_timing_timing_blit(Xbox_timing_Timing *p, uint32_t duration_ms);
#endif
