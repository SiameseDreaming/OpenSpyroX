#ifndef OPENSPYROX_XBOX_CONTEXT_CONTEXT_H
#define OPENSPYROX_XBOX_CONTEXT_CONTEXT_H
#include <stdint.h>
/* Read-only evidence from the original checked guest-memory mapping.
 * Snapshot is taken only at the known actor source instruction, and never
 * changes memory, mapping, validators, or guest execution flow. */
void xbox_context_context_reset(void);
void xbox_context_context_observe(uint32_t addr, uint32_t value, uint32_t pc,
                            uint32_t tick);
uint32_t xbox_context_context_seen(void);
uint32_t xbox_context_context_count(void);
uint32_t xbox_context_context_addr(void);
uint32_t xbox_context_context_value(void);
uint32_t xbox_context_context_pc(void);
uint32_t xbox_context_context_tick(void);
uint32_t xbox_context_context_window_ok(void);
uint32_t xbox_context_context_window_word(uint32_t slot);  /* 0..8: -16..+16 */
uint32_t xbox_context_context_lowram_ok(void);
uint32_t xbox_context_context_lowram_word(uint32_t slot);  /* 0..3: +0..+12 */
#endif
