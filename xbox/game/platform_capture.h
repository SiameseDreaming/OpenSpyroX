#ifndef XBOX_capture_CAPTURE_H
#define XBOX_capture_CAPTURE_H
#include <stdint.h>
#include "state_gpu_state.h"
#define X_capture_MAX_RECORDS 16384u
#define X_live_LIMIT 65536u
typedef struct {uint32_t packets,flushes,clears,vblanks,bytes,last_clear;} X_live_Burst;
extern X_live_Burst x_live_peak;
void x_live_peak_check(void);
void x_live_spill_enable(unsigned);
void x_live_view(unsigned);
#define X_capture_WORDS 32u
typedef struct X_capture_CaptureStatus {
    uint32_t count,dropped,bad_pointer,vblanks,flushes,full,spill_bytes,clears,last_clear,blend_packets;
} X_capture_CaptureStatus;
/* Read-only UI view. Valid only while parked, until next lookup or reset. */
const uint32_t *x_live_record(uint32_t index);
/* A resident slice is immutable for this one parked batch. Spill
 * decoding reuses scratch memory and cannot be borrowed as a slice. */
typedef const uint32_t (*RecordSpan_resident)[X_capture_WORDS];
RecordSpan_resident resident_resident(uint32_t n);
void xbox_capture_capture_reset(void); /* UI thread, only while game worker PARKED */
void xbox_capture_capture_vblank(void); /* guest worker only */
void xbox_capture_capture_flush(void); /* guest worker only */
uint32_t x_live_push_checked(uint32_t,uint32_t,uint32_t [12],Xbox_state_GpuState *);
uint32_t x_live_push(uint32_t,uint32_t,uint32_t [12]);
void x_live_capture_snapshot(uint32_t,uint32_t,const Xbox_state_GpuState *,uint32_t,uint32_t,uint32_t,const uint32_t *);
void xbox_capture_capture_accepted(uint32_t guest_addr,uint32_t word_count,
                            const Xbox_state_GpuState *state,
                            uint32_t mask_set,uint32_t mask_check,
                            uint32_t blend_mode); /* guest worker only */
X_capture_CaptureStatus xbox_capture_capture_status(void); /* UI thread only while parked */
int xbox_capture_capture_record(uint32_t index,uint32_t out[X_capture_WORDS]);
#endif
