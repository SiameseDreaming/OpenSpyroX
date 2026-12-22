#ifndef OPENSPYROX_XBOX_BRIDGE_BRIDGE_H
#define OPENSPYROX_XBOX_BRIDGE_BRIDGE_H
#include <stdint.h>

typedef struct Xbox_bridge_BridgeStats {
    uint32_t tex_attempts, tex_valid, tex_rejects, tex_last_addr;
    uint32_t packet_attempts, packet_valid, packet_rejects, packet_last_addr;
    uint32_t packet_last_bounded_words;
} Xbox_bridge_BridgeStats;

void xbox_bridge_bridge_reset(void);
/* All pointers are 32-bit wasm guest address/offsets, NOT host pointers.
 * These use the existing checked translator, including segmented wasm stack.
 * This module never aliases unmapped memory or writes guest memory.
 */
int xbox_bridge_read_guest_texmode(uint32_t guest_addr, uint32_t *mode);
int xbox_bridge_capture_guest_packet(uint32_t guest_addr, uint32_t max_words);
Xbox_bridge_BridgeStats xbox_bridge_bridge_snapshot(void);
#endif
