#include "imports_profile.h"
static Xbox_imports_OpProfile x_imports_slots[XBOX_imports_PROFILE_BUCKETS];
static uint64_t x_imports_total;
static uint32_t x_imports_calls,x_imports_fails;
static const uint8_t x_imports_opcodes[XBOX_imports_PROFILE_BUCKETS]={0x20u,0x30u,0x38u,0x3cu,0x34u,0x2au,0u};
void xbox_imports_profile_reset(void){
    for(uint32_t i=0;i<XBOX_imports_PROFILE_BUCKETS;i++)x_imports_slots[i]=(Xbox_imports_OpProfile){0};
    x_imports_total=0;x_imports_calls=x_imports_fails=0;
}
uint32_t xbox_imports_profile_bucket(uint32_t opcode){
    for(uint32_t i=0;i<XBOX_imports_PROFILE_BUCKETS-1u;i++)
        if(x_imports_opcodes[i]==opcode)return i;
    return XBOX_imports_PROFILE_BUCKETS-1u;
}
uint32_t xbox_imports_profile_opcode(uint32_t bucket){
    return bucket<XBOX_imports_PROFILE_BUCKETS?x_imports_opcodes[bucket]:0u;
}
void xbox_imports_profile_record(uint32_t opcode,uint64_t elapsed_cycles,uint32_t succeeded){
    uint32_t i=xbox_imports_profile_bucket(opcode);
    Xbox_imports_OpProfile *p=&x_imports_slots[i];
    /* Avoid overflow if a clock anomaly is ever observed; do not wrap totals. */
    if(UINT64_MAX-p->cycles<elapsed_cycles)p->cycles=UINT64_MAX;
    else p->cycles+=elapsed_cycles;
    if(UINT64_MAX-x_imports_total<elapsed_cycles)x_imports_total=UINT64_MAX;
    else x_imports_total+=elapsed_cycles;
    if(elapsed_cycles>p->peak_cycles)p->peak_cycles=elapsed_cycles;
    if(p->calls<UINT32_MAX)p->calls++;
    if(x_imports_calls<UINT32_MAX)x_imports_calls++;
    if(!succeeded){
        if(p->failures<UINT32_MAX)p->failures++;
        if(x_imports_fails<UINT32_MAX)x_imports_fails++;
    }
}
Xbox_imports_OpProfile xbox_imports_profile_get(uint32_t i){
    if(i>=XBOX_imports_PROFILE_BUCKETS)return (Xbox_imports_OpProfile){0};
    return x_imports_slots[i];
}
uint64_t xbox_imports_profile_total_cycles(void){return x_imports_total;}
uint32_t xbox_imports_profile_calls(void){return x_imports_calls;}
uint32_t xbox_imports_profile_total_failures(void){return x_imports_fails;}
uint32_t xbox_imports_profile_pct(uint32_t i){
    if(i>=XBOX_imports_PROFILE_BUCKETS || !x_imports_total)return 0u;
    /* Overflow-safe percentage: division first (sacrifices <1% precision). */
    uint64_t n=x_imports_slots[i].cycles;
    uint64_t percent=(n/x_imports_total)*100u+((n%x_imports_total)*100u)/x_imports_total;
    return percent>100u?100u:(uint32_t)percent;
}
uint32_t xbox_imports_profile_avg_us(uint32_t i){
    if(i>=XBOX_imports_PROFILE_BUCKETS || !x_imports_slots[i].calls)return 0u;
    /* 733.333 cycles per microsecond (estimate). Divide first to avoid overflow. */
    uint64_t cycles=x_imports_slots[i].cycles/x_imports_slots[i].calls;
    uint64_t us=cycles/733u;
    return us>UINT32_MAX?UINT32_MAX:(uint32_t)us;
}
uint32_t xbox_imports_profile_total_ms(void){
    uint64_t ms=x_imports_total/733333u;
    return ms>UINT32_MAX?UINT32_MAX:(uint32_t)ms;
}
