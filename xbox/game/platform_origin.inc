#include "platform_swap.h"
X_live_Swap x_live_swap;
static void progressed_live(void);
int x_live_take_pad_update(void){
    if(!x_live_swap.pad_pending)return 0;
    x_live_swap.pad_pending=0;
    ++x_live_swap.pad_updates;
    return 1;
}
void w2c_env_Draw_DisplayArea(struct w2c_env *env,uint32_t x,uint32_t y){
    x_live_set_origin(env,x,y);
    if(x_live_swap_ready(&x_live_swap,title_pad.active,status79.count,status79.flushes,
       xbox_queue_batch_pending(),x,y,xbox_display_mode_rgb24(),status79.bad_pointer || status79.dropped)){
        progressed_live();
        x_live_display_park();
        x_live_swap.pad_pending=1;
    }
}
