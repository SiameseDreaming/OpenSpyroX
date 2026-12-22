/* Run the input-only route first, then exercise the real damage handler and
 * life cycle before allowing the assisted world driver to take over. */
#define tickCampaign_campaign worlds_check
#include "worlds.inc"
#undef tickCampaign_campaign
#include "route.h"
extern unsigned damage_start(void *,unsigned);
static Route_run route_check={.extended=1};
unsigned pickup_qa;
unsigned hits_check,respawns_check,gameover_check,ready_check;
unsigned routeStep_check(void){return route_check.step;}
unsigned routeError_check(void){return route_check.error;}
unsigned tickCampaign_campaign(void *vm){
    static unsigned previous=~0u,time,anchor,y,cam,start;
    if(!C.active || C.error || C.done)return 0;
    CHECK(!save_enabled_live);
    if(C.late || ready_check)return worlds_check(vm);
    unsigned s=C.state=get(0x800757d8);
    C.level=get(0x8007596c);
    ++C.ticks;
    CHECK(C.ticks<=12000);
    if(!route_check.done){
        unsigned key=run_run(&route_check,get);
        CHECK(!route_check.error);
        if(route_check.done){
            CHECK(route_check.step==STEPS_run-1 && route_check.charged);
            CHECK(profile_qa(vm,get(0x800785f0),0));
            anchor=get(0x800778dc);
            start=C.ticks;
        }
        return key;
    }
    CHECK(C.ticks-start<=6000);
    if(s!=previous){time=0;previous=s;}
    ++time;
    if(s==GS_RESPAWN){
        if(time==1)++respawns_check;
        CHECK(!gameover_check && respawns_check<=4 && hits_check==4*respawns_check);
        CHECK(get(0x8007582c)==4-respawns_check);
        return time==4?PAD_START:0;
    }
    if(s==GS_GAME_OVER){
        if(time==1){
            CHECK(!gameover_check && hits_check==20 && respawns_check==4 && !get(0x8007582c));
            gameover_check=1;
        }
        if(time==32)CHECK(get(0x8007582c)==4 && !get(0x80077888));
        return time==4 || time>=400?PAD_START:0;
    }
    if(s!=GS_GAMEPLAY)return 0;
    if(time==55){
        CHECK(get(0x80075750)==1 && get(0x8007582c)==(gameover_check?4:4-respawns_check));
        CHECK(C.level==10 && get(0x800758b4)==10 && !get(0x80075918));
        CHECK((int)get(0x80075864)<0 && !get(0x80075714) && get(0x80078bbc)==3);
        y=get(0x80078a5c);cam=get(0x80076dfc);
        if(gameover_check)CHECK(!get(0x80077888));
        else if(respawns_check)CHECK(get(0x80077888) && get(0x800778dc)==anchor && y+1500>anchor && y<anchor+1500);
    }
    if(time>=55 && time<66)return PAD_UP;
    if(time==72){
        CHECK(y!=get(0x80078a5c) && cam!=get(0x80076dfc));
        if(gameover_check)CHECK(!get(0x80077420));
    }
    if(gameover_check && time>=72){
        CHECK(time<190 && C.level==10);
        if(get(0x80077420)){
            CHECK(get(0x80075860)>=get(0x80077420));
            pickup_qa=get(0x80077420);
            ready_check=1;
            return 0;
        }
        return PAD_SQUARE | (time>=108 && time<132?PAD_CROSS:0) | (time<102?PAD_LEFT:0);

    }
    if(time>=100 && !get(0x80078bb8) && (int)get(0x80078bbc)>=0){
        unsigned hp=get(0x80078bbc);
        CHECK(hits_check<20 && hp==3-hits_check%4);
        put(0x80078a84,SPYRO_EV_HIT);
        CHECK(!C.error && damage_start(vm,SPYRO_EV_HIT));
        CHECK(get(0x80078bbc)==hp-1 && get(0x80078ad0)==SPYRO_ST_HURT);
        CHECK(!damage_start(vm,SPYRO_EV_HIT) && get(0x80078bbc)==hp-1);
        hits_check++;
    }
    return 0;
}
