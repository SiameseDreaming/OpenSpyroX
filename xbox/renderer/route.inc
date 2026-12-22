#include "pair.h"
#include "play.h"
#include "poses.h"
enum { Warm_scene,Shadow_scene,Dragon_scene,Fairy_scene,Stones_scene,Gate_scene,Portals_scene,Views_scene,Balloon_scene,End_scene };
static const char *names_scene[]={"WARMUP","SHADOW","DRAGON","FAIRY","STONES","SUNNY","PORTALS","VIEWS","BALLOON","END"};
static struct {
    unsigned phase,tick,steps,seen,dialog,miss,done,entered,base,caseId,jump,land,placed;
    int xyz[3]; int16_t angles[3]; unsigned override,opened,portalMask;
} run_scene;
static unsigned auto_scene;
static unsigned spin_profile; unsigned angle_profile;
static void next_scene(unsigned ok){
    if(!ok)run_scene.miss|=1u<<run_scene.phase;
    run_scene.tick=run_scene.entered=run_scene.dialog=run_scene.caseId=0;
    if(++run_scene.phase==End_scene)run_scene.done=1;
}
static void move_scene(int x,int y,int z){
    put_live(0x80078a58,x);put_live(0x80078a5c,y);put_live(0x80078a60,z);
}
static void view_scene(int x,int y,int z,int pitch,int yaw){
    run_scene.override=1;
    run_scene.xyz[0]=x;run_scene.xyz[1]=y;run_scene.xyz[2]=z;
    run_scene.angles[1]=pitch;run_scene.angles[2]=yaw;
}
void benchView_scene(void){
    if(!auto_scene || !run_scene.override || title_word(0x800757d8))return;
    memcpy(memory.ram+0x76df8,run_scene.xyz,12);
    memcpy(memory.ram+0x76e1c,run_scene.angles,6);
}
static void portalView_scene(unsigned n){
    unsigned id=n/180,side=n/90%2,t=n%90;
    run_scene.caseId=2*id+side;
    unsigned addr=title_word(0x80078640+4*id);
    if(addr-0x80000000u>0x200000-128 || (addr&3) || title_word(addr+4)!=5){run_scene.miss|=1u<<Portals_scene;return;}
    int pos[3]={0};
    for(int j=0;j<5;j++)for(int k=0;k<3;k++)pos[k]+=(int)title_word(addr+32+12*j+4*k);
    static const int yaw[]={0,2048,546,-24,2050};
    int d=450+(int)(t<45?45-t:t-45)*185;
    int sign=side?1:-1;
    int x=pos[0]/5+sign*d*(int)title_word(addr+8)/4096;
    int y=pos[1]/5+sign*d*(int)title_word(addr+12)/4096;
    view_scene(x,y,pos[2]/5-280,0,yaw[id]+(side?2048:0));
}
void benchStep_scene(void){
    if(!auto_scene || run_scene.done)return;
    if(pending_phase){
        pending_phase=0;
        if(!restore_phase(memory.ram)){
            failed_phase=2;run_scene.done=6;return;
        }
    }
    run_scene.override=0;
    angle_profile=0;
    if(++run_scene.steps>6200){run_scene.done=2;return;}
    if(!enabled_world || title_word(0x8007596c)!=10 || title_word(0x80075714) ||
       title_word(0x800785ac)!=178)return;
    unsigned state=title_word(0x800757d8),spy=title_word(0x80078ad0);
    if(!run_scene.phase && (state || (int)title_word(0x80075864)>=0))return;
    unsigned n=run_scene.tick++,keys=0;
    if(state<32)run_scene.seen|=1u<<state;
    switch(run_scene.phase){
    case Warm_scene:
        if(n==0 && benchmarkMode==Both_mode){
            unsigned available=65536;
#ifdef CHECK_RAM_phase
            MM_STATISTICS mem={0};mem.Length=sizeof mem;MmQueryStatistics(&mem);
            available=mem.AvailablePages*4;
#endif
            if(!save_phase(memory.ram,available))failed_phase=1;
        }
        if(n==0){run_scene.base=title_word(0x80075750);put_live(0x80075ac0,0x51c0fee3);}
        if(n>=59)next_scene(1);
        break;
    case Shadow_scene:
        run_scene.caseId=n/90;
        if(n%90>=25 && n%90<38)keys=PAD_CROSS;
        if(spy==5)run_scene.jump=1;
        if(!spy && run_scene.jump)run_scene.land=1;
        if(n>=179)next_scene(run_scene.land);
        break;
    case Dragon_scene:
        if(state==8)run_scene.entered=1;
        if(!state && !run_scene.entered && n>=16 && n<=55)keys=PAD_UP;
        if(run_scene.entered && !state && title_word(0x80075750)>run_scene.base)next_scene(1);
        else if(n>1100 || (!run_scene.entered && n>150))next_scene(0);
        break;
    case Fairy_scene:
        if(!state && run_scene.entered){next_scene(1);break;}
        if(!state && (n==20 || n==130))move_scene(84992,n==20?48200:52224,9340);
        if(state==11){
            run_scene.entered=1;
            if(title_word(0x80078d00)==1 && !title_word(0x80078d0c) &&
               ++run_scene.dialog>=120 && !(run_scene.dialog%16)){
                unsigned cursor=title_word(0x80078d08);
                if(cursor==2 && title_word(0x80078d04)>=8)keys=PAD_CROSS;
                else if(cursor<2)keys=PAD_DOWN;
            }
        }
        if(n>550)next_scene(0);
        break;
    case Stones_scene:{
        static const int stones[][2]={{62208,45466},{62464,42598},{64942,41165},{65024,44032},{64594,46899}};
        unsigned i=n/45;run_scene.caseId=i;
        if(!state && n%45==0)move_scene(stones[i][0],stones[i][1],6200);
        if(n>=224){
            unsigned a=title_word(0x80075828);
            if(a>=0x80010000u && a<=0x80200000u-139*88 && !(a&3)){
                a+=138*88;
                run_scene.opened=(title_word(a+52)>>16)==350 && ((title_word(a+72)>>8)&255)==31;
            }
            next_scene(run_scene.opened);
        }
        break;
    }
    case Gate_scene:
        view_scene(65600,44032,7900,-90,2048+(int)(n%120)-60);
        if(n>=179)next_scene(run_scene.opened);
        break;
    case Portals_scene:
        if(spin_profile && n>=900){
            unsigned t=n-900,id=t<256?2:4;
            portalView_scene(id*180+90+32);
            run_scene.caseId=10+(t>>8);
            angle_profile=1+((t&255)<<4);
            put_live(0x80075858,(angle_profile-3)&4095);
            if(t==511)next_scene(run_scene.portalMask==31);
            break;
        }
        portalView_scene(n);
        if(n%180>1)run_scene.portalMask|=rings_world.mask&(1u<<(n/180));
        if(!spin_profile && n>=899)next_scene(run_scene.portalMask==31);
        break;
    case Views_scene:{
        unsigned i=n/60;run_scene.caseId=i;
        const int *v=poses_mesh[i];
        view_scene(v[0],v[1],v[2],v[4]*652/1000,v[3]*652/1000+((int)(n%60)-30)*4);
        if(n>=PoseCount_mesh*60-1)next_scene(1);
        break;
    }
    case Balloon_scene:
        if(!state && n==20 && talker_route())place_route(102597);
        if(!state && n>=40 && !run_scene.placed && !spy && talker_route()){
            place_route(105997);run_scene.placed=1;
        }
        if(state==12 && title_word(0x800777e8)==1)run_scene.dialog++;
        if(run_scene.dialog>=210)next_scene(1);
        else if(n>550)next_scene(0);
        break;
    }
    digital_live(keys);
}
