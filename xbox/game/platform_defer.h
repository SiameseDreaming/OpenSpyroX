#pragma once
#include "platform_snapshot.h"
#include <stdint.h>
#define X_live_CAP 2048u
#define X_live_TITLE_CAP 8192u
#include "platform_session.h"
typedef struct {
    uint32_t spans_atlas,grouped_atlas,advanced_atlas,stationary_atlas,moved_atlas;
    uint32_t pause_snapshots,rectangles;
    uint32_t prefix,independent,saved_uploads,saved_commands,saved_discards,saved_replays;
    uint32_t queued,discarded,replayed,pending,peak,unsafe,capacity,partial,transfers,reads;
    uint32_t quads[4],quad_replays[4];
    uint32_t lines_queued,lines_replayed,lines50;
    uint32_t fades,fade_discard,fade_replay;
    uint64_t replay_cycles;
} X_live_Stats;
extern uint32_t x_live_semi[4],x_live_g3[4],x_live_g4[4];
extern X_live_Stats x_live;
void x_live_start(void);
void x_live_title_start(void);
void x_live_finish(void);
void x_live_drain(void);
int before_upload_live(unsigned x,unsigned y,unsigned w,unsigned h);
void x_live_clear(uint32_t x,uint32_t y,uint32_t w,uint32_t h);
/* Worker writes only. UI reads only at a cooperative park. */
extern uint64_t x_live_revision;
unsigned pause_begin_live(void);
void pause_end_live(unsigned);
