/* Xbox_bridge import bridge: do not use env.memory.data/size here.
 * The Xbox native port provides a segmented wasm guest address space through
 * xbox_memory_guest_valid()/checked(); for example its stack is 0x01800000..01FFFFFF.
 * The guest pointer 0x01FFFFD4 is valid near the top of that stack.
 * All mapped accesses are read-only and fail closed on invalid ranges.
 * Actual GPU primitive execution is STILL unsupported and traps at import.
 */
#include "bridge_bridge.h"
#include <stdint.h>
/* Signatures match memory_memory_adapter.h, compiled in memory_adapter_wrap.c. */
extern int xbox_memory_guest_valid(uint64_t, uint64_t);
extern uint8_t *xbox_memory_guest_checked(uint64_t, uint64_t);
#include "packet_packet.h"
#include <stdint.h>
#include <stddef.h>

/* Xbox_packet's capture module is included once in the imports translation unit.
 * Its static first/last records are visible here solely to restore the
 * original guest address after capturing from a mapped host pointer.
 */
#include "packet_packet.c"

static Xbox_bridge_BridgeStats x_bridge_stats;
void xbox_bridge_bridge_reset(void) {
    Xbox_bridge_BridgeStats empty = {0};
    x_bridge_stats = empty;
}
Xbox_bridge_BridgeStats xbox_bridge_bridge_snapshot(void) { return x_bridge_stats; }

int xbox_bridge_read_guest_texmode(uint32_t guest_addr, uint32_t *mode) {
    const uint8_t *p;
    ++x_bridge_stats.tex_attempts;
    x_bridge_stats.tex_last_addr = guest_addr;
    if (!mode || !xbox_memory_guest_valid((uint64_t)guest_addr, UINT64_C(4))) {
        ++x_bridge_stats.tex_rejects;
        return 0;
    }
    p = xbox_memory_guest_checked((uint64_t)guest_addr, UINT64_C(4));
    if (!p || !xbox_packet_read_texmode(p, UINT64_C(4), 0u, mode)) {
        ++x_bridge_stats.tex_rejects;
        return 0;
    }
    ++x_bridge_stats.tex_valid;
    return 1;
}

int xbox_bridge_capture_guest_packet(uint32_t guest_addr, uint32_t max_words) {
    uint32_t bounded = max_words < XBOX_packet_MAX_PACKET_WORDS
                     ? max_words : XBOX_packet_MAX_PACKET_WORDS;
    uint64_t bytes = (uint64_t)bounded * UINT64_C(4);
    const uint8_t *p = 0;
    int ok;
    ++x_bridge_stats.packet_attempts;
    x_bridge_stats.packet_last_addr = guest_addr;
    x_bridge_stats.packet_last_bounded_words = bounded;
    if (!bounded || !xbox_memory_guest_valid((uint64_t)guest_addr, bytes)) {
        /* Preserve Xbox_packet's record of a rejected/empty packet. */
        (void)xbox_packet_packet_capture(0, 0, guest_addr, max_words);
        ++x_bridge_stats.packet_rejects;
        return 0;
    }
    p = xbox_memory_guest_checked((uint64_t)guest_addr, bytes);
    if (!p) {
        (void)xbox_packet_packet_capture(0, 0, guest_addr, max_words);
        ++x_bridge_stats.packet_rejects;
        return 0;
    }
    /* The original packet scanner accepts a contiguous, already validated
     * HOST span. We present that span at offset zero, then restore the actual
     * guest address in the recorded diagnostic metadata. Never read past it.
     */
    ok = xbox_packet_packet_capture(p, bytes, 0u, max_words);
    x_packet_last.address = guest_addr;
    if (x_packet_calls == 1u) x_packet_first.address = guest_addr;
    if (ok) ++x_bridge_stats.packet_valid;
    else ++x_bridge_stats.packet_rejects;
    return ok;
}
