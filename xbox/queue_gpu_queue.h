#ifndef OPENSPYROX_XBOX_QUEUE_GPU_QUEUE_H
#define OPENSPYROX_XBOX_QUEUE_GPU_QUEUE_H
#include <stdint.h>

/* Lifecycle for an EMPTY primitive queue only. Draw_PushPrim stays a trap.
 * VRAM image transfers in Xbox_vram execute immediately in CPU VRAM.
 * This is not an NV2A command submitter or renderer. */
void xbox_queue_queue_reset(void);
uint32_t xbox_queue_flush_calls(void);
uint32_t xbox_queue_reset_calls(void);
uint32_t xbox_queue_sync_calls(void);
uint32_t xbox_queue_last_flush_vram_ops(void);
uint32_t xbox_queue_last_flush_new_ops(void);
uint32_t xbox_queue_last_flush_sample(void);
#endif
