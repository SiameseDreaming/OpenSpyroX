#include "timing_timing.h"
/* Stock Xbox Celeron runs at ~733 MHz: approximately 733333 cycles per ms.
   Display estimates only; no clock multiplier is applied to GPU packet code. */
#define X_timing_CYCLES_PER_MS 733333ull
void xbox_timing_timing_reset(Xbox_timing_Timing *p) { if (p) *p=(Xbox_timing_Timing){0}; }
void xbox_timing_timing_resume(Xbox_timing_Timing *p, uint32_t now_ms) {
    if (!p) return;
    p->resume_ms = now_ms;
    p->resume_valid = 1u;
}
int xbox_timing_timing_park(Xbox_timing_Timing *p, uint32_t now_ms, uint32_t yield,
                       uint64_t gpu_cycles, uint32_t packets, uint32_t polygons) {
    uint32_t oldest, intervals, span;
    if (!p || !yield || (p->seen_yield && p->last_yield == yield)) return 0;
    p->seen_yield=1u;
    p->last_yield=yield;
    p->yield_times[p->times_head]=now_ms;
    p->times_head=(p->times_head+1u)%XBOX_timing_FPS_WINDOW;
    if (p->times_count < XBOX_timing_FPS_WINDOW) ++p->times_count;
    if (p->times_count >= 2u) {
        /* Oldest timestamp among the last 9 yields -> up to 8 intervals. */
        oldest=(p->times_head+XBOX_timing_FPS_WINDOW-p->times_count)%XBOX_timing_FPS_WINDOW;
        intervals=p->times_count-1u;
        span=now_ms-p->yield_times[oldest];
        p->fps_x100=span ? (uint32_t)(((uint64_t)intervals*100000ull+span/2u)/span) : 0u;
    }
    p->packets_last=packets-p->previous_packets;
    p->polygons_last=polygons-p->previous_polygons;
    p->previous_packets=packets;
    p->previous_polygons=polygons;
    p->draw_last_cycles=gpu_cycles-p->previous_draw_cycles;
    p->previous_draw_cycles=gpu_cycles;
    p->draw_total_cycles=gpu_cycles;
    p->draw_last_tenths_ms=(uint32_t)(p->draw_last_cycles/(X_timing_CYCLES_PER_MS/10ull));
    if (p->draw_last_tenths_ms>p->draw_peak_tenths_ms)
        p->draw_peak_tenths_ms=p->draw_last_tenths_ms;
    if (p->resume_valid) {
        p->work_last_ms=now_ms-p->resume_ms;
        if (p->work_last_ms>p->work_peak_ms) p->work_peak_ms=p->work_last_ms;
        p->work_total_ms+=p->work_last_ms;
        ++p->work_frames;
        p->draw_share_pct = p->work_last_ms ?
            (uint32_t)((p->draw_last_cycles*100ull)/
             ((uint64_t)p->work_last_ms*X_timing_CYCLES_PER_MS)) : 0u;
        if (p->draw_share_pct>100u) p->draw_share_pct=100u;
        p->resume_valid=0u;
    } else {
        p->work_last_ms=0u;
        p->draw_share_pct=0u;
    }
    return 1;
}
void xbox_timing_timing_capture(Xbox_timing_Timing *p, uint32_t ms) {
    if (!p) return;
    p->capture_last_ms=ms;
    if (ms>p->capture_peak_ms) p->capture_peak_ms=ms;
    p->capture_total_ms+=ms;
    ++p->capture_samples;
}
void xbox_timing_timing_blit(Xbox_timing_Timing *p, uint32_t ms) {
    if (!p) return;
    p->blit_last_ms=ms;
    if (ms>p->blit_peak_ms) p->blit_peak_ms=ms;
    p->blit_total_ms+=ms;
    ++p->blit_samples;
}
