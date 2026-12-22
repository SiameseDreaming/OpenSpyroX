#ifndef XBOX_probe_TRACE_H
#define XBOX_probe_TRACE_H
#include <stdint.h>
#define XBOX_probe_BUCKETS 5u
/* These globals are read by the i386 validator shim, which first preserves
 * EDX, and fast-filters calls outside this precise function range. */
extern volatile uint32_t xbox_probe_actor_start;
extern volatile uint32_t xbox_probe_actor_end;
void xbox_probe_reset(uint32_t actor_start);
void xbox_probe_observe_checked(uint32_t pc, uint32_t addr_lo, uint32_t addr_hi,
                            uint32_t size_lo, uint32_t size_hi, uint32_t success);
void xbox_probe_observe_valid(uint32_t result, uint32_t addr_lo, uint32_t addr_hi,
                          uint32_t size_lo, uint32_t size_hi, uint32_t pc);
uint32_t xbox_probe_actor_helpers(void);
uint32_t xbox_probe_checked_hits(void);
uint32_t xbox_probe_valid_hits(void);
uint32_t xbox_probe_invalid_hits(void);
uint32_t xbox_probe_entry_near_hits(void);
uint32_t xbox_probe_source_hits(void);
uint32_t xbox_probe_field_hits(void);
uint32_t xbox_probe_fail_site_hits(void);
uint32_t xbox_probe_first_pc(void);
uint32_t xbox_probe_last_pc(void);
uint32_t xbox_probe_last_addr(void);
uint32_t xbox_probe_first_tick(void);
uint32_t xbox_probe_last_tick(void);
uint32_t xbox_probe_bucket_checked(uint32_t bucket);
uint32_t xbox_probe_bucket_valid(uint32_t bucket);
uint32_t xbox_probe_bad_checked_hits(void);
#endif
