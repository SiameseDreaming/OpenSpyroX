#ifndef OPENSPYROX_XBOX_TARGET_TARGET_H
#define OPENSPYROX_XBOX_TARGET_TARGET_H
#include <stdint.h>
/* Read-only tracker for original checked guest accesses intersecting 0x800757B0. */
void xbox_target_target_reset(void);
void xbox_target_target_begin(void);
void xbox_target_target_after_image(void);
void xbox_target_target_checked(uint64_t addr, uint64_t len, uint32_t pc, uint32_t tick);
uint32_t xbox_target_target_active(void);
uint32_t xbox_target_target_before_image(void);
uint32_t xbox_target_target_post_image(void);
uint32_t xbox_target_target_total(void);
uint32_t xbox_target_target_transitions(void);
uint32_t xbox_target_target_pc(uint32_t newest);
uint32_t xbox_target_target_tick(uint32_t newest);
uint32_t xbox_target_target_addr(uint32_t newest);
uint32_t xbox_target_target_len(uint32_t newest);
uint32_t xbox_target_target_pre(uint32_t newest);
uint32_t xbox_target_target_next(uint32_t newest);
uint32_t xbox_target_target_next_pc(uint32_t newest);
uint32_t xbox_target_target_next_tick(uint32_t newest);
uint32_t xbox_target_target_next_seen(uint32_t newest);
uint32_t xbox_target_target_first_old(void);
uint32_t xbox_target_target_first_new(void);
uint32_t xbox_target_target_first_origin_pc(void);
uint32_t xbox_target_target_first_detect_pc(void);
uint32_t xbox_target_target_first_tick(void);
#endif
