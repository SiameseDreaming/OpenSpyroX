#ifndef XBOX_capture_DECODE_H
#define XBOX_capture_DECODE_H
#include <stdint.h>
#define X_capture_MAX_VERTICES 98304u
/* Same packed attribute layout as the successfully tested Xbox_display renderer. */
typedef struct X_capture_Vertex {
    float position[3];
    float color[4];
} __attribute__((packed)) X_capture_Vertex;
typedef struct X_capture_DecodeStats {
    uint32_t accepted, emitted, unsupported, invalid, alpha_skipped, overflow;
} X_capture_DecodeStats;
/* Batch-local cache of the two rounded viewport quotients. Initialize
 * to zero. Decoding still validates every rectangle and signed offset. */
typedef struct {uint32_t width,height;float sx,sy;} X_live_Viewport;
uint32_t decode_batch_live(const uint32_t words[32],X_capture_Vertex *output,
                         uint32_t cap,X_capture_DecodeStats *stats,X_live_Viewport *viewport);
/* Pure C, no nxdk/PS1 memory access. Returns 0, 3 or 6 vertices.
 * 'cap' is number of remaining output vertices, never bytes. */
uint32_t xbox_capture_decode_record(const uint32_t words[32],
                              X_capture_Vertex *output, uint32_t cap,
                              X_capture_DecodeStats *stats);
#endif
