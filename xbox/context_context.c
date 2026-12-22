#include "context_context.h"
#include <stdint.h>

extern uint32_t __real_xbox_memory_guest_valid(uint64_t addr, uint64_t len);
extern uint8_t *__real_xbox_memory_guest_checked(uint64_t addr, uint64_t len);

static volatile uint32_t seen, samples, source_addr, source_value;
static volatile uint32_t source_pc, source_tick, window_ok, lowram_ok;
static volatile uint32_t window_words[9], lowram_words[4];

static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

void xbox_context_context_reset(void) {
    uint32_t i;
    seen = samples = source_addr = source_value = 0;
    source_pc = source_tick = window_ok = lowram_ok = 0;
    for (i=0; i<9; ++i) window_words[i]=0;
    for (i=0; i<4; ++i) lowram_words[i]=0;
}

void xbox_context_context_observe(uint32_t addr, uint32_t value, uint32_t pc,
                            uint32_t tick) {
    uint32_t i;
    uint8_t *p;
    /* Source sampling is invoked only from the exact verified callsite.
       No extra checks/reads unless this is the observed actor field. */
    if (addr != 0x800757B0u) return;
    ++samples;
    if (seen) return;  /* One immutable snapshot per guest run. */
    seen=1;
    source_addr=addr;
    source_value=value;
    source_pc=pc;
    source_tick=tick;
    /* This fixed, interior RAM address has 16 bytes clear on either side.
       Still ask the ORIGINAL validator for the entire byte span first. */
    if (__real_xbox_memory_guest_valid(UINT64_C(0x800757A0),36u)) {
        p=__real_xbox_memory_guest_checked(UINT64_C(0x800757A0),36u);
        if (p) {
            for (i=0; i<9; ++i) window_words[i]=le32(p+4*i);
            window_ok=1;
        }
    }
    /* A valid canonical address is not evidence mirroring is intended.
       These are four words of normal first-window RAM, not an alias. */
    if (__real_xbox_memory_guest_valid(UINT64_C(0x80000000),16u)) {
        p=__real_xbox_memory_guest_checked(UINT64_C(0x80000000),16u);
        if (p) {
            for (i=0; i<4; ++i) lowram_words[i]=le32(p+4*i);
            lowram_ok=1;
        }
    }
}
uint32_t xbox_context_context_seen(void) { return seen; }
uint32_t xbox_context_context_count(void) { return samples; }
uint32_t xbox_context_context_addr(void) { return source_addr; }
uint32_t xbox_context_context_value(void) { return source_value; }
uint32_t xbox_context_context_pc(void) { return source_pc; }
uint32_t xbox_context_context_tick(void) { return source_tick; }
uint32_t xbox_context_context_window_ok(void) { return window_ok; }
uint32_t xbox_context_context_window_word(uint32_t slot) {
    return slot < 9u && window_ok ? window_words[slot] : 0u;
}
uint32_t xbox_context_context_lowram_ok(void) { return lowram_ok; }
uint32_t xbox_context_context_lowram_word(uint32_t slot) {
    return slot < 4u && lowram_ok ? lowram_words[slot] : 0u;
}
