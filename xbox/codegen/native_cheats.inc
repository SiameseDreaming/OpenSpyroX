/* Compiled into the checked translation. Only the original pause update and
 * draw call these helpers. The host can dismiss the page at a parked yield. */
#include "../upstream/open-spyro/include/pad_buttons.h"
extern unsigned cheat_open_live;
static unsigned cheat_row216,confirm216,yes216,applied216;
static const char *const choices216[]={"99 LIVES","OPEN WORLDS","CREDITS","HEAL SPARX","SUPERFLAME"};
static const char *const switches216[][2]={
    {"LIFE LOCK OFF","LIFE LOCK ON"},{"GUARD OFF","GUARD ON"},
    {"TIME LOCK OFF","TIME LOCK ON"}
};
enum {LIFE216=1,GUARD216=2,TIME_LOCK216=4};
static unsigned enabled_live;
enum { NORMAL216,UNLIMITED216,OFF216 };
static const char *const durations216[]={"NORMAL","UNLIMITED","OFF"};
static unsigned unlimited216;
extern unsigned flame_ready_live;
#define MEM216 (instance->w2c_env_memory)
#define READ216(op,a) op(MEM216->data,MEM216->size,MEM216,(u64)(a))
#define WRITE216(op,a,v) op(MEM216->data,MEM216->size,MEM216,(u64)(a),(v))
#define GOT216(name) (*instance->w2c_GOT0x2Emem_##name)
#define WORD216(name) READ216(i32_load_default32,GOT216(name))

/* Local to the running XBE. No writes to the save buffer or the shared
 * debug flag. Demo playback always retains the guest's own behaviour. */
static int active_cheat216(w2c_spyro *instance,unsigned bit){
    return (enabled_live&bit) && !WORD216(g_nDemoMode);
}
/* The game copies the descriptors from each new level. Leave genuine
 * Superflame levels alone. Use the normal ribbon if pack validation failed. */
static void prepare_flame216(w2c_spyro *instance){
    u64 base=GOT216(g_anSpyroFlameRibbonTexWords);
    if(READ216(i32_load_default32,base+8) || READ216(i32_load_default32,base+12))return;
    u32 cl=flame_ready_live?0xc03b0000u:READ216(i32_load_default32,base);
    u32 tp=flame_ready_live?0x002d001fu:READ216(i32_load_default32,base+4);
    WRITE216(i32_store_default32,base+8,cl);
    WRITE216(i32_store_default32,base+12,tp);
}
static void set_flame216(w2c_spyro *instance,unsigned choice){
    unlimited216=choice==UNLIMITED216;
    u32 timer=WORD216(g_nSpyroSuperflameTimer);
    if(choice==OFF216){
        if(timer && timer<=900u){
            WRITE216(i32_store_default32,GOT216(g_nSpyroSuperflameTimer),0u);
            WRITE216(i32_store8_default32,(u64)GOT216(g_abSpyroTintRgba)+3,0u);
        }
        return;
    }
    prepare_flame216(instance);
    if(timer<900u)WRITE216(i32_store_default32,GOT216(g_nSpyroSuperflameTimer),900u);
}
/* Top up before the expiry warning, preserving the sine phase. Resetting
 * the timer every tick would freeze the original Superflame animation. */
static void renew_flame216(w2c_spyro *instance){
    if(!unlimited216 || WORD216(g_nGamestate)!=0 || WORD216(g_nDemoMode) ||
       WORD216(g_nFlightLevelActive))return;
    u32 timer=WORD216(g_nSpyroSuperflameTimer);
    if(timer<=388u){
        prepare_flame216(instance);
        WRITE216(i32_store_default32,GOT216(g_nSpyroSuperflameTimer),timer?timer+512u:900u);
    }
}
static void sound216(w2c_spyro *instance,u32 offset){
    u32 bank=WORD216(g_pLevelSampleBankHeader);
    if(bank)w2c_spyro_PlaySoundEffect(instance,READ216(i32_load8_u_default32,(u64)bank+offset),0,16,0);
}

/* The original matcher inlines the effects. Insert its checked switch here,
 * keeping the inventory button history independent of this page. */
static void effect216(w2c_spyro *instance,u32 var_l6){
    uint8_t *const wasm_rt_local_memory_base=MEM216->data;
    uint64_t wasm_rt_local_memory_size=MEM216->size;
    u32 var_i0,var_i1,var_i2,var_i3,var_l2;
    u64 var_j1;
    (void)wasm_rt_local_memory_base;(void)wasm_rt_local_memory_size;
    /* EFFECT_SWITCH */
    if(var_l6==4u){
        /* Avoid rolling through 94 individual lives. Preserve the slide in/out
         * position, only finish a digit rotation if the counter is shown. */
        WRITE216(i32_store_default32,GOT216(g_nHudLivesCachedCount),99u);
        if(READ216(i32_load8_u_default32,(u64)GOT216(g_abHudCounterDisplayState)+2u)==2u){
            WRITE216(i32_store8_default32,GOT216(g_bHudLivesRollPhase),0u);
            w2c_spyro_CommitHudCounterAnimState(instance,8u,2u,0u);
        }
        w2c_spyro_SetHudCounterDigits(instance,8u,2u,99u,1u);
        sound216(instance,0);
    }
}
static int cheats_update216(w2c_spyro *instance,u32 edge){
    const u32 chord=PAD_L2|PAD_R2|PAD_SQUARE;
    if(!cheat_open_live){
        /* PollPad complements a 16-bit report in a 32-bit word. The unused
         * high half reads as 0xffff on the console's digital pad path. */
        if(!(edge&PAD_SQUARE) || (WORD216(g_dwPadHeld)&0xffffu)!=chord ||
           WORD216(g_nPauseMenuSubstate) || WORD216(g_nDemoMode) ||
           WORD216(g_nFlightLevelActive) || WORD216(g_nGamestate)!=2u)return 0;
        cheat_open_live=1;
        cheat_row216=confirm216=yes216=applied216=0;
        sound216(instance,0x2c);
        return 1;
    }
    if(edge&(PAD_CIRCLE|PAD_TRIANGLE|PAD_START)){
        if(confirm216 || applied216)confirm216=applied216=0;
        else cheat_open_live=0;
    }else if(applied216){
        if(!(edge&PAD_CROSS))return 1;
        applied216=0;
    }else if(edge&(PAD_UP|PAD_DOWN|PAD_LEFT|PAD_RIGHT)){
        if(confirm216 && cheat_row216==7)
            yes216=(yes216+((edge&(PAD_UP|PAD_LEFT))?2u:1u))%3u;
        else if(confirm216)yes216^=1;
        else if(edge&(PAD_UP|PAD_DOWN))
            cheat_row216=(cheat_row216&4u)|((cheat_row216+(edge&PAD_UP?3:1))&3u);
        else cheat_row216^=4u;
        sound216(instance,0x2d);
        return 1;
    }else if(edge&PAD_CROSS){
        if(cheat_row216>=4 && cheat_row216<7)enabled_live^=1u<<(cheat_row216-4);
        else if(!confirm216){confirm216=1;yes216=cheat_row216==7 && unlimited216;}
        else if(cheat_row216!=7 && !yes216)confirm216=0;
        else if((s32)WORD216(g_nCdStreamState)<0){
            confirm216=0;
            if(cheat_row216==2)cheat_open_live=0;
            else applied216=1;
            if(cheat_row216<3)effect216(instance,4u-cheat_row216);
            else{
                if(cheat_row216==3)WRITE216(i32_store_default32,GOT216(g_nSparxHealth),3u);
                else set_flame216(instance,yes216);
                sound216(instance,0x2e);
            }
            return 1;
        }else return 1;
    }else return 1;
    sound216(instance,0x2e);
    return 1;
}

/* Reuse PauseMenu_Draw's position, font attributes and 16-byte label slot.
 * Text builders copy glyphs immediately. Only wobble records they emitted. */
static void label216(w2c_spyro *instance,u32 frame,const char *text,u32 center,u32 y,int selected){
    u64 buf=(u64)frame+208u,pos=(u64)frame+164u,attr=(u64)frame+176u;
    u32 advance=0,last=0,large=1,n=0;
    while(n<15u && text[n]){
        unsigned c=(unsigned char)text[n];
        WRITE216(i32_store8_default32,buf+n,c);
        if(c==' '){advance+=12;large=1;}
        else{
            last=advance;
            advance+=large||c=='?'||c=='!'?18:16;
            large=c>='0' && c<='9';
        }
        ++n;
    }
    WRITE216(i32_store8_default32,buf+n,0);
    WRITE216(i32_store_default32,pos,y==82u?186u:center-last/2);
    WRITE216(i32_store_default32,pos+4u,y);
    WRITE216(i32_store_default32,pos+8u,y==82u?3072u:4352u);
    if(y==82u){
        w2c_spyro_BuildTextSpriteChain(instance,(u32)buf,(u32)pos,28u,11u);
        return;
    }
    WRITE216(i32_store_default32,attr,16u);
    WRITE216(i32_store_default32,attr+4u,1u);
    WRITE216(i32_store_default32,attr+8u,5120u);
    u32 before=WORD216(g_pSpriteRecordWriteCursor);
    w2c_spyro_BuildTextSprites(instance,(u32)buf,(u32)pos,(u32)attr,18u,11u);
    if(!selected)return;
    u32 after=WORD216(g_pSpriteRecordWriteCursor);
    if(after>=before || before-after>n*88u || (before-after)%88u)return;
    u32 phase=WORD216(g_nMenuDrawFrames)*8u;
    for(u32 p=after;p<before;p+=88u,phase+=12u){
        u64 sample=(u64)GOT216(g_anCosineLut)+2u*(phase&255u);
        s32 value=(s16)READ216(i32_load16_s_default32,sample);
        WRITE216(i32_store8_default32,(u64)p+70u,(value*3)>>9);
    }
}
static void cheats_draw216(w2c_spyro *instance,u32 frame){
    label216(instance,frame,"CHEATS",256,82,0);
    if(!confirm216 && !applied216){
        for(unsigned i=0;i<4;i++){
            label216(instance,frame,choices216[i],144,110+18*i,i==cheat_row216);
            const char *right=i==3?choices216[4]:switches216[i][(enabled_live>>i)&1];
            label216(instance,frame,right,368,110+18*i,i+4==cheat_row216);
        }
    }else{
        label216(instance,frame,choices216[cheat_row216==7?4:cheat_row216],256,110,0);
        if(applied216){
            label216(instance,frame,cheat_row216==7?durations216[yes216]:"APPLIED",256,128,0);
            label216(instance,frame,"OK",256,155,1);
        }else if((s32)WORD216(g_nCdStreamState)>=0){
            label216(instance,frame,"PLEASE WAIT",256,137,0);
        }else if(cheat_row216==7){
            for(unsigned i=0;i<3;i++)
                label216(instance,frame,durations216[i],256,128+i*18,i==yes216);
        }else{
            label216(instance,frame,cheat_row216==2?"PLAY NOW?":"APPLY?",256,128,0);
            label216(instance,frame,"NO",256,146,!yes216);
            label216(instance,frame,"YES",256,164,yes216);
        }
    }
}
#undef WORD216
#undef GOT216
#undef WRITE216
#undef READ216
#undef MEM216
