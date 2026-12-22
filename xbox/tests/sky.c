#include <assert.h>
#include <stdio.h>
#include "../travel/route.h"
#include "../game/platform_motion.h"
#include "../game/platform_balloon.h"
static unsigned game_world=1,enabled_world,pending_world,pendingClean_pause,skySkipped_world,request_render,key;
static Camera_motion pendingCamera_world;
static unsigned currentKey_render(void){return key;}
static int matches=1,available=1;
static int matchesLoadedScene(void){return matches;}
static int resident_world(void){return available;}
static unsigned title_word(unsigned addr){return addr==0x800757d4?0x401010:4200;}
static int16_t rot[9]={4096,0,0,0,4096,0,0,0,4096};
static int xbox_memory_guest_valid(unsigned a,unsigned n){return a==1 && n==sizeof rot;}
static void *xbox_memory_guest_checked(unsigned a,unsigned n){assert(xbox_memory_guest_valid(a,n));return rot;}
#include "../game/sky.inc"
int main(void){
    assert(!key_travel(15,0,5,1) && !key_travel(15,0,0,0) && !key_travel(15,0,4,21));
    for(unsigned i=1;i<=20;i++)assert(key_travel(15,0,4,i)==260+i);
    assert(!key_travel(12,3,0,0) && !key_travel(12,6,0,0));
    assert(balloon_live(12,0,4) && balloon_live(12,0,5) && !balloon_live(12,1,4));
    assert(!sky_travel(1,0) && !request_render);
    for(unsigned i=0;i<4;i++){
        unsigned state=i==0?1:i==1?9:12;
        key=key_travel(state,i+2,0,0);
        assert(key==512+state);
        enabled_world=0;pending_world=0;
        assert(!sky_travel(1,0) && request_render==key);
        enabled_world=1;
        matches=0;assert(!sky_travel(1,0));matches=1;
        available=0;assert(!sky_travel(1,0));available=1;
        assert(!sky_travel(0,0));
        rot[0]=0;assert(!sky_travel(1,0));rot[0]=4096;
        assert(sky_travel(1,state==12) && pending_world && !sky_travel(1,0));
        Camera_motion a=pendingCamera_world;
        assert(a.level==key && a.scroll==(state==12?4096:0));
        a.state=state;a.serial=7;
        Camera_motion b=a;b.serial++;
        Plan_motion plan;
        Flip_motion f={.pending=1,.state=state,.level=key};
        assert(reserve_native(&f,&b,2,7) && !reserve_native(&f,&b,1,7));
        assert(plan_motion(&plan,&a,&b));
        b.page++;assert(!plan_motion(&plan,&a,&b));
        b.page--;b.serial++;assert(!plan_motion(&plan,&a,&b));
    }
    assert(accepted_travel[0]==2 && accepted_travel[1]==2 && skySkipped_world==4 && !prepared_travel[0]);
    for(unsigned i=0;i<2;i++){
        SkyReject_alpha r=rejects_alpha[i];
        assert(r.disabled==2 && r.mismatch==2 && r.unavailable==2);
        assert(r.busy==2 && r.address==2 && r.rotation==2);
        assert(fallback_travel[i]==12 && attempted_travel[i]==accepted_travel[i]+12);
    }
    puts("PASS sky handoff, fallback, credit bounds, flight fade, midpoint scheduling and cut guards");
}
