#ifndef XBOX_state_GPU_STATE_H
#define XBOX_state_GPU_STATE_H
#include <stdint.h>
struct w2c_env;
typedef struct Xbox_state_GpuState {
    uint32_t start_calls, end_calls, offset_calls, texpage_calls, window_calls;
    uint32_t area_x0, area_y0, area_x1, area_y1;
    uint32_t offset_x, offset_y;
    uint32_t texpage_mode;
    uint32_t win_x, win_y, win_w, win_h;
    uint32_t bad_area_coords, bad_window_dims;
} Xbox_state_GpuState;
void xbox_state_gpu_reset(void);
Xbox_state_GpuState xbox_state_gpu_snapshot(void);
void w2c_env_Draw_SetAreaStart(struct w2c_env *, uint32_t, uint32_t);
void w2c_env_Draw_SetAreaEnd(struct w2c_env *, uint32_t, uint32_t);
void w2c_env_Draw_SetOffset(struct w2c_env *, uint32_t, uint32_t);
void w2c_env_Draw_SetTexpageMode(struct w2c_env *, uint32_t);
void w2c_env_Draw_SetTextureWindow(struct w2c_env *, uint32_t, uint32_t, uint32_t, uint32_t);
#endif
