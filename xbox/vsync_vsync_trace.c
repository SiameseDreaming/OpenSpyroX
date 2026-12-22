/* Xbox_vsync: guest caller PCs for the real, bounded Psyz_VideoVSync import.
 * This is a read-only diagnostic. The Xbox_coop guest thread is the sole writer;
 * values are only displayed after the guest has stopped/parked.
 */
#include "vsync_vsync_trace.h"
static volatile uint32_t calls,queries,wait_modes;
static volatile uint32_t first_pc,last_pc,first_tick,last_tick,last_mode;
static volatile uint32_t guard_pc,guard_reason;
static volatile uint32_t nsites,overflow,site_pc[XBOX_vsync_SITES],site_hits[XBOX_vsync_SITES];
static volatile uint32_t bins[XBOX_vsync_BINS];
void xbox_vsync_vsync_reset(void) {
    uint32_t i;
    calls=queries=wait_modes=0;
    first_pc=last_pc=first_tick=last_tick=last_mode=0;
    guard_pc=guard_reason=0;
    nsites=overflow=0;
    for(i=0;i<XBOX_vsync_SITES;++i) site_pc[i]=site_hits[i]=0;
    for(i=0;i<XBOX_vsync_BINS;++i) bins[i]=0;
}
static uint32_t xbox_vsync_bucket_for(uint32_t tick) {
    if(tick < 80u) return 0;
    if(tick < 120u) return 1;
    if(tick < 240u) return 2;
    if(tick < 360u) return 3;
    return 4;
}
void xbox_vsync_vsync_record(uint32_t caller_pc,uint32_t mode,uint32_t before_tick,
                         uint32_t after_tick,uint32_t guard) {
    uint32_t i;
    if(!calls) {first_pc=caller_pc;first_tick=before_tick;}
    ++calls;
    last_pc=caller_pc;
    last_tick=after_tick;
    last_mode=mode;
    if((int32_t)mode < 0) ++queries; else ++wait_modes;
    ++bins[xbox_vsync_bucket_for(before_tick)];
    if(guard && !guard_reason) {guard_reason=guard;guard_pc=caller_pc;}
    for(i=0;i<nsites;++i) {
        if(site_pc[i]==caller_pc) {++site_hits[i];return;}
    }
    if(nsites<XBOX_vsync_SITES) {
        site_pc[nsites]=caller_pc;
        site_hits[nsites]=1;
        ++nsites;
    } else ++overflow;
}
uint32_t xbox_vsync_calls(void) {return calls;}
uint32_t xbox_vsync_queries(void) {return queries;}
uint32_t xbox_vsync_wait_modes(void) {return wait_modes;}
uint32_t xbox_vsync_first_pc(void) {return first_pc;}
uint32_t xbox_vsync_last_pc(void) {return last_pc;}
uint32_t xbox_vsync_first_tick(void) {return first_tick;}
uint32_t xbox_vsync_last_tick(void) {return last_tick;}
uint32_t xbox_vsync_last_mode(void) {return last_mode;}
uint32_t xbox_vsync_guard_pc(void) {return guard_pc;}
uint32_t xbox_vsync_guard_reason(void) {return guard_reason;}
uint32_t xbox_vsync_site_count(void) {return nsites;}
uint32_t xbox_vsync_site_pc(uint32_t i) {return i<XBOX_vsync_SITES?site_pc[i]:0;}
uint32_t xbox_vsync_site_hits(uint32_t i) {return i<XBOX_vsync_SITES?site_hits[i]:0;}
uint32_t xbox_vsync_overflow(void) {return overflow;}
uint32_t xbox_vsync_bin(uint32_t i) {return i<XBOX_vsync_BINS?bins[i]:0;}
