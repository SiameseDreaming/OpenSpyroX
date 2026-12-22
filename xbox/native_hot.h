#pragma once
#include <stdint.h>
#define HOT_live(name) H_live_##name,
enum {
#include "native_ids.inc"
    H_live_MixBlock,H_live_AudioPump,H_live_Count
};
#undef HOT_live
typedef struct {unsigned generation,id; uint64_t start,children;} Scope_live;
extern volatile unsigned profile_live;
void begin_live(Scope_live *s,unsigned id);
void end_live(const Scope_live *s);
static inline void close_scope_live(Scope_live *s){
    if(s->generation)end_live(s);
}
/* cleanup also runs on generated fast returns, without changing wasm
 * prologues, epilogues, expressions or traps. */
#define TIME_live(name) Scope_live timer_live __attribute__((cleanup(close_scope_live)))={0}; \
    if(profile_live)begin_live(&timer_live,H_live_##name)
