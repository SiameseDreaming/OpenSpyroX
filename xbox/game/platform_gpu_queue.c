/* Xbox_queue: immediate CPU raster completion at Draw_PushPrim and buffer flush.
 * Real Draw_ClearImage/LoadImage/StoreImage/MoveImage have already modified
 * the CPU-side 1 MiB VRAM buffer at the time these calls occur.
 * F3/G3/G4/GT4/GT3/F4alpha polygons are drawn synchronously into shared Xbox_vram VRAM; other opcodes trap. Do NOT treat this as a functional frame renderer or GPU fence.
 */
#include "queue_gpu_queue.h"
#include "platform_capture.h"
#include "write_gpu.h"
#include "../queue_gpu.h"
#include "vram_vram.h"
#include <stdint.h>
struct w2c_env;

static uint32_t gpu15_flushed, gpu15_reset, gpu15_synced;
static uint32_t gpu15_prev_ops, gpu15_at_flush, gpu15_new_ops, gpu15_sample;

static uint32_t gpu15_vram_ops(void) {
    return xbox_vram_clear_calls() + xbox_vram_load_calls() +
           xbox_vram_store_calls() + xbox_vram_move_calls() + xbox_write_gpu_accepted();
}
void xbox_queue_queue_reset(void) {
    gpu15_flushed = gpu15_reset = gpu15_synced = 0;
    gpu15_prev_ops = gpu15_at_flush = gpu15_new_ops = gpu15_sample = 0;
}
uint32_t xbox_queue_flush_calls(void) { return gpu15_flushed; }
uint32_t xbox_queue_reset_calls(void) { return gpu15_reset; }
uint32_t xbox_queue_sync_calls(void) { return gpu15_synced; }
uint32_t xbox_queue_last_flush_vram_ops(void) { return gpu15_at_flush; }
uint32_t xbox_queue_last_flush_new_ops(void) { return gpu15_new_ops; }
uint32_t xbox_queue_last_flush_sample(void) { return gpu15_sample; }

void w2c_env_Draw_ResetBuffer(struct w2c_env *e) {
    (void)e;
    /* All supported G3 triangles completed on import; do not clear VRAM. */
    ++gpu15_reset;
}
void w2c_env_Draw_FlushBuffer(struct w2c_env *e) {
    uint32_t now;
    (void)e;
    /* All image transfers and supported GP0 20/30/38/3C/34/2A triangles finish immediately
     * on the guest worker before returning; no NV2A primitive work queued. */
    now = gpu15_vram_ops();
    gpu15_at_flush = now;
    gpu15_new_ops = now - gpu15_prev_ops;
    gpu15_prev_ops = now;
    Xbox_write_GpuStats p=xbox_write_gpu_snapshot();
    /* The old diagnostic sample is not consumed by gameplay. Do not
     * force every outstanding draw just to update a debug page. */
    gpu15_sample = x_live.pending ? 0u : p.wrote_pixels ? xbox_vram_pixel(p.last_x,p.last_y) :
                   xbox_vram_pixel(xbox_vram_last_x(), xbox_vram_last_y());
    xbox_queue_gpu_flush_checkpoint();
    xbox_capture_capture_flush();
    ++gpu15_flushed;
}
uint32_t w2c_env_Draw_ExequeSync(struct w2c_env *e) {
    (void)e;
    /* CPU GP0 20/30/38/3C/34/2A rasterization is synchronous; zero means no pending GPU work.
     * This is NOT a PS1-complete GPU fence or NV2A backend. */
    ++gpu15_synced;
    return 0;
}
