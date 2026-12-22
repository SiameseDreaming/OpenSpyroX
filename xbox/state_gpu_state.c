/* Xbox_state: native guest PS1 draw-setup import ABI. Record raw guest values.
 * This is only DRAW STATE; no rasterizer, VRAM writes, Xbox NV2A geometry,
 * screen output, or silent Draw_PushPrim fallback is implemented.
 * Call signatures match prior ENV_VOID{1,2,4} placeholders.
 */
#include "state_gpu_state.h"
static Xbox_state_GpuState xbox_state_state;
void xbox_state_gpu_reset(void) {
    Xbox_state_GpuState z = {0};
    xbox_state_state = z;
}
Xbox_state_GpuState xbox_state_gpu_snapshot(void) { return xbox_state_state; }

void w2c_env_Draw_SetAreaStart(struct w2c_env *env, uint32_t x, uint32_t y) {
    (void)env;
    xbox_state_state.area_x0 = x;
    xbox_state_state.area_y0 = y;
    ++xbox_state_state.start_calls;
    /* PS1 draw-area coordinates: X=10 bits, Y=9 bits.  Preserve raw values. */
    if (x > 1023u || y > 511u) ++xbox_state_state.bad_area_coords;
}
void w2c_env_Draw_SetAreaEnd(struct w2c_env *env, uint32_t x, uint32_t y) {
    (void)env;
    xbox_state_state.area_x1 = x;
    xbox_state_state.area_y1 = y;
    ++xbox_state_state.end_calls;
    if (x > 1023u || y > 511u) ++xbox_state_state.bad_area_coords;
}
void w2c_env_Draw_SetOffset(struct w2c_env *env, uint32_t x, uint32_t y) {
    (void)env;
    xbox_state_state.offset_x = x;
    xbox_state_state.offset_y = y;
    ++xbox_state_state.offset_calls;
}
void w2c_env_Draw_SetTexpageMode(struct w2c_env *env, uint32_t mode) {
    (void)env;
    xbox_state_state.texpage_mode = mode;
    ++xbox_state_state.texpage_calls;
}
void w2c_env_Draw_SetTextureWindow(struct w2c_env *env,
                                    uint32_t x, uint32_t y,
                                    uint32_t w, uint32_t h) {
    (void)env;
    xbox_state_state.win_x = x;
    xbox_state_state.win_y = y;
    xbox_state_state.win_w = w;
    xbox_state_state.win_h = h;
    ++xbox_state_state.window_calls;
    /* Don't reinterpret units or mask inputs until native PS1 rasterizer exists. */
    if (w > 1024u || h > 512u) ++xbox_state_state.bad_window_dims;
}
