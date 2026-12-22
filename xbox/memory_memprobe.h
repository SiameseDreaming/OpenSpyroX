#ifndef XBOX_memory_MEMPROBE_H
#define XBOX_memory_MEMPROBE_H
#include <stdint.h>
void xbox_memory_memprobe_reset(void);
void xbox_memory_record_invalid(uint32_t addr_lo, uint32_t addr_hi,
                           uint32_t len_lo, uint32_t len_hi, uintptr_t callsite);
uint32_t xbox_memory_memprobe_failures(void);
uint32_t xbox_memory_memprobe_addr_lo(void);
uint32_t xbox_memory_memprobe_addr_hi(void);
uint32_t xbox_memory_memprobe_len_lo(void);
uint32_t xbox_memory_memprobe_len_hi(void);
uintptr_t xbox_memory_memprobe_callsite(void);
#endif
