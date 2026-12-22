#ifndef OPENSPYROX_XBOX_DISPATCH_SOURCE_H
#define OPENSPYROX_XBOX_DISPATCH_SOURCE_H
#include <stdint.h>
/* Bounded, read-only observation of one original PS1 guest RAM word. */
void xbox_dispatch_source_reset(void);
void xbox_dispatch_source_begin(void);
void xbox_dispatch_source_after_image(void);
void xbox_dispatch_source_checked(uint64_t addr,uint64_t len,uint32_t pc,uint32_t tick);
uint32_t xbox_dispatch_source_active(void);
uint32_t xbox_dispatch_source_pre_image(void);
uint32_t xbox_dispatch_source_post_image(void);
uint32_t xbox_dispatch_source_latest(void);
uint32_t xbox_dispatch_source_checks(void);
uint32_t xbox_dispatch_source_overlaps(void);
uint32_t xbox_dispatch_source_changes(void);
uint32_t xbox_dispatch_source_first_seen(void);
uint32_t xbox_dispatch_source_first_old(void);
uint32_t xbox_dispatch_source_first_new(void);
uint32_t xbox_dispatch_source_first_tick(void);
uint32_t xbox_dispatch_source_first_detect_pc(void);
uint32_t xbox_dispatch_source_first_prev_pc(void);
uint32_t xbox_dispatch_source_first_prev_addr(void);
uint32_t xbox_dispatch_source_first_prev_len(void);
uint32_t xbox_dispatch_source_first_overlap(void);
uint32_t xbox_dispatch_source_last_overlap_pc(void);
uint32_t xbox_dispatch_source_last_overlap_addr(void);
uint32_t xbox_dispatch_source_last_overlap_len(void);
uint32_t xbox_dispatch_source_last_overlap_tick(void);
uint32_t xbox_dispatch_source_last_overlap_word(void);
/* First change origin: 1=image application, 2=between checked helper observations. */
uint32_t xbox_dispatch_source_first_origin(void);
#endif
