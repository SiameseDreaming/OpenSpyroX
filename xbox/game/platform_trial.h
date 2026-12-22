#pragma once
#include <stdint.h>
/* The worker owns the counters between cooperative parks. */
enum { BASE_live, WORLD_live, ACTORS_live, SKY_live, SILENT_live, LEAN_live, BULK_live, AUTO_live, STOP_live };
extern unsigned trial_live;
typedef struct {
    unsigned records,omitted,blocks,muted,bulk,words,materials,pairs;
    uint64_t mix,cd;
} TrialCost_live;
#ifdef TRIAL_live_OWNER
unsigned trial_live;
TrialCost_live cost_live;
unsigned light_live;
unsigned native_live,registers_live=1,geo_calls_live[3];
unsigned loops_live,transfers_live[2];
unsigned shade_calls_live[3];
#else
extern TrialCost_live cost_live;
extern unsigned light_live;
#endif
