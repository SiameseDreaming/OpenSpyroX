#ifndef XBOX_watch_WATCH_H
#define XBOX_watch_WATCH_H
#include <stdint.h>

/* Read-only watch of one guest RAM word, with a before/after-image baseline.
 * Changes are noticed at the NEXT checked-memory helper, not necessarily
 * at the instruction that performs the write. No claims of writer identity. */
void xbox_watch_watch_reset(void);
void xbox_watch_watch_start(void);
void xbox_watch_watch_after_image(void);
void xbox_watch_watch_checked(uint64_t addr, uint64_t size,
                          uint32_t pc, uint32_t tick);
uint32_t xbox_watch_watch_active(void);
uint32_t xbox_watch_watch_pre_image(void);
uint32_t xbox_watch_watch_post_image(void);
uint32_t xbox_watch_watch_polls(void);
uint32_t xbox_watch_watch_changes(void);
uint32_t xbox_watch_watch_first_old(void);
uint32_t xbox_watch_watch_first_new(void);
uint32_t xbox_watch_watch_first_tick(void);
uint32_t xbox_watch_watch_detect_pc(void);
uint32_t xbox_watch_watch_prior_pc(void);
uint32_t xbox_watch_watch_prior_addr(void);
uint32_t xbox_watch_watch_prior_size(void);
uint32_t xbox_watch_watch_last_word(void);
uint32_t xbox_watch_watch_last_tick(void);
uint32_t xbox_watch_watch_target_hits(void);
uint32_t xbox_watch_watch_target_last_pc(void);
uint32_t xbox_watch_watch_target_last_tick(void);
#endif
