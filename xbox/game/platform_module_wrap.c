#include "../native_hot.h"
#include "../runtime_module.c"
#include "../boot_boot.c"

#include "platform_native.h"
extern uint32_t x_live_guest_cd(w2c_spyro *,uint32_t,uint32_t);
static uint32_t fetch_cd_live(uint32_t addr,uint32_t n){
    return x_live_guest_cd(&instance,addr,n);
}
int x_live_game_mix(short *pcm){
    TIME_live(MixBlock);
    if(!instance.w2c_env_0x5F_memory_base)return 0;
    return x_live_mix_live((uint64_t)*instance.w2c_env_0x5F_memory_base+167672u,
        instance.w2c_GOT0x2Edata0x2Einternal0x2E_spu_RXX,
        instance.w2c_GOT0x2Edata0x2Einternal0x2Enative_spu_fresh_keys,pcm,fetch_cd_live);
}

#include "../campaign/campaign.h"
unsigned runCampaign_campaign(void){return tickCampaign_campaign(&instance);}
