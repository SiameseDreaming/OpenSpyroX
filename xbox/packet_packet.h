#ifndef OPENSPYROX_XBOX_PACKET_PACKET_H
#define OPENSPYROX_XBOX_PACKET_PACKET_H
#include <stdint.h>
#include <stddef.h>
#define XBOX_packet_CAPTURE_WORDS 10u
#define XBOX_packet_MAX_PACKET_WORDS 256u
typedef struct Xbox_packet_Packet {
    uint32_t address, max_words, bounded_words, sampled_words;
    uint32_t sample[XBOX_packet_CAPTURE_WORDS];
    uint32_t opcode, family;
    uint32_t valid;
} Xbox_packet_Packet;
void xbox_packet_packet_reset(void);
/* Host memory is wasm linear memory, not a PS1 guest KSEG address.
 * Returns 1 only when the entire upstream-clamped packet span is valid.
 * Inspects only. Never mutates host memory or returns a consumed count.
 */
int xbox_packet_packet_capture(const uint8_t *wasm, uint64_t size,
                          uint32_t address, uint32_t max_words);
Xbox_packet_Packet xbox_packet_packet_first(void);
Xbox_packet_Packet xbox_packet_packet_last(void);
uint32_t xbox_packet_packet_calls(void);
uint32_t xbox_packet_packet_invalid(void);
uint32_t xbox_packet_packet_empty(void);
/* The Draw_SetTexpageMode ABI takes a 32-bit wasm pointer to a 4-byte struct.
 * Return 0 and leave output unchanged when inaccessible.
 */
int xbox_packet_read_texmode(const uint8_t *wasm, uint64_t size,
                        uint32_t pointer, uint32_t *out);
void xbox_packet_texmode_observe(uint32_t pointer, uint32_t mode, int valid);
uint32_t xbox_packet_texmode_pointer(void);
uint32_t xbox_packet_texmode_value(void);
uint32_t xbox_packet_texmode_valid(void);
uint32_t xbox_packet_texmode_calls(void);
#endif
