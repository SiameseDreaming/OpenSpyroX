#ifndef OPENSPYROX_XBOX_IMPORTS_PROFILE_H
#define OPENSPYROX_XBOX_IMPORTS_PROFILE_H
#include <stdint.h>
/* Per-opcode TSC accumulator; written on guest worker, read only after yield. */
typedef struct Xbox_imports_OpProfile {
    uint64_t cycles;
    uint64_t peak_cycles;
    uint32_t calls;
    uint32_t failures;
} Xbox_imports_OpProfile;
/* Six GP0 polygon formats + other (unsupported or invalid/zero opcode). */
#define XBOX_imports_PROFILE_BUCKETS 7u
void xbox_imports_profile_reset(void);
void xbox_imports_profile_record(uint32_t opcode, uint64_t elapsed_cycles, uint32_t succeeded);
Xbox_imports_OpProfile xbox_imports_profile_get(uint32_t bucket);
uint32_t xbox_imports_profile_opcode(uint32_t bucket);
uint32_t xbox_imports_profile_bucket(uint32_t opcode);
uint64_t xbox_imports_profile_total_cycles(void);
uint32_t xbox_imports_profile_calls(void);
uint32_t xbox_imports_profile_total_failures(void);
uint32_t xbox_imports_profile_pct(uint32_t bucket);
uint32_t xbox_imports_profile_avg_us(uint32_t bucket);
uint32_t xbox_imports_profile_total_ms(void);
#endif
