#pragma once
#include <stddef.h>
#include <stdint.h>
typedef struct {
    uint32_t ready,invalid,blocks,cycles,worst,mismatches,max_error,cd_calls,cd_frames,voices,wall_ms;
} X_live_Native;
extern X_live_Native x_live_native;
uint32_t x_live_clock_ms(void);
void x_live_snapshot(uint64_t state,uint64_t regs);
void x_live_compare(const uint8_t *pcm);
void x_live_cd_record(uint32_t addr,uint32_t requested,uint32_t got);
typedef uint32_t (*X_live_Fetch)(uint32_t,uint32_t);
int x_live_mix_live(uint64_t,uint64_t,uint64_t,short *,X_live_Fetch);
extern uint32_t x_live_cd_cycles,x_live_cd_frames,x_live_cd_calls,x_live_cd_error;
extern uint32_t x_live_empty_skips;
