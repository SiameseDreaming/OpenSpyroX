#pragma once
#include <stdint.h>
/* One worker publishes a compact progress sample. The UI never follows
 * guest pointers or inspects live counters during a missed handoff. */
enum {X_live_RUN=1,X_live_PUSH,X_live_CAPTURE,X_live_DONE,X_live_SYNC,X_live_FULL,X_live_LINE};
extern uint32_t x_live_progress;
static inline void x_live_publish(unsigned phase,unsigned count,unsigned opcode){
    uint32_t word=(phase<<28)|((opcode&255u)<<20)|(count&0xfffffu);
    __atomic_store_n(&x_live_progress,word,__ATOMIC_RELEASE);
}
static inline uint32_t x_live_trace_sample(void){
    return __atomic_load_n(&x_live_progress,__ATOMIC_ACQUIRE);
}
void x_live_note(const char *stage,unsigned a,unsigned b);
