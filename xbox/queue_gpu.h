#ifndef OPENSPYROX_XBOX_QUEUE_GPU_H
#define OPENSPYROX_XBOX_QUEUE_GPU_H
#include <stdint.h>
/* 4,096 packets between Draw_FlushBuffer calls, with a conservative hard
 * lifetime ceiling. This does not change the 900-guest-VBlank guard.
 * Override only in HOST tests, never in Xbox production. */
#ifndef XBOX_queue_BATCH_MAX
#define XBOX_queue_BATCH_MAX 4096u
#endif
#ifndef XBOX_queue_LIFETIME_MAX
#define XBOX_queue_LIFETIME_MAX 250000u
#endif
void xbox_queue_gpu_flush_checkpoint(void);
uint32_t xbox_queue_batch_pending(void);
uint32_t xbox_queue_batch_last(void);
uint32_t xbox_queue_batch_peak(void);
uint32_t xbox_queue_flush_count(void);
#endif
