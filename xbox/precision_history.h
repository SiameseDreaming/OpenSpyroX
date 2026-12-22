#pragma once
#include <stdint.h>
#include <string.h>
/* Only the game worker touches the projection history. The UI consumes
 * frozen camera data and per-packet offsets at a cooperative handoff. */
typedef struct {
    int16_t rot[9];
    int32_t eye[3];
    uint32_t level,serial,state,page;
    int32_t scroll;
} Camera_motion;
typedef struct {
    int16_t x,y;
} Point_motion;
/* Scenes with a 3D world or player pass. Presentation still checks the
 * live phase and cadence separately. */
static inline int world_render(unsigned s){
    return s==0 || s==1 || s==8 || s==9 || (s>=13 && s<=15);
}
static inline unsigned level_render(unsigned state,unsigned level){
    /* Title and cinematic overlays can use level zero. Reserve zero in
     * Camera_motion for a disabled capture, outside the guest's 16-bit ID. */
    return !level && state>=13 && state<=15 ? 65536u : level;
}
enum { TRACK_motion=2048, SKY_motion=5 };
typedef struct {
    Point_motion last[TRACK_motion];
    uint16_t delta[4096];
    unsigned count,previous,valid,serial;
} Track_motion;
/* Primary and secondary draw lists can be sorted differently every frame.
 * Retain each actor's own contiguous point span. Guest addresses are opaque
 * identity values, never pointers into the next frame. */
enum { ACTORS_pacing=128 };
typedef struct { unsigned actor,model; uint16_t start,count; } Actor_pacing;
typedef struct {
    Actor_pacing items[2][ACTORS_pacing];
    uint8_t heads[128],links[ACTORS_pacing];
    unsigned used[2],bank,serial,usable,active,matched,rejected,sprite;
    unsigned gem,gem_candidates,gem_pairs,gem_moving;
    Point_motion alternate[TRACK_motion];
    uint16_t slot[TRACK_motion];
    /* Zero is unmatched, one quarter-pixel and two whole-pixel units. */
    uint8_t scale[4096];
    uint16_t owner[4096];
    unsigned shared,conflicts;
} Objects_pacing;
static inline Point_motion *bank_pacing(Objects_pacing *o,Track_motion *t,unsigned bank){
    return bank?o->alternate:t->last;
}
static inline unsigned bucket_actor_native(unsigned actor){
    return (actor*2654435769u)>>25;
}
static inline void reset_objects_pacing(Objects_pacing *o,Track_motion *t,unsigned serial){
    o->bank^=1;
    o->used[o->bank]=o->active=0;
    o->usable=serial-o->serial==1;
    o->serial=serial;
    if(o->usable){
        memset(o->heads,0,sizeof o->heads);
        unsigned prev=1-o->bank;
        for(unsigned i=0;i<o->used[prev];i++){
            unsigned k=bucket_actor_native(o->items[prev][i].actor);
            o->links[i]=o->heads[k];
            o->heads[k]=i+1;
        }
    }
    t->valid=1;
}
#ifdef X_measure_GEM_MOTION
#include "lab_measure/gem.h"
#endif
static inline void end_actor_pacing(Objects_pacing *o,Track_motion *t){
    if(!o->active)return;
    Actor_pacing *cur=&o->items[o->bank][o->active-1];
    o->active=0;
    if(t->count>TRACK_motion)return;
    unsigned n=t->count-cur->start;
    cur->count=n;
    if(!n || !o->usable)return;
    o->gem_candidates+=o->gem;
    unsigned prev=1-o->bank;
    const Actor_pacing *old=NULL;
    /* A hash hit alone is insufficient. Retain full identity and
     * duplicate rejection, even when the draw order changes. */
    for(unsigned id=o->heads[bucket_actor_native(cur->actor)];id;id=o->links[id-1]){
        const Actor_pacing *a=&o->items[prev][id-1];
        if(a->actor==cur->actor && a->model==cur->model && a->count==n){
            if(old){++o->rejected;return;}
            old=a;
        }
    }
    if(!old){++o->rejected;return;}
    const Point_motion *a=bank_pacing(o,t,prev)+old->start,*b=bank_pacing(o,t,o->bank)+cur->start;
#ifdef X_matched_MATCHED_ACTOR
    X_matched_MATCHED_ACTOR(o,cur,old);
#endif
    ++o->matched;
    o->gem_pairs+=o->gem;
#ifdef X_measure_GEM_MOTION
    int gx=0,gy=0;
    int unified=o->gem && !o->sprite && gemShift_measure(a,b,n,&gx,&gy);
#endif
    unsigned moving=0;
    for(unsigned i=0;i<n;i++){
        unsigned k=o->slot[cur->start+i];
        if(k>=4096)continue;
        int dx=a[i].x-b[i].x,dy=a[i].y-b[i].y;
#ifdef X_measure_GEM_MOTION
        if(unified){dx=gx;dy=gy;}
#endif
        if(!o->owner[k])continue;
        /* A fast peripheral vertex must not discard the entire statue.
         * Select the finest signed byte scale for this corner only. */
        unsigned ax=dx<0?-dx:dx,ay=dy<0?-dy:dy;
        unsigned peak=ax>ay?ax:ay;
        if(peak>504){o->owner[k]=o->scale[k]=0;continue;}
        unsigned scale=peak<=127?1:peak<=252?3:2;
        int step=scale==1?1:scale==3?2:4;
        dx=(dx+(dx<0?-step/2:step/2))/step;
        dy=(dy+(dy<0?-step/2:step/2))/step;
        /* Repeated points on a seam are common. Reuse the first verified
         * displacement only when the same model agrees within half a pixel.
         * Never mix scales or let a later point revive a disputed slot. */
        if(o->scale[k]){
            int tol=scale==1?2:0;
            if(o->scale[k]!=scale || (int8_t)t->delta[k]-dx>tol || dx-(int8_t)t->delta[k]>tol ||
               (int8_t)(t->delta[k]>>8)-dy>tol || dy-(int8_t)(t->delta[k]>>8)>tol){
                o->scale[k]=o->owner[k]=0;
                ++o->conflicts;
            }else ++o->shared;
            continue;
        }
        o->scale[k]=scale;
        t->delta[k]=(uint8_t)dx|((unsigned)(uint8_t)dy<<8);
        moving|=t->delta[k];
    }
    o->gem_moving+=o->gem && moving;
}
static inline void actor_pacing(Objects_pacing *o,Track_motion *t,unsigned actor,unsigned model){
    end_actor_pacing(o,t);
    o->gem=0;
    unsigned *used=&o->used[o->bank];
    if(!actor || !model || *used==ACTORS_pacing || t->count>=TRACK_motion)return;
    o->items[o->bank][*used]=(Actor_pacing){actor,model,t->count,0};
    o->active=++*used;
}
static inline void point_pacing(Objects_pacing *o,Track_motion *t,unsigned slot,unsigned xy,unsigned fx,unsigned fy,int fresh){
    if(slot<4096){
        if(fresh){o->scale[slot]=0;o->owner[slot]=o->active;t->delta[slot]=0;}
        else if(o->owner[slot]!=o->active){
            o->owner[slot]=o->scale[slot]=0;
            ++o->conflicts;
        }
    }
    if(!o->active || t->count>=TRACK_motion){if(t->count==TRACK_motion)++t->count;return;}
    int x=(int16_t)xy*4+(int)(((fx&65535)+8192)>>14);
    int y=(int16_t)(xy>>16)*4+(int)(((fy&65535)+8192)>>14);
    o->slot[t->count]=slot;
    bank_pacing(o,t,o->bank)[t->count++]=(Point_motion){x,y};
}
static inline int menu_pad(unsigned state){return state==2 || state==3;}
enum { GLYPH_POINTS_pad=8192 };
typedef struct {
    Actor_pacing items[2][256];
    Point_motion point[2][GLYPH_POINTS_pad];
    uint16_t heads[256],links[256];
    unsigned populated;
    uint32_t key[8192];
    uint16_t delta[8192];
    unsigned used[2],bank,active,count,state,usable,serial,matched,rejected,overflow;
} Glyphs_pad;
/* Transient textured quads. Logical emit slots are identities only. */
enum { QUADS_native=249, FIRST_QUAD_native=7, BAND_native=0x218 };
typedef struct { unsigned src,slot,kind,xy[4],clut,page,valid; } Quad_native;
typedef struct {
    Quad_native item[2][QUADS_native];
    unsigned bank,count[2],next,slot,kind,matched,moving,bands,saturated;
} Effects_native;
typedef struct {
    Track_motion model[3];
    unsigned disabled_native,requested_off_native,pose_off_native;
    Effects_native effects;
    Objects_pacing objects[2];
    /* Sprite meshes include small world objects and the 3D pause lettering. */
    Glyphs_pad sprites;
    unsigned sprite_lo,sprite_hi;
    Camera_motion pose;
    unsigned serial,sky_lo,sky_hi;
} History_motion;
static inline void start_motion(Track_motion *t,unsigned serial){
    t->previous=t->count;
    t->valid=t->serial+1u==serial && t->previous && t->previous<=TRACK_motion;
    t->serial=serial;
    t->count=0;
}
/* Model draws transform their source points in sequence before the OT is
 * sorted. Never pair by packet index. Drop an entire producer on a count
 * change, a large displacement, a missed frame or a truncated sequence. */
static inline void track_motion(Track_motion *t,unsigned slot,unsigned xy,unsigned fx,unsigned fy,int fresh){
    if(t->count>=TRACK_motion){t->valid=0;t->count=TRACK_motion+1;return;}
    int x=(int16_t)xy*4+(int)(((fx&65535)+8192)>>14);
    int y=(int16_t)(xy>>16)*4+(int)(((fy&65535)+8192)>>14);
    Point_motion *before=t->last+t->count++;
    int dx=before->x-x,dy=before->y-y;
    before->x=(int16_t)x;before->y=(int16_t)y;
    if(!t->valid)return;
    if((unsigned)(dx+96)>192 || (unsigned)(dy+96)>192){t->valid=0;return;}
    /* Ambiguous projections cannot give two faces different offsets. */
    uint16_t delta=(uint8_t)dx|((unsigned)(uint8_t)dy<<8);
    if(slot<4096)t->delta[slot]=fresh || t->delta[slot]==delta?delta:0;
}
