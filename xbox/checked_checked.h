#ifndef XBOX_checked_CHECKED_H
#define XBOX_checked_CHECKED_H
#include <stdint.h>
#define XBOX_checked_SLOTS 6u
void xbox_checked_reset(void);
uint32_t xbox_checked_count(void);
uint32_t xbox_checked_matches(void);
uint32_t xbox_checked_match_source(void);
uint32_t xbox_checked_match_return_pc(void);
uint32_t xbox_checked_sample_address(uint32_t newest_index);
uint32_t xbox_checked_sample_word(uint32_t newest_index);
uint32_t xbox_checked_sample_pc(uint32_t newest_index);
uint32_t xbox_checked_canonical_valid(void);
#endif
