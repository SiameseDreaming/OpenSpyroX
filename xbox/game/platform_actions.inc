/* Worker drives the game's own digital pad state just before the update.
 * No actor, position, progress or rescue state is written by this test. */
#include "../../build/upstream/include/pad_buttons.h"
enum { MOVE_live=1,FIGHT_live,RESCUE_TEST_live, ACTION_CAP_live=2048 };
unsigned actions_enabled_live,drive_live;
typedef struct {
    uint32_t frame,ms,packets,vertices;
    int32_t xyz[3];
    uint16_t key,buttons,free_pages,dragons;
    uint8_t phase,state,spyro,sub,flame,hit,wide,step;
} ActionRow_live;
static struct {
    unsigned phase,ready,step,prev,pending,ending,entered,frames,wait,done,error,saved;
    unsigned ran,jumped,landed,charged,flame,hit,defeated,rescued,dialogue,flash,returned,settled;
    unsigned dragons,enemy;
    int32_t start_y,jump_z;
    ActionRow_live tag;
} act_live;
static ActionRow_live action_rows_live[ACTION_CAP_live];
static unsigned action_level_live(unsigned phase){
    return phase==MOVE_live?11u:phase==FIGHT_live?41u:10u;
}
static unsigned action_fail_live(unsigned code){
    if(!act_live.error)act_live.error=code;
    drive_live=0;
    return 0;
}
static void digital_live(unsigned keys){
    unsigned press=keys&~act_live.prev,release=act_live.prev&~keys;
    uint32_t ring[12]={2,keys,press,release,0,0x7f7f7f7f,2,keys,0,0,0,0x7f7f7f7f};
    memcpy(xbox_memory_guest_checked(0x800773bcu,sizeof ring),ring,sizeof ring);
    put_live(0x80077378u,press);put_live(0x8007737cu,release);put_live(0x80077380u,keys);
    put_live(0x80077384u,2);put_live(0x80077388u,0);put_live(0x8007738cu,0x7f7f7f7f);
    put_live(0x80077390u,!keys);put_live(0x80077394u,!(keys&PAD_DPAD));
    act_live.prev=keys;
}
static unsigned next_action_live(unsigned phase){
    act_live.phase=phase;
    act_live.step=act_live.prev=act_live.ready=act_live.wait=act_live.ending=0;
    return action_level_live(phase);
}
#include "../routes/route.inc"
static unsigned original_before_tour(void){
    if(benchmarkRoute.selected)return before_route();
    drive_live=0;
    if(tour_enabled_live && !tour_live.done)return tour_before_live();
    spectator_live=0;
    if(detail_run_live==2)return 0;
    if(!actions_enabled_live || act_live.done || act_live.error)return 0;
    if(!act_live.phase){
        if(tour_enabled_live){
            put_live(0x80075814u,0);
            return next_action_live(MOVE_live);
        }
        next_action_live(MOVE_live);
    }
    unsigned phase=act_live.phase,state=title_word(0x800757d8u);
    if(!act_live.ready){
        if(state || (int32_t)title_word(0x80075864u)>=0){
            if(++act_live.wait>1800)return action_fail_live(11);
            return 0;
        }
        act_live.ready=1;
        act_live.dragons=title_word(0x80075750u);
        act_live.start_y=(int32_t)title_word(0x80078a5cu);
        put_live(0x80075ac0u,0x51c0fee0u+phase);
        if(phase==FIGHT_live){
            /* Third actor in the verified Terrace Village bundle, a bolt sentry. */
            unsigned base=title_word(0x80075828u);
            if(base<0x80000000u || base>0x80200000u-3*88 || (base&3))return action_fail_live(12);
            act_live.enemy=base+2*88;
            if((title_word(act_live.enemy+54)&65535)!=467 ||
               (title_word(act_live.enemy+58)&128))return action_fail_live(12);
        }
    }
    if(title_word(0x8007596cu)!=action_level_live(phase) ||
       (state && !(state==8 && phase==RESCUE_TEST_live)) || title_word(0x80075714u))
        return action_fail_live(13);
    if(act_live.ending && !act_live.pending){
        if(phase==MOVE_live && !(act_live.ran && act_live.jumped && act_live.landed && act_live.charged))
            return action_fail_live(14);
        if(phase==FIGHT_live && !(act_live.flame && act_live.hit && act_live.defeated))
            return action_fail_live(15);
        if(phase==RESCUE_TEST_live){
            if(!(act_live.rescued && act_live.dialogue && act_live.flash && act_live.returned))
                return action_fail_live(16);
            act_live.done=1;
            return 0;
        }
        return next_action_live(phase+1);
    }
    if(++act_live.step>1600)return action_fail_live(17);
    unsigned n=act_live.step-1,keys=0;
    if(phase==MOVE_live){
        if(n>=16 && n<=44)keys|=PAD_UP;
        if(n>=32 && n<=48)keys|=PAD_CROSS;
        if(n>=65 && n<=95)keys|=PAD_SQUARE;
    }else if(phase==FIGHT_live){
        if(n>=16 && n<=90)keys|=PAD_UP;
        if(n>=50 && n<=60)keys|=PAD_CIRCLE;
    }else if(!state && !act_live.entered && n>=16 && n<=55)keys=PAD_UP;
    digital_live(keys);
    /* Two simulation ticks per movement step. Let real rescue audio pacing
     * and asset streaming determine how long the dialogue lasts. */
    if(!state){put_live(0x800756ccu,2);drive_live=1;}
    else {act_live.entered=1;drive_live=2;}
    return 0;
}
void action_drawn_live(void){
    if(!drive_live || act_live.error || act_live.ending)return;
    if(act_live.pending){action_fail_live(18);return;}
    unsigned phase=act_live.phase,s=title_word(0x800757d8u),spy=title_word(0x80078ad0u);
    unsigned sub=s==8?title_word(0x80077058u):0,dragons=title_word(0x80075750u);
    unsigned flame=title_word(0x80078760u)&255;
    int32_t xyz[3];
    memcpy(xyz,xbox_memory_guest_checked(0x80078a58u,12),12);
    if(phase==MOVE_live){
        if(spy==2 && (int64_t)xyz[1]-act_live.start_y>512)act_live.ran=1;
        if(spy==5 && !act_live.jumped){act_live.jumped=1;act_live.jump_z=xyz[2];}
        if(act_live.jumped && (int64_t)xyz[2]-act_live.jump_z>700)act_live.jumped=2;
        if(act_live.jumped==2 && !spy)act_live.landed=1;
        if(act_live.landed && spy==11 && (int64_t)xyz[1]-act_live.start_y>5000)act_live.charged=1;
        act_live.ending=act_live.step>=128;
    }else if(phase==FIGHT_live){
        if(flame)act_live.flame=1;
        if(act_live.flame && (title_word(act_live.enemy+58)&128))act_live.hit=1;
        if(act_live.hit && (title_word(act_live.enemy+72)&255)>=0xfdu)act_live.defeated=1;
        act_live.ending=act_live.step>=160;
    }else{
        if(s==8){
            act_live.entered=1;
            if(sub==4)act_live.dialogue=1;
            if(sub==7 && title_word(0x80077074u))act_live.flash=1;
        }else if(!s && act_live.entered){
            act_live.returned=1;
            if(dragons==act_live.dragons+1)act_live.rescued=1;
            act_live.ending=++act_live.settled>=24;
        }else if(!act_live.entered && act_live.step>100){action_fail_live(16);return;}
    }
    if(act_live.step<=16)return;
    act_live.tag=(ActionRow_live){.phase=phase,.key=act_live.step-17,.buttons=act_live.prev,
        .xyz={xyz[0],xyz[1],xyz[2]},.state=s,.spyro=spy,.sub=sub,.flame=flame,
        .hit=phase==FIGHT_live?(act_live.defeated?2:act_live.hit):0,.dragons=dragons,
        .step=title_word(0x800756ccu)};
    act_live.pending=1;
}
static void action_sample_live(const TitleRow *r,unsigned frame){
    if(!act_live.pending || act_live.error)return;
    if(act_live.frames>=ACTION_CAP_live || r->level!=action_level_live(act_live.phase) ||
       r->demo_mode || !r->vertices || r->missing || r->overflow || r->invalid || r->alloc){
        action_fail_live(19);return;
    }
    ActionRow_live *a=action_rows_live+act_live.frames++;
    *a=act_live.tag;
    a->ms=r->ms;a->wide=r->widescreen;a->frame=frame;a->free_pages=r->free_pages;
    a->packets=r->packets;a->vertices=r->vertices;
    act_live.pending=0;
}
#ifndef ACTION_PATH_live
#define ACTION_PATH_live "E:\\OpenSpyro_ACTION.csv"
#endif
static void action_save_live(void){
    if(!actions_enabled_live)return;
    FILE *f=fopen(ACTION_PATH_live,"wb");
    if(!f)return;
    int ok=fputs("phase,level,key,frame,wide,buttons,state,sub,spyro,x,y,z,flame,enemy,dragons,step,wall_ms,packets,vertices,free_pages\n",f)>=0;
    for(unsigned i=0;ok && i<act_live.frames;i++){
        const ActionRow_live *a=action_rows_live+i;
        ok=fprintf(f,"%u,%u,%u,%u,%u,%u,%u,%u,%u,%d,%d,%d,%u,%u,%u,%u,%u,%u,%u,%u\n",
            a->phase,action_level_live(a->phase),a->key,a->frame,a->wide,a->buttons,a->state,a->sub,
            a->spyro,a->xyz[0],a->xyz[1],a->xyz[2],a->flame,a->hit,a->dragons,a->step,
            a->ms,a->packets,a->vertices,a->free_pages)>=0;
    }
    act_live.saved=fclose(f)==0 && ok;
}

#include "../renderer/scan.inc"
