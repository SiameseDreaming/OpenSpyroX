#ifndef OPENSPYROX_XBOX_DEBUG_TRACE_H
#define OPENSPYROX_XBOX_DEBUG_TRACE_H
#include <stdint.h>
void xbox_debug_trace_reset(void);
uint32_t xbox_debug_invalid_count(void);
uint32_t xbox_debug_checked_count(void);
uint32_t xbox_debug_bad_addr(void);
uint32_t xbox_debug_bad_len(void);
uint32_t xbox_debug_bad_caller(void);
uint32_t xbox_debug_last_checked_addr(void);
uint32_t xbox_debug_last_checked_len(void);
#endif
