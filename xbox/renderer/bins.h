#include "pickup.h"
#pragma once
// LinkOTPrimitives drains pairs from far to near, tail first. The active
// overlay chain is appended separately and must never inherit the last bin.
typedef struct {unsigned first,last,slot;} Span_world;
static Span_world spans_world[2048];
static unsigned left_world,current_world;
unsigned overlayWord_pause=~0u;
static void snapshot_world(const uint32_t *table){
    current_world=left_world=0;overlayWord_pause=~0u;
    if(!table)return;
    for(unsigned i=0;i<2048;i++){
        unsigned first=table[2*i+1],last=table[2*i];
        if(first && last)spans_world[left_world++]=(Span_world){first,last,i};
    }
}
static unsigned slot_world(unsigned addr){
    if(!left_world)return 0;
    Span_world s=spans_world[left_world-1];
    if(s.first==addr)current_world=s.slot;
    unsigned result=current_world;
    if(s.last==addr){current_world=0;left_world--;}
    return result;
}
// The capture decoder reads this only while the worker owns the frame.
typedef struct {unsigned address;uint16_t z[3],player;} Shadow_world;
static Shadow_world shadows_world[512];
// 1-based bucket links preserve newest-first selection on duplicate addresses.
static uint16_t heads_sky[256],links_sky[512];
static unsigned bucket_sky(unsigned addr){return (addr*2654435761u)>>24;}
static unsigned shadowCount_world,groundLift_sky;
extern unsigned enabled_world;
extern unsigned telemetry_world[28];
static uint16_t sparkHead_pause[256],sparkLink_pause[256];
static unsigned glints_world[256][2],ng_world;
void glint_world(unsigned addr,unsigned z){
    if(!enabled_world||!z||z>=65535||ng_world>=256)return;
    if(!ng_world)memset(sparkHead_pause,0,sizeof sparkHead_pause);
    unsigned bucket=bucket_sky(addr);
    sparkLink_pause[ng_world]=sparkHead_pause[bucket];
    sparkHead_pause[bucket]=ng_world+1;
    glints_world[ng_world][0]=addr;glints_world[ng_world++][1]=z;
    telemetry_world[2]++;
}
// Dot packets have one line each. Never reuse their Z on the next
// packet as the two-line billboard emitter does.
static unsigned dots_pause[256],dotCount_pause,dotStats_pause[3];
static uint16_t dotDepth_pause[256],dotHead_pause[128],dotLink_pause[256];
void dot_pause(unsigned addr,unsigned z){
    if(!enabled_world || !z || z>=65535 || (addr&3))return;
    if(dotCount_pause==256){dotStats_pause[2]++;return;}
    if(!dotCount_pause)memset(dotHead_pause,0,sizeof dotHead_pause);
    unsigned k=bucket_sky(addr)&127,i=dotCount_pause++;
    dots_pause[i]=addr;dotDepth_pause[i]=z;
    dotLink_pause[i]=dotHead_pause[k];dotHead_pause[k]=i+1;
    dotStats_pause[0]++;
}
static unsigned exact_world(unsigned addr,unsigned words){
    if(words==3 && dotCount_pause)for(unsigned j=dotHead_pause[bucket_sky(addr)&127];j;j=dotLink_pause[j-1])
        if(dots_pause[j-1]==addr){dotStats_pause[1]++;return 0xc000u|(j-1);}
    if(ng_world && (words==3 || words==6)){
        unsigned base=addr|(words==6);
        for(unsigned k=0;k<(words==3?2u:1u);k++,base-=16)
            for(unsigned j=sparkHead_pause[bucket_sky(base)];j;j=sparkLink_pause[j-1])
                if(glints_world[j-1][0]==base)return 0x4000|(j-1);
    }
    if(shadowCount_world && (words==7||words==6))for(unsigned j=heads_sky[bucket_sky(addr)];j;j=links_sky[j-1])
        if(shadows_world[j-1].address==addr){telemetry_world[1]++;return 0x8000|j;}
    return 0;
}
int glintDepth_world(unsigned tag,uint16_t *out){
    unsigned j=tag&0x3fff;
    if((tag&0xc000u)==0xc000u){
        if(j>=dotCount_pause)return 0;
        for(unsigned k=0;k<4;k++)out[k]=dotDepth_pause[j];
        return 1;
    }
    if(j>=ng_world)return 0;
    for(unsigned k=0;k<4;k++)out[k]=glints_world[j][1];
    telemetry_world[3]++;
    return 1;
}
#include "shadow.h"
void shadow_world(unsigned address,unsigned a,unsigned b,unsigned c){
    if(!enabled_world || !a || !b || !c || (a|b|c)>65535)return;
    unsigned player=address&1u;
    address&=~1u;
    telemetry_world[20]+=player;
    telemetry_world[0]++;
    Shadow_world entry={address,{a,b,c},player};
    if(!shadowCount_world)memset(heads_sky,0,sizeof heads_sky);
    if(shadowCount_world && shadows_world[shadowCount_world-1].address==address){
        shadows_world[shadowCount_world-1]=entry;
        steps_pause[shadowCount_world-1]=step_pause;
    }else if(shadowCount_world<512){
        unsigned bucket=bucket_sky(address);
        links_sky[shadowCount_world]=heads_sky[bucket];
        steps_pause[shadowCount_world]=step_pause;
        shadows_world[shadowCount_world++]=entry;
        heads_sky[bucket]=shadowCount_world;
    }
}
static unsigned tag_world(unsigned addr,unsigned words){
    unsigned slot=slot_world(addr);
    unsigned exact=exact_world(addr,words);
    return exact?exact:slot;
}
int actorDecal_pause(unsigned tag){unsigned i=(tag&32767)-1;return i<shadowCount_world && !shadows_world[i].player;}
int shadowDepth_world(unsigned tag,uint16_t *out){
    unsigned i=(tag&32767)-1;
    if(!(tag&32768) || i>=shadowCount_world)return 0;
    const Shadow_world *s=shadows_world+i;
    unsigned lo=s->z[0],hi=lo;
    for(unsigned j=1;j<3;j++){
        if(s->z[j]<lo)lo=s->z[j];
        if(s->z[j]>hi)hi=s->z[j];
    }
    // Quarter-world units. Limit the slope allowance near walls.
    unsigned slope=(hi-lo)/8;
    unsigned bias=(s->player?14+groundLift_sky:8)+(slope>8?8:slope);
    out[3]=(lo>65+bias)?bias:0; // triangle has one spare lane
    if(s->player){telemetry_world[21]++;telemetry_world[22]+=groundLift_sky!=0;}
    for(unsigned j=0;j<3;j++){
        unsigned z=s->z[j];
        out[j]=z>65+bias?z-bias:z;
    }
    return s->player?1:2;
}
// Low bit distinguishes 6-word sparkle triangles from billboard lines.
void particle_pause(unsigned addr,unsigned z){
    if(addr<=0xffffffc0u && !(addr&3))glint_world(addr|1u,z);
}
