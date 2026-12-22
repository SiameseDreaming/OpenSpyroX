#ifndef OPENSPYROX_XBOX_GAME_PLATFORM_BURST_H
#define OPENSPYROX_XBOX_GAME_PLATFORM_BURST_H
#include <stdint.h>
#define X_backend_FRAMES 24u
#define X_health_CAP 120u
#define X_sample_CAP 600u
#define X_frame_EMPTY_LIMIT 8u
enum { X_backend_IDLE=0, X_backend_ARMED=1, X_backend_RUNNING=2, X_backend_DONE=3, X_backend_CANCELLED=4 };
enum { X_backend_BASE=1, X_backend_SKIP=2 };
typedef struct {
    uint32_t empty_before,empty_ms;
    uint32_t fast_tri,wide_tri,fast_samples;
    uint32_t checked_calls, checks, scalars, ram_hits, module_hits, yielded, work_ms, gp0_tenths, fps_x100, skipped;
    uint32_t vertices, textured, packets, decode_ms, atlas_ms, submit_ms;
    uint32_t wall_ms, non_gp0_tenths_ms, blend_packets;
    uint32_t capture_drops, capture_bad_pointers, gpu_missing_textures;
} X_backend_Sample;
typedef struct {
    uint32_t state, mode, start_yield, last_yield, count, cancel_request;
    uint32_t last_total_skips,limit,tex8,title;
    uint32_t accepted_at_frame,empty_total,empty_streak,empty_peak,empty_ms,empty_total_ms;
    X_backend_Sample sample[X_sample_CAP];
} X_backend_Burst;
uint32_t x_frame_empty(X_backend_Burst *b,uint32_t yielded,uint32_t accepted,
                    uint32_t capture_fault,uint32_t wait_error,uint32_t work_ms,uint32_t elapsed);
int x_sample_flight(X_backend_Burst *b);
int x_health_extend(X_backend_Burst *b);
void x_backend_init(X_backend_Burst *b);
int x_backend_arm(X_backend_Burst *b, uint32_t mode);
int x_backend_begin(X_backend_Burst *b,uint32_t yielded);
int x_backend_record(X_backend_Burst *b, X_backend_Sample sample, uint32_t total_skips);
void x_backend_request_cancel(X_backend_Burst *b);
void x_backend_cancel(X_backend_Burst *b);
uint32_t x_backend_mean_work(const X_backend_Burst *b);
uint32_t x_backend_mean_gp0_tenths(const X_backend_Burst *b);
uint32_t x_backend_mean_fps_x100(const X_backend_Burst *b);
#endif
