/* Xbox_probe: read-only evidence that generated actor-renderer code actually
 * executed. Both real guest memory helpers keep their original behaviour.
 * Evidence is helper CALLS in the actor function, NOT a function-entry hook.
 * The first helper (return PC actor+0x4C) is especially close to entry.
 * The guest runs on its own thread; read these values only once parked/ended.
 */
#include "probe_trace.h"
#include <stdint.h>
extern uint32_t xbox_sync_vsync_waited_vblanks(void);
#define XBOX_probe_ACTOR_SPAN 0x00005EF0u
#define XBOX_probe_NEAR_ENTRY_PC 0x0000004Cu
#define XBOX_probe_SOURCE_PC 0x00000BE6u
#define XBOX_probe_FIELD_PC 0x000027F9u
#define XBOX_probe_FAIL_PC 0x0000308Du
volatile uint32_t xbox_probe_actor_start, xbox_probe_actor_end;
static volatile uint32_t checked_count, valid_count, invalid_count;
static volatile uint32_t checked_fail_count, entry_count, source_count;
static volatile uint32_t field_count, fail_check_count;
static volatile uint32_t first_site,last_site,last_addr,first_tick,last_tick;
static volatile uint32_t actor_events, checked_buckets[XBOX_probe_BUCKETS];
static volatile uint32_t valid_buckets[XBOX_probe_BUCKETS];

static uint32_t bucket_for(uint32_t tick) {
    if (tick < 80u) return 0;
    if (tick < 120u) return 1;
    if (tick < 240u) return 2;
    if (tick < 360u) return 3;
    return 4;
}
void xbox_probe_reset(uint32_t start) {
    uint32_t i;
    /* Reject wraparound when forming an actor range. */
    xbox_probe_actor_start=0;
    xbox_probe_actor_end=0;
    checked_count=valid_count=invalid_count=checked_fail_count=0;
    entry_count=source_count=field_count=fail_check_count=0;
    first_site=last_site=last_addr=first_tick=last_tick=actor_events=0;
    for (i=0;i<XBOX_probe_BUCKETS;++i) checked_buckets[i]=valid_buckets[i]=0;
    if (start && start<=UINT32_MAX-XBOX_probe_ACTOR_SPAN) {
        xbox_probe_actor_end=start+XBOX_probe_ACTOR_SPAN;
        xbox_probe_actor_start=start;
    }
}
static int within_actor(uint32_t pc) {
    return xbox_probe_actor_start!=0 && pc>=xbox_probe_actor_start && pc<xbox_probe_actor_end;
}
static void hit(uint32_t pc,uint32_t addr,uint32_t tick) {
    if (!actor_events) {
        first_site=pc;
        first_tick=tick;
    }
    ++actor_events;
    last_site=pc;
    last_addr=addr;
    last_tick=tick;
}
void xbox_probe_observe_checked(uint32_t pc, uint32_t addr_lo, uint32_t addr_hi,
                            uint32_t size_lo, uint32_t size_hi, uint32_t success) {
    uint32_t tick;
    (void)addr_hi; (void)size_lo; (void)size_hi;
    if (!within_actor(pc)) return;
    tick=xbox_sync_vsync_waited_vblanks();
    hit(pc,addr_lo,tick);
    ++checked_count;
    ++checked_buckets[bucket_for(tick)];
    if (!success) ++checked_fail_count;
    if (pc==xbox_probe_actor_start+XBOX_probe_SOURCE_PC) ++source_count;
    if (pc==xbox_probe_actor_start+XBOX_probe_FIELD_PC) ++field_count;
}
void xbox_probe_observe_valid(uint32_t result, uint32_t addr_lo, uint32_t addr_hi,
                          uint32_t size_lo, uint32_t size_hi, uint32_t pc) {
    uint32_t tick;
    (void)addr_hi; (void)size_lo; (void)size_hi;
    if (!within_actor(pc)) return;
    tick=xbox_sync_vsync_waited_vblanks();
    hit(pc,addr_lo,tick);
    ++valid_count;
    ++valid_buckets[bucket_for(tick)];
    if (!(result & 0xffu)) ++invalid_count;
    if (pc==xbox_probe_actor_start+XBOX_probe_NEAR_ENTRY_PC) ++entry_count;
    if (pc==xbox_probe_actor_start+XBOX_probe_FAIL_PC) ++fail_check_count;
}
uint32_t xbox_probe_actor_helpers(void) {return actor_events;}
uint32_t xbox_probe_checked_hits(void) {return checked_count;}
uint32_t xbox_probe_valid_hits(void) {return valid_count;}
uint32_t xbox_probe_invalid_hits(void) {return invalid_count;}
uint32_t xbox_probe_entry_near_hits(void) {return entry_count;}
uint32_t xbox_probe_source_hits(void) {return source_count;}
uint32_t xbox_probe_field_hits(void) {return field_count;}
uint32_t xbox_probe_fail_site_hits(void) {return fail_check_count;}
uint32_t xbox_probe_first_pc(void) {return first_site;}
uint32_t xbox_probe_last_pc(void) {return last_site;}
uint32_t xbox_probe_last_addr(void) {return last_addr;}
uint32_t xbox_probe_first_tick(void) {return first_tick;}
uint32_t xbox_probe_last_tick(void) {return last_tick;}
uint32_t xbox_probe_bucket_checked(uint32_t bucket) {
    return bucket<XBOX_probe_BUCKETS?checked_buckets[bucket]:0;
}
uint32_t xbox_probe_bucket_valid(uint32_t bucket) {
    return bucket<XBOX_probe_BUCKETS?valid_buckets[bucket]:0;
}
uint32_t xbox_probe_bad_checked_hits(void) {return checked_fail_count;}
