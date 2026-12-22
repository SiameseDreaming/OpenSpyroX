#pragma once
#include "../../build/upstream/include/save_menu.h"
#include "../../build/upstream/include/gamestate.h"
#include "../../build/upstream/include/pad_buttons.h"
#include "../../build/upstream/include/spyro_state.h"

/* Called only after Quick Start accepts an edge. RT+B is the scene tour. */
static inline int selectRoute_run(unsigned keys,int connected,int sceneTrigger){
    return connected && !sceneTrigger && keys==(PAD_L1|PAD_CIRCLE);
}

/* One decision per GamestateUpdate, shared by the host and opt-in Xbox run.
 * Read-only SCUS-94228 state. The caller injects only digital pad input. */
static const unsigned path_run[]={
    GS_TITLE,GS_CUTSCENE,GS_TITLE,GS_GAMEPLAY,GS_DRAGON_RESCUE,GS_GAMEPLAY,
    GS_PAUSE_MENU,GS_INVENTORY,GS_GAMEPLAY,GS_PAUSE_MENU,GS_INVENTORY,
    GS_PAUSE_MENU,GS_GAMEPLAY,
    GS_SAVE_MENU,GS_DRAGON_RESCUE,GS_GAMEPLAY,GS_SAVE_MENU,GS_GAMEPLAY
};
enum { STEPS_run=sizeof path_run/sizeof path_run[0] };
typedef struct {
    unsigned extended,tick,step,age,firstY,firstCamera,charged,done,error;
    unsigned entered[STEPS_run-1];
} Route_run;
static unsigned run_run(Route_run *r,unsigned (*word)(unsigned)){
    unsigned state=word(0x800757d8), y=word(0x80078a5c), camera=word(0x80076dfc);
    if(r->done || r->error)return 0;
    if(++r->tick>6000){r->error=1;return 0;}
    if(state!=path_run[r->step]){
        if((!r->extended && r->step==12) || r->step+1>=STEPS_run || state!=path_run[r->step+1]){
            r->error=2;return 0;
        }
        r->entered[r->step++]=r->tick;
        r->age=0;
    }
    unsigned t=++r->age;
    if(word(0x80075714)){r->error=3;return 0;}
    if(r->step>=3 && word(0x8007596c)!=10){r->error=4;return 0;}
    if(r->step>=5 && word(0x80075750)!=1){r->error=5;return 0;}
    switch(r->step){
    case 0: return t%22 ? 0 : word(0x80078d78) ? PAD_CROSS : PAD_START;
    case 3: return t>=35 && t<=85 ? PAD_UP : 0;
    case 5: case 8: return t==60 ? PAD_START : 0;
    case 6: case 9: return t==16 ? PAD_SELECT : 0;
    case 7: return t==20 ? PAD_SELECT : 0;
    case 10: return t==20 ? PAD_TRIANGLE : 0;
    case 11: return t==16 ? PAD_START : 0;
    case 12:
        if(t==15){r->firstY=y;r->firstCamera=camera;}
        if(t>=15 && t<40){
            if(word(0x80078ad0)==SPYRO_ST_CHARGE)r->charged++;
            return PAD_SQUARE;
        }
        if(t==60){
            if(!r->charged || y==r->firstY || camera==r->firstCamera)r->error=6;
            else if(word(0x800758b4)!=10 || (int)word(0x80075864)>=0 || word(0x80075918))r->error=7;
            else if(!r->extended)r->done=1;
        }
#include "../startup/replay.inc"
    }
    return 0;
}
