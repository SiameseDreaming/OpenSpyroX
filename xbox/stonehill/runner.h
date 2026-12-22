#pragma once
#include "route.h"
#ifdef ROUTE_routeB
#include "../../build/upstream/include/spyro_state.h"
static int idle_route(unsigned move){
    return move==SPYRO_ST_IDLE || move==SPYRO_ST_FIDGET_0 ||
           (move>=SPYRO_ST_FIDGET_1 && move<=SPYRO_ST_FIDGET_8);
}
#endif
typedef struct {
    unsigned phase,age,checks,loads,arrivals,exits,pauses,peakWait,wait;
    unsigned level,state,next,x,y,z,move,dragon,gems,home,stone,keys;
} Route_route;
static Route_route test_route;
static unsigned buttons_route(const Segment_route *p,unsigned age){
    for(unsigned j=0;j<p->n;j++){
        if(age<p->input[j].ticks)return p->input[j].keys;
        age-=p->input[j].ticks;
    }
    return 0;
}
#define EXPECT_route(cond,code) do{if(!(cond)){error_replay=code;return;}}while(0)
static void step_route(unsigned (*w)(unsigned),void (*digital)(unsigned),void (*apply)(const unsigned *)){
    Route_route *t=&test_route;
    if(done_replay || error_replay)return;
    if(!t->phase){
        update_replay(w,digital,apply);
        if(done_replay){t->phase=1;done_replay=0;}
        return;
    }
    const Segment_route *p=&segments_route[t->phase-1];
    EXPECT_route(t->phase<=phases_route,35);
    t->level=w(0x8007596c);t->state=w(0x800757d8);t->next=w(0x800758b4);
    t->x=w(0x80078a58);t->y=w(0x80078a5c);t->z=w(0x80078a60);
    t->move=w(0x80078ad0);t->dragon=w(0x80075750);t->gems=w(0x80075860);
    t->home=w(0x80077420);t->stone=w(0x80077424);
    unsigned s=t->state;
    if(s==GS_LEVEL_LOAD || s==GS_MENU_TRANSITION || s==GS_ARRIVAL_CAMERA){
        EXPECT_route(p->to && t->age==p->duration,20);
        EXPECT_route(++t->wait<=1500,21);
        if(s==GS_LEVEL_LOAD){
            EXPECT_route(t->next==p->to && !t->arrivals,22);
            t->loads++;
        }else if(s==GS_MENU_TRANSITION){
            EXPECT_route(p->to==10 && t->pauses && !t->loads,23);
            t->exits++;
        }else{
            EXPECT_route(t->loads && t->level==p->to,24);
            t->arrivals++;
        }
        digital(0);
        return;
    }
    if(t->wait){
        EXPECT_route(s==GS_GAMEPLAY && t->loads && t->level==p->to && t->next==p->to,25);
        EXPECT_route(p->to==10?t->exits:t->arrivals,26);
        EXPECT_route(t->gems==p->gems && t->home==2 && t->stone==p->gems-2,27);
        if(t->peakWait<t->wait)t->peakWait=t->wait;
        t->wait=t->pauses=t->loads=t->exits=t->arrivals=t->age=0;
        EXPECT_route(t->phase<phases_route && w(0x80075964)==t->level-10,36);
        t->phase++;p++;
    }
    EXPECT_route(t->level==p->level && t->dragon==1 && !w(0x80075714),28);
    EXPECT_route(s==GS_GAMEPLAY || (p->to==10 && s==GS_PAUSE_MENU),29);
    if(s==GS_PAUSE_MENU){
        ++t->pauses;
        if(t->age+1==p->duration)EXPECT_route(w(0x80075720)==3,30);
    }
    EXPECT_route(t->age<p->duration,31);
    t->keys=buttons_route(p,t->age);
    unsigned fields[]={t->phase,t->age,t->level,t->state,t->next,t->x,t->y,t->z,
        t->move,t->dragon,t->gems,t->home,t->stone,t->keys};
    actual_replay=2166136261u;
    for(unsigned i=0;i<sizeof fields/sizeof *fields;i++)actual_replay=(actual_replay^fields[i])*16777619u;
#ifdef RECORD_route
    fprintf(stderr,"REF %u %u %08x %u %u %u %u %u %u %u\n",t->phase,t->age,actual_replay,s,t->x,t->y,t->z,t->gems,t->home,t->stone);
#else
    EXPECT_route(t->checks<sizeof ref_route/sizeof *ref_route,32);
    expected_replay=ref_route[t->checks];
#ifdef ROUTE_routeB
    /* ChangeSpyroState randomises the idle timeout. Permit only a change
     * between idle poses. Keep the raw hash and movement for diagnostics. */
    int match=actual_replay==expected_replay;
    if(!match && s==GS_GAMEPLAY && idle_route(t->move)){
        for(unsigned pose=0;pose<=SPYRO_ST_FIDGET_8;pose++){
            if(!idle_route(pose))continue;
            unsigned hash=2166136261u;
            fields[8]=pose;
            for(unsigned i=0;i<sizeof fields/sizeof *fields;i++)hash=(hash^fields[i])*16777619u;
            if(hash==expected_replay){match=1;break;}
        }
    }
    EXPECT_route(match,33);
#else
    EXPECT_route(actual_replay==expected_replay,33);
#endif
#endif
    ++t->age;++t->checks;
    digital(t->keys);
    if(!p->to && t->age==p->duration){
        EXPECT_route(t->gems==p->gems && t->home==2 && t->stone==5 && t->next==10 &&
                  (int)w(0x80075864)<0 && !w(0x80075918),34);
        done_replay=1;
    }
}
