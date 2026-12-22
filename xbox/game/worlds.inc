/* Single opt-in run per process. SCUS-94228 guest state, never a save slot.
 * Reproduce the assisted campaign fixture using checked Xbox memory accesses.
 * A failed check latches its source line and stops further injection. */
#include "../campaign/campaign.h"
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "../../build/upstream/include/gamestate.h"
#include "../../build/upstream/include/level_id.h"
#include "../../build/upstream/include/spyro_state.h"
enum {ACTOR_TYPE_LEVEL_EXIT=9, ACTOR_TYPE_HOME_TALKER=187, ACTOR_TYPE_GNASTY_GNORC=161, ACTOR_TYPE_VAULT_TIMER=217};
#include "../../build/upstream/include/actor_cutscene.h"
#include "../../build/upstream/include/actor_modes.h"
extern unsigned save_enabled_live;
extern int xbox_memory_guest_valid(uint64_t,uint64_t);
extern uint8_t *xbox_memory_guest_checked(uint64_t,uint64_t);
extern void target_campaign(void *,unsigned);
extern void portal_campaign(void *,unsigned);
Campaign_campaign campaignState;
#define C campaignState
#define CHECK(ok) do { if(!(ok)){if(!C.error)C.error=__LINE__;return 0;} } while(0)
static int valid(unsigned a,unsigned n){
    return a>=0x80010000u && a<0x80200000u && n<=0x80200000u-a && xbox_memory_guest_valid(a,n);
}
static unsigned get(unsigned a){
    unsigned v;
    CHECK(valid(a,4));
    memcpy(&v,xbox_memory_guest_checked(a,4),4);
    return v;
}
static void put(unsigned a,unsigned v){
    if(C.error)return;
    if(!valid(a,4)){C.error=__LINE__;return;}
    memcpy(xbox_memory_guest_checked(a,4),&v,4);
}
static uint8_t *byte_campaign(unsigned a){
    static uint8_t dummy;
    if(!C.error && valid(a,1))return xbox_memory_guest_checked(a,1);
    if(!C.error)C.error=__LINE__;
    return &dummy;
}
#define BYTE(a) (*byte_campaign(a))
static void place(unsigned x,unsigned y,unsigned z){
    put(0x80078a58,x);put(0x80078a5c,y);put(0x80078a60,z);
}
static unsigned actor(unsigned type){
    unsigned first=get(0x80075828),end=get(0x80075890);
    CHECK(first>=0x80010000 && first<end && end<=0x80200000 && !((end-first)%88));
    for(unsigned p=first;p<end;p+=88)if(get(p+52)>>16==type)return p;

    CHECK(0);
}
static void near_start(unsigned a,int dy,int dz){
    place(get(a+12),get(a+16)+dy,get(a+20)+dz);
    put(0x80078a64,(get(0x80078a64)&0xff00ffff)|(64<<16));
}
static int enter_start(void *vm,unsigned level){
    unsigned base=get(0x800785b8),n=get(0x800785bc);
    CHECK(n<256 && valid(base,4*n));
    for(unsigned j=0;j<n;j++){
        unsigned r=get(base+4*j);
        CHECK(valid(r,12));
        if(BYTE(r)!=TRIGGER_PORTAL || get(r+4)!=level)continue;
        unsigned id=get(r+8);
        CHECK(id<get(0x800758bc));
        unsigned p=get(0x80078640+4*id);
        CHECK(valid(p,32));
        CHECK(get(p+28)==level && get(p+4)>=3 && get(p+4)<=8);
        unsigned center[3]={0},count=get(p+4);
        CHECK(valid(p+32,count*12));
        for(unsigned k=0;k<3;k++){
            for(unsigned q=0;q<count;q++)center[k]+=get(p+32+q*12+4*k);
            center[k]/=count;
            put(0x80076df8+k*4,center[k]-(int)get(p+8+k*4));
        }
        place(center[0]-(int)get(p+8)/16,center[1]-(int)get(p+12)/16,center[2]);
        CHECK(!C.error);
        portal_campaign(vm,j);
        CHECK(get(0x800758b4)==level);

        return 1;
    }
    CHECK(0);
}

static unsigned destination,expected,travelFrom;
static int travel_start(unsigned hub,unsigned t){
    unsigned w=hub/10-1;
    unsigned a=actor(ACTOR_TYPE_HOME_TALKER+w);

    unsigned yaw=BYTE(a+70);
    double r=yaw*(6.283185307179586/256);
    if(t==80)place(get(a+12)+(int)(cos(r)*4500),get(a+16)+(int)(sin(r)*4500),get(a+20)+400);
    if(t>=105 && t<=135){
        BYTE(0x80078a66)=(yaw+128)&255;
        put(0x80078b74,((yaw+128)&255)<<4);
    }
    if(t==105){
        static const unsigned address[]={0x80075750,0x80075860,0x80075810,0x80075750,0x80075860};
        static const unsigned need[]={10,1200,5,50,6000};
        CHECK(w<5);
        if(get(address[w])<need[w])put(address[w],need[w]);
        travelFrom=hub;
        expected=hub+10;
        place(get(a+12)+(int)(cos(r)*1500),get(a+16)+(int)(sin(r)*1500),get(a+20)+400);
        BYTE(0x80078a66)=(yaw+128)&255;

    }
    return !C.error;
}
/* Assisted final-phase fixtures. Offsets from actor_type.h,
 * level_actor_states.h, level_update_actors.h and Level33_UpdateActors.
 * Apply the triggering event once, then wait for the actual actor logic
 * and animation. These are not complete fights. */
static int boss_start(unsigned level,unsigned t){
    static unsigned a,phase,lastPose,poses,entered;
    enum { FLAME=0x10000, REMOVED=253 };
    if(t==60){
        unsigned type=0;
        switch(level){
        case LEVEL_TOASTY:type=314;phase=APGUARD_HIT_PLAYOUT;break;
        case LEVEL_DOCTOR_SHEMP:type=371;phase=SHEMP_DYING;break;
        case LEVEL_BLOWHARD:type=495;phase=BLOWHARD_DYING;break;
        case LEVEL_METALHEAD:type=48;phase=METALHEAD_DYING;break;
        case LEVEL_JACQUES:type=150;phase=JACQUES_DEFEATED;break;
        case LEVEL_GNASTY_GNORC:type=ACTOR_TYPE_GNASTY_GNORC;phase=GNASTY_DEFEATED;break;
        default:CHECK(0);
        }
        a=actor(type);

        lastPose=poses=entered=0;
        CHECK(valid(get(a),0x60));
        near_start(a,-1300,300);
    }
    if(t<60)return 0;
    unsigned st=get(a);
    CHECK(valid(st,0x60));
    unsigned mode=BYTE(a+72);
    if(t==68){
        CHECK(mode<128);
        switch(level){
        case LEVEL_TOASTY:
            put(st+0x10,2);
            break;
        case LEVEL_DOCTOR_SHEMP:
            put(st+0x1c,SHEMP_PHASE_3);
            near_start(a,-1300,200);
            BYTE(a+70)=64;
            break;
        case LEVEL_BLOWHARD:
            near_start(a,-600,300);
            BYTE(a+72)=BLOWHARD_P3_WAIT;
            break;
        case LEVEL_METALHEAD:
            put(st,1);
            BYTE(a+72)=METALHEAD_PHASE_TURN;
            return 0;
        case LEVEL_JACQUES:
            CHECK(valid(get(st),8));
            BYTE(get(st)+1)=0;
            break;
        case LEVEL_GNASTY_GNORC:{
            unsigned path=get(st+4);
            CHECK(valid(path,8) && BYTE(path));
            unsigned end=path+16*BYTE(path)-8;
            CHECK(valid(end,12));
            put(st+4,get(st));put(st,path);
            put(st+0x5c,GNASTY_PHASE_ESCAPE);
            memcpy(xbox_memory_guest_checked(a+12,12),xbox_memory_guest_checked(end,12),12);
            near_start(a,-600,100);
            break;
        }
        }
        put(a+24,FLAME);
    }
    if(t>68 && mode==phase){
        entered++;
        if(lastPose!=get(a+60))poses++;
        lastPose=get(a+60);
    }
    if(t>68 && mode==(level==63?GNASTY_FADE_OUT:REMOVED)){
        CHECK(entered>1 && poses>1);
        if(level==24)CHECK(get(0x80075850));
        if(level==44)CHECK(get(0x80075854));
        if(level==63)CHECK(get(st+0x5c)==GNASTY_PHASE_BEATEN);

        return 1;
    }
    CHECK(t<240);
    return 0;
}

unsigned failed_soak,retried_soak,repeats_qa;
static unsigned repeat_qa;
extern int profile_qa(void *,unsigned,int);
static int flightPaid(unsigned slot,unsigned world){
    CHECK(get(0x80077420+4*slot)==300 && get(0x80078618+4*world)>0);
    for(unsigned k=0;k<5;k++)CHECK(BYTE(0x80078680+5*world+k)==1);
    return 1;
}
static int arrival(unsigned level){
    unsigned slot=LEVEL_SLOT(level),world=level/10-1;
    CHECK(slot<35 && level==get(0x800758b4) && slot==get(0x80075964));
    CHECK((int)get(0x80075864)<0 && !get(0x80075714) && !get(0x80075918));
    CHECK(BYTE(0x80078e78+slot) && level==(expected?expected:(C.late?60:10)));
    expected=0;
    if(travelFrom){
        CHECK(BYTE(0x800758d0+world)==BALLOONIST_OPEN && level==travelFrom+10);
        C.rides++;travelFrom=0;
    }
    if(level%10==5 && C.visited[slot]){
        unsigned bit=1u<<world;
        CHECK(level==destination && (failed_soak&bit) && !(retried_soak&bit));
        CHECK(!get(0x80077420+4*slot) && !get(0x80078618+4*world));
        for(unsigned k=0;k<5;k++)CHECK(!BYTE(0x80078680+5*world+k));
        for(unsigned k=0;k<4;k++)CHECK(!get(0x80078630+4*k));
        retried_soak|=bit;
        return 1;
    }
    if(repeat_qa && level==repeat_qa){
        CHECK(C.visited[slot] && C.completed[slot] && BYTE(0x8007a6a8+slot));
        return 1;
    }
    CHECK(!C.visited[slot] || level%10==0);
    if(!C.visited[slot])C.visits++;
    C.visited[slot]=1;
    if(level%10 || !destination)return 1;
    unsigned old=LEVEL_SLOT(destination);
    CHECK(old<35);
    if(destination==repeat_qa){
        CHECK(C.completed[old] && BYTE(0x8007a6a8+old) && level==destination/10*10);
        repeats_qa++;
        destination=repeat_qa=0;
        return 1;
    }
    CHECK(!C.completed[old]);
    if(!C.late && destination%10<=3 && destination<63)repeat_qa=destination;
    if(destination%10==5){
        CHECK(destination/10==level/10 && world<5 && flightPaid(old,world));
        C.flights++;
    }else CHECK(BYTE(0x8007a6a8+old));
    C.completed[old]=1;
    C.returns++;
    if(destination==64){
        CHECK(level==10 && C.credits==2 && C.endings==2 && C.rides==(C.late?0:5) && C.bosses==(C.late?1:6));
        if(C.late){
            CHECK(C.loads==6 && !C.flights && C.visits==6 && C.returns==4);
        }else CHECK(failed_soak==31 && retried_soak==31 && repeats_qa==17 && C.loads==90 && C.flights==5 && C.visits==35 && C.returns==29);
        for(unsigned j=0;j<35;j++){
            if(C.late && j>0 && j<30)continue;
            CHECK(C.visited[j] && BYTE(0x80078e78+j));
            if(j%6)CHECK(C.completed[j]);
        }
        C.done=1;
    }
    destination=0;
    return 1;
}
unsigned tickCampaign_campaign(void *vm){
    static unsigned prev=~0u,age;
    if(!C.active || C.done || C.error)return 0;
    CHECK(!save_enabled_live);
    unsigned s=C.state=get(0x800757d8),level=C.level=get(0x8007596c),key=0;
    CHECK(s<16 && s!=GS_GAME_OVER && s!=GS_RESPAWN && s!=GS_SAVE_MENU);
    if(s!=prev)age=0;
    prev=s;
    ++C.ticks;++age;
    CHECK(C.ticks<=100000 && (age<=1500 || s==GS_CREDITS || s==GS_CUTSCENE));
    if(s==GS_TITLE && !(age%22))key=get(0x80078d78)?PAD_CROSS:PAD_START;
    if(s==GS_LEVEL_LOAD && age==1)C.loads++;
    if(s==GS_ACTOR_CUTSCENE && !(age%35))
        key=get(0x800777f4)==BPAGE_CONFIRM_NEXT && !get(0x800777f0)?PAD_DOWN:PAD_CROSS;
    if(s==GS_FLIGHT_RESULTS){
        CHECK(level==destination && level%10==5);
        CHECK(level>=15 && level<=55);
        unsigned bit=1u<<(level/10-1);
        if(age==1 && !(failed_soak&bit)){
            for(unsigned k=0;k<4;k++)CHECK(get(0x80078630+4*k)<8);
            CHECK((int)get(0x80075908)<0);
            failed_soak|=bit;
            expected=level;
        }else if(age==1){
            CHECK(retried_soak&bit);
            for(unsigned i=0;i<4;i++)CHECK(get(0x80078630+4*i)==8);
            CHECK(get(0x800758f4)>0);
        }
        if(age==16 || age==40 || age==56)key=PAD_CROSS;
        if((retried_soak&bit) && age==27 && !get(0x80075720))key=PAD_DOWN;
    }
    if(s==GS_CUTSCENE && age==1 && level>=63){
        unsigned scene=get(0x8007566c);
        CHECK(level==destination && scene==level-61 && scene==2+C.endings && BYTE(0x8007a6a8+LEVEL_SLOT(level)));
        C.endings++;
    }
    if(s==GS_CREDITS && age==1){
        CHECK(C.credits+1==C.endings);
        C.credits++;
    }
    if(s==GS_CREDITS && age>100 && age%60==0)key=PAD_START;
    if(s!=GS_GAMEPLAY || age<60)return key;
    CHECK(level>=10 && level<=64 && level%10<=5);
    unsigned hub=level/10*10,w=hub/10-1;
    if(age==60){
        CHECK(arrival(level));
        if(C.done){
            if(!C.late){
                C.done=0;
                CHECK(profile_qa(vm,get(0x800785f0),1));
                C.done=1;
            }
            return 0;
        }
        if(level!=hub)expected=level==64?10:hub;
        if(level==60){
            /* Set the missing hub prerequisites before dispatching the
             * portals. Independent overlay tests cover the locked cases. */
            if(C.completed[LEVEL_SLOT(LEVEL_GNORC_COVE)])put(0x800772d8+4*30,1);
            if(C.completed[LEVEL_SLOT(LEVEL_GNASTY_GNORC)]){
                put(0x80075860,12000);
                put(0x80075750,80);
                put(0x80075810,12);
            }
        }
    }
    if(level==hub){
        unsigned target=level+1;
        while(target<=level+5 && target<=64 && C.completed[LEVEL_SLOT(target)])target++;
        if(repeat_qa)target=repeat_qa;
        if(target>level+5 || target>64){
            CHECK(level!=60);
            if(age==98 || age==99)key=PAD_UP;
            CHECK(travel_start(hub,age));
        }else if(age==90){
            destination=expected=target;
            CHECK(enter_start(vm,target));
        }
    }else if(level%10==5 && age>=95 && age<127){
        put(0x80078a60,60000); /* avoid real pickups during scripted tally */
        /* Expire the native countdown once. Let the overlay end the run
         * and the menu restart it before feeding the existing tally fixture. */
        CHECK(w<5);
        if(!(failed_soak&(1u<<w))){
            if(age==95){put(0x80075908,1);put(0x80075840,1);}
            return 0;
        }
        CHECK(retried_soak&(1u<<w));
        unsigned k=(age-95)/8;
        if(get(0x80078630+4*k)<8)target_campaign(vm,k);
    }else if((level<60 && level%10==LEVEL_BOSS_SLOT) || level==LEVEL_GNASTY_GNORC){
        if(C.bosses+(C.late?5:0)==w && boss_start(level,age)){
            C.bosses++;
            if(level!=LEVEL_GNASTY_GNORC)near_start(actor(ACTOR_TYPE_LEVEL_EXIT),0,800);
        }
    }else if(age==95){
        if(level==64){
            unsigned a=actor(ACTOR_TYPE_VAULT_TIMER);
            near_start(a,0,500);
            put(get(a),2);
            put(0x80075860,14000);
            put(0x80078ad0,SPYRO_ST_LIFT);
            put(0x80078a84,SPYRO_EV_LIFT);
        }else near_start(actor(ACTOR_TYPE_LEVEL_EXIT),0,800);
    }
    return key;
}
