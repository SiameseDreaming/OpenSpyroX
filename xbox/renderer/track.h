#pragma once
// AdvanceCutsceneFrame has already sampled root position and skeletal pose.
// Track the resulting vertices by script channel, independent of draw order
// and the animation pointer which changes every 60 authored frames.
typedef struct {
    unsigned path,track,scene,tick,phase,model,serial,index;
} Channel_render;
typedef struct {int16_t x,y;uint16_t z;} Sample_render;
typedef struct {int16_t x,y;} Shift_render; // half-frame displacement in 1/64 px
extern Channel_render channels_render[2][2][128];
extern Shift_render shifts_render[2][2048];
extern unsigned trackStats_render[8];
#ifdef WORKER_pause
Channel_render channels_render[2][2][128];
Shift_render shifts_render[2][2048];
unsigned trackStats_render[8];
static uint16_t starts_render[2][2][128],sizes_render[2][2][128];
static Sample_render poses_render[2][2][2048];
static inline void savePose_render(unsigned l,unsigned bank,unsigned i,unsigned xy,const Vertex_pause *v){
    int x=(int16_t)xy*32+v->x/8,y=(int16_t)(xy>>16)*32+v->y/8;
    if((unsigned)(x+32768)>65535 || (unsigned)(y+32768)>65535)return;
    poses_render[l][bank][i]=(Sample_render){x,y,v->depth};
}
static int sameTrack_render(const Channel_render *a,const Channel_render *b){
    return a->track && a->index==b->index && a->track==b->track && a->model==b->model &&
        a->scene==b->scene && a->path==b->path && b->serial-a->serial==1 &&
        b->tick>a->tick && b->tick-a->tick<=4 && b->phase>=a->phase && b->phase-a->phase<=128;
}
static void finishTrack_render(unsigned l,Objects_pacing *o,Geometry_pause *g){
    unsigned bank=o->bank;
    for(unsigned k=0;k<g->actors;k++){
        Channel_render *c=&channels_render[l][bank][k];
        if(!c->track)continue;
        trackStats_render[0]++;
        unsigned first=g->base_dual[k],end=k+1<g->actors?g->base_dual[k+1]:g->count;
        sizes_render[l][bank][k]=0;
        if(first>=end || end>=TRACK_motion)continue;
        starts_render[l][bank][k]=first;sizes_render[l][bank][k]=end-first;
        int found=-1;
        for(unsigned j=0;j<128;j++){
            Channel_render *prev=&channels_render[l][!bank][j];
            if(!sameTrack_render(prev,c))continue;
            if(found>=0){found=-1;break;}
            found=j;
        }
        if(found<0)continue;
        unsigned old=starts_render[l][!bank][found];
        if(sizes_render[l][!bank][found]!=end-first || old+end-first>TRACK_motion)continue;
        trackStats_render[1]++;
        Channel_render *prev=&channels_render[l][!bank][found];
        trackStats_render[2]+=prev->phase/3840!=c->phase/3840;
        for(unsigned i=first;i<end;i++){
            Vertex_pause *v=&g->vertices[i];
            Sample_render a=poses_render[l][!bank][old+i-first],b=poses_render[l][bank][i];
            if(!a.z || !b.z || v->owner!=k+1 || !v->depth)continue;
            // Interpolate in camera space, then project. A depth change
            // weights the previous projection by 2*z0/(z0+z1).
            float w=2.f*a.z/(a.z+b.z);
            float x=(a.x-b.x)*w,y=(a.y-b.y)*w;
            if(__builtin_fabsf(x)>8064 || __builtin_fabsf(y)>8064)continue;
            Shift_render d={(int)(x+(x<0?-.5f:.5f)),(int)(y+(y<0?-.5f:.5f))};
            shifts_render[l][i]=d;
            v->matched=16;
            trackStats_render[3]++;
            trackStats_render[4]+=!!(d.x || d.y);
        }
    }
}
#endif
