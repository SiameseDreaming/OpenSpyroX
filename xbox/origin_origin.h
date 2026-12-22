#ifndef OPENSPYROX_XBOX_ORIGIN_ORIGIN_H
#define OPENSPYROX_XBOX_ORIGIN_ORIGIN_H
#include <stdint.h>
/* Read-only observation of the original GamestateDraw pointer assignment.
   None of these functions may change the guest value or pointer. */
void xbox_origin_origin_reset(void);
void xbox_origin_origin_checked(uint64_t addr, uint64_t size, uint32_t pc,
                           uint32_t tick, const uint8_t *original_p);
uint32_t xbox_origin_draw_base(void);
uint32_t xbox_origin_source_pc(void);
uint32_t xbox_origin_destination_pc(void);
uint32_t xbox_origin_after_pc(void);
uint32_t xbox_origin_store_pc(void);
uint32_t xbox_origin_source_count(void);
uint32_t xbox_origin_destination_count(void);
uint32_t xbox_origin_completed_count(void);
uint32_t xbox_origin_changed_count(void);
uint32_t xbox_origin_first_captured(void);
uint32_t xbox_origin_source_addr(void);
uint32_t xbox_origin_source_word(void);
uint32_t xbox_origin_source_tick(void);
uint32_t xbox_origin_destination_addr(void);
uint32_t xbox_origin_destination_before(void);
uint32_t xbox_origin_destination_after(void);
uint32_t xbox_origin_destination_tick(void);
uint32_t xbox_origin_first_source_addr(void);
uint32_t xbox_origin_first_source_word(void);
uint32_t xbox_origin_first_destination_before(void);
uint32_t xbox_origin_first_destination_after(void);
uint32_t xbox_origin_first_tick(void);
#endif
