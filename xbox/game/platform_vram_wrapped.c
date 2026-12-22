/* Keep all guest VRAM reads/writes and import signatures identical to Xbox_burst. */
#define w2c_env_Draw_ClearImage x_wrapped_original_clear_image
#define w2c_env_Draw_LoadImage x_wrapped_original_load_image
#define w2c_env_Draw_StoreImage x_wrapped_original_store_image
#define w2c_env_Draw_MoveImage x_wrapped_original_move_image
#include "platform_vram.c"
#undef w2c_env_Draw_ClearImage
#undef w2c_env_Draw_LoadImage
#undef w2c_env_Draw_StoreImage
#undef w2c_env_Draw_MoveImage
void w2c_env_Draw_ClearImage(struct w2c_env *e,uint32_t rect,uint32_t r,uint32_t g,uint32_t b){
    ++status79.clears;status79.last_clear=status79.count;
    uint64_t t=xbox_timing_read_tsc();x_wrapped_original_clear_image(e,rect,r,g,b);
    xbox_wrapped_profiler_add(X_wrapped_VRAM_TRANSFER,xbox_timing_read_tsc()-t);
}
void w2c_env_Draw_LoadImage(struct w2c_env *e,uint32_t rect,uint32_t src){
    uint64_t t=xbox_timing_read_tsc();x_wrapped_original_load_image(e,rect,src);
    xbox_wrapped_profiler_add(X_wrapped_VRAM_TRANSFER,xbox_timing_read_tsc()-t);
}
void w2c_env_Draw_StoreImage(struct w2c_env *e,uint32_t rect,uint32_t dst){
    uint64_t t=xbox_timing_read_tsc();x_wrapped_original_store_image(e,rect,dst);
    xbox_wrapped_profiler_add(X_wrapped_VRAM_TRANSFER,xbox_timing_read_tsc()-t);
}
void w2c_env_Draw_MoveImage(struct w2c_env *e,uint32_t rect,uint32_t x,uint32_t y){
    uint64_t t=xbox_timing_read_tsc();x_wrapped_original_move_image(e,rect,x,y);
    xbox_wrapped_profiler_add(X_wrapped_VRAM_TRANSFER,xbox_timing_read_tsc()-t);
}
