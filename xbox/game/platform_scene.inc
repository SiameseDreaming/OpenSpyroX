#include "platform_sync.h"
static Sync_live sync_live;
static uint32_t fly_live;
static unsigned scene_live(void){
    if(!title_pad.active || !device_live || audio_live.invalid || !enabled_live)return 0;
    switch(title_word(0x800757d8u)){
    case 13:
        return !title_word(0x80078d78u) && title_word(0x80078d88u)==2?FLY_live:0;
    case 14:return title_word(0x8007566cu)==1?OPEN_live:0;
    case 8:return title_word(0x80077058u)==4?RESCUE_live:0;
    default:return 0;
    }
}
/* Worker only, immediately before the game's update. The game recalculates
 * the next step after every update. No synthetic VSyncs or input polls. */
void x_live_prepare_scene(void){
    extern void forecast_live(void);
    if(enabled_replay)step_replay();else if(campaignState.active){
        extern unsigned runCampaign_campaign(void);
        digital_live(runCampaign_campaign());
    }else if(smoke_run)digital_live(run_run(&route_run,title_word));
    forecast_live();
    unsigned scene=scene_live();
    uint32_t played=__atomic_load_n(&completed_live,__ATOMIC_ACQUIRE);
    fly_live=2;
    if(!scene){sync_live.scene=0;return;}
    if(scene==FLY_live){
        fly_live=advance_scene_live(&sync_live,scene,played,2);
        return;
    }
    uint32_t step=title_word(0x800756ccu);
    if(step<2 || step>4){sync_live.scene=0;return;}
    step=advance_scene_live(&sync_live,scene,played,step);
    memcpy(xbox_memory_guest_checked(0x800756ccu,4),&step,4);
}
uint32_t x_live_title_delta(uint32_t frame){
    /* Keep the native skip, logo and exact looping thresholds intact. */
    if(fly_live==4 && frame<1168 && frame!=298 && frame!=1098)return 4;
    if(sync_live.scene==FLY_live && fly_live==4)sync_live.track[FLY_live].ticks-=2;
    return 2;
}
