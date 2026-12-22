#include "native_blocks.h"
/* A dry draw stops before DrawSync. No guest waits, pad polling, dispatch,
 * GPU queue or presentation. Extend #321's RAM, scratch and GTE checkpoint
 * to cover the target native packet arena, including unused packet bytes. */
extern uint64_t timer_stats(void);
extern uint8_t *begin_mid_stats(TourKey_live *camera,unsigned **timing);
void base_end_stats(void){
    cost_stats[0]=(unsigned)(timer_stats()-base_start_stats);
    base_start_stats=0;
}
static void try_mid_stats(w2c_spyro *instance,uint8_t *base){
    TourKey_live pose;
    uint8_t *save=begin_mid_stats(&pose,&cost_stats);
    if(!cost_stats)return;
    if(save){
#ifdef MID_stats_NATIVE
        uint8_t *ram_stats=base+0x80000000u,*pad=base+0x1f800000u;
#else
        (void)base;
        uint8_t *ram_stats=xbox_memory_guest_checked(0x80000000u,0x200000);
        uint8_t *pad=xbox_memory_guest_checked(0x1f800000u,1024);
#endif
        /* FrameDB layout in frame_db.h. Read the same alternating buffer
         * that GamestateDraw is about to select, only from guest RAM. */
        unsigned env=*instance->w2c_GOT0x2Emem_g_FrameDrawEnv0;
        unsigned active=*instance->w2c_GOT0x2Emem_g_pActiveFrameDrawEnv;
        unsigned ptr,arena;
        if(env-0x80000000u>0x200000u-264u || active-0x80000000u>0x200000u-4u)return;
        memcpy(&ptr,ram_stats+(active-0x80000000u),4);
        memcpy(&arena,ram_stats+(env-0x80000000u)+(ptr==env?244u:112u),4);
        if(arena!=0x80200000u && arena!=0x80280000u)return;
#ifdef MID_stats_NATIVE
        uint8_t *prim=base+arena;
#else
        uint8_t *prim=xbox_memory_guest_checked(arena,0x80000);
#endif
        uint32_t data[28],ctrl[32],lzcs;
        uint64_t start=timer_stats();
        copy_audio(save,ram_stats,0x200000);
        copy_audio(save+0x200000,pad,1024);
        copy_audio(save+0x200400,prim,0x80000);
        for(unsigned r=0;r<32;r++){
            ctrl[r]=w2c_spyro_Psyz_GteCtrlRead(instance,r);
            if(r<28)data[r]=w2c_spyro_Psyz_GteDataRead(instance,r);
        }
        lzcs=w2c_spyro_ha_gte_read(instance,30);
        uint64_t saved=timer_stats();
        memcpy(ram_stats+0x76df8,pose.xyz,12);
        for(unsigned i=0;i<3;i++){
            uint16_t angle=(uint16_t)pose.angles[i];
            memcpy(ram_stats+0x76e1c+2*i,&angle,2);
        }
        mid_active_stats=1;
        w2c_spyro_GamestateDraw(instance);
        mid_active_stats=0;
        uint64_t drawn=timer_stats();
        copy_audio(ram_stats,save,0x200000);
        copy_audio(pad,save+0x200000,1024);
        copy_audio(prim,save+0x200400,0x80000);
        for(unsigned r=0;r<32;r++){
            w2c_spyro_Psyz_GteCtrlWrite(instance,r,ctrl[r]);
            if(r<28)w2c_spyro_Psyz_GteDataWrite(instance,r,data[r]);
        }
        w2c_spyro_ha_gte_write(instance,30,lzcs);
        uint64_t finish=timer_stats();
        cost_stats[1]=(unsigned)(saved-start);
        cost_stats[2]=(unsigned)(drawn-saved);
        cost_stats[3]=(unsigned)(finish-drawn);
#ifdef MID_stats_NATIVE
        if(memcmp(ram_stats,save,0x200000) || memcmp(pad,save+0x200000,1024) ||
           memcmp(prim,save+0x200400,0x80000))abort();
#endif
    }
    base_start_stats=timer_stats();
}
