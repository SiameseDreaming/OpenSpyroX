#include "watch_watch.h"
#include <stdint.h>

#define X_watch_GUEST_SOURCE UINT64_C(0x800757B0)
extern uint32_t __real_xbox_memory_guest_valid(uint64_t addr, uint64_t len);
extern uint8_t *__real_xbox_memory_guest_checked(uint64_t addr, uint64_t len);

static const uint8_t *x_watch_source;
static volatile uint32_t x_watch_pre, x_watch_post, x_watch_last, x_watch_polls, x_watch_changes;
static volatile uint32_t x_watch_old_first, x_watch_new_first, x_watch_first_tick;
static volatile uint32_t x_watch_detect_pc, x_watch_prior_pc, x_watch_prior_addr, x_watch_prior_size;
static volatile uint32_t x_watch_last_pc, x_watch_last_addr, x_watch_last_size, x_watch_last_tick;
static volatile uint32_t x_watch_target_hits, x_watch_target_pc, x_watch_target_tick;

static uint32_t x_watch_read(void) {
    const uint8_t *p=x_watch_source;
    return (uint32_t)p[0] | ((uint32_t)p[1]<<8) |
           ((uint32_t)p[2]<<16) | ((uint32_t)p[3]<<24);
}
static int x_watch_acquire(void) {
    if (x_watch_source) return 1;
    /* Original validation and original checked accessor only. No alias. */
    if (!__real_xbox_memory_guest_valid(X_watch_GUEST_SOURCE,4u)) return 0;
    x_watch_source=__real_xbox_memory_guest_checked(X_watch_GUEST_SOURCE,4u);
    return x_watch_source!=0;
}
void xbox_watch_watch_reset(void) {
    x_watch_source=0;
    x_watch_pre=x_watch_post=x_watch_last=x_watch_polls=x_watch_changes=0;
    x_watch_old_first=x_watch_new_first=x_watch_first_tick=0;
    x_watch_detect_pc=x_watch_prior_pc=x_watch_prior_addr=x_watch_prior_size=0;
    x_watch_last_pc=x_watch_last_addr=x_watch_last_size=x_watch_last_tick=0;
    x_watch_target_hits=x_watch_target_pc=x_watch_target_tick=0;
}
void xbox_watch_watch_start(void) {
    if (x_watch_acquire()) x_watch_pre=x_watch_read();
}
void xbox_watch_watch_after_image(void) {
    if (x_watch_acquire()) x_watch_post=x_watch_last=x_watch_read();
}
void xbox_watch_watch_checked(uint64_t addr, uint64_t size,
                          uint32_t pc, uint32_t tick) {
    uint32_t value;
    if (!x_watch_source) return;
    /* Observe once per ORIGINAL guest-checked accessor call, before its
       caller subsequently reads or writes the returned pointer. */
    value=x_watch_read();
    ++x_watch_polls;
    if (value!=x_watch_last) {
        ++x_watch_changes;
        if (x_watch_changes==1u) {
            x_watch_old_first=x_watch_last;
            x_watch_new_first=value;
            x_watch_first_tick=tick;
            x_watch_detect_pc=pc;
            x_watch_prior_pc=x_watch_last_pc;
            x_watch_prior_addr=x_watch_last_addr;
            x_watch_prior_size=x_watch_last_size;
        }
        x_watch_last=value;
    }
    /* Overlaps with the watched word, including 1- and 2-byte stores.
       Records accessor CALLS, not proof of actual writes. */
    if (size && addr<=X_watch_GUEST_SOURCE+3u &&
        size <= UINT64_MAX-addr && addr+size>X_watch_GUEST_SOURCE) {
        ++x_watch_target_hits;
        x_watch_target_pc=pc;
        x_watch_target_tick=tick;
    }
    x_watch_last_pc=pc;
    x_watch_last_addr=(uint32_t)addr;
    x_watch_last_size=(uint32_t)size;
    x_watch_last_tick=tick;
}
uint32_t xbox_watch_watch_active(void) {return x_watch_source!=0;}
uint32_t xbox_watch_watch_pre_image(void) {return x_watch_pre;}
uint32_t xbox_watch_watch_post_image(void) {return x_watch_post;}
uint32_t xbox_watch_watch_polls(void) {return x_watch_polls;}
uint32_t xbox_watch_watch_changes(void) {return x_watch_changes;}
uint32_t xbox_watch_watch_first_old(void) {return x_watch_old_first;}
uint32_t xbox_watch_watch_first_new(void) {return x_watch_new_first;}
uint32_t xbox_watch_watch_first_tick(void) {return x_watch_first_tick;}
uint32_t xbox_watch_watch_detect_pc(void) {return x_watch_detect_pc;}
uint32_t xbox_watch_watch_prior_pc(void) {return x_watch_prior_pc;}
uint32_t xbox_watch_watch_prior_addr(void) {return x_watch_prior_addr;}
uint32_t xbox_watch_watch_prior_size(void) {return x_watch_prior_size;}
uint32_t xbox_watch_watch_last_word(void) {return x_watch_last;}
uint32_t xbox_watch_watch_last_tick(void) {return x_watch_last_tick;}
uint32_t xbox_watch_watch_target_hits(void) {return x_watch_target_hits;}
uint32_t xbox_watch_watch_target_last_pc(void) {return x_watch_target_pc;}
uint32_t xbox_watch_watch_target_last_tick(void) {return x_watch_target_tick;}
