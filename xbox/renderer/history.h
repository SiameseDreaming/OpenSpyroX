#pragma once
typedef struct { unsigned level,layer,model,draws,vertices,paired,remapped,gems,type,anim,mode,charge,noPrior,changed,unmapped,wide,tooFast; } Model_pause;
extern Model_pause models_pause[1025];
typedef struct {unsigned type,anim,mode,charge;} ActorMeta_render;
extern ActorMeta_render meta_render[2][128];
#include "track.h"
#ifdef WORKER_pause
ActorMeta_render meta_render[2][128];

Geometry_pause geo_pause[3];
Outer_pause outer_pause[128];
unsigned localStats_pause[3];
static uint16_t lastDepth_pause[3][2][TRACK_motion];
static inline void begin_pause(unsigned l){
#ifdef X_matched_MATCHED_ACTOR
    precisionLayer_pause=l;
    if(l<2)memset(starts_pause[l],0,sizeof starts_pause[l]);
#endif
    Geometry_pause *g=geo_pause+l;
    if(l<2){
        unsigned bank=precision_live.motion.objects[l].bank;
        memset(channels_render[l][bank],0,sizeof channels_render[l][bank]);
    }
    g->actors=g->current=g->count=0;
    if(l==2)memset(outer_pause,0,sizeof outer_pause);
}
// Reuse the transform's 12 fractional bits before GTE rounding.
// The old XY remains a lookup key only, never the projected position.
static inline void native_pause(unsigned layer,unsigned slot,unsigned xy,int fresh,
                             const int *camera,const uint8_t *p){
    unsigned l=layer-PRIMARY_live;
    Geometry_pause *g=geo_pause+l;
    if(slot<4096 && fresh)g->head[slot]=0;
    if(g->count>=TRACK_motion)return;
    unsigned index=g->count++;
    Vertex_pause *v=g->vertices+index;
    v->depth=0;v->matched=0;
    Track_motion *t=precision_live.motion.model+l;
    unsigned bank=l==2?t->serial&1:precision_live.motion.objects[l].bank;
    if(l<2 && g->current && channels_render[l][bank][g->current-1].track)
        poses_render[l][bank][index].z=0;
    if(!precision_live.motion.disabled_native)lastDepth_pause[l][bank][index]=0;
    if((slot>=4096 && l!=2) || !camera || !p || camera[2]<=0)return;
    unsigned short h;int ox,oy;
    memcpy(&h,p+200,2);memcpy(&ox,p+192,4);memcpy(&oy,p+196,4);
    float f=(float)h/camera[2];
    float x=(camera[0]*f+ox-(int16_t)xy-.5f)*256.f;
    float y=(camera[1]*f+oy-(int16_t)(xy>>16)-.5f)*256.f;
    if(__builtin_fabsf(x)>512 || __builtin_fabsf(y)>512)return;
    if(slot>=4096){
        unsigned depth=(unsigned)camera[2]>>14;
        if(depth>65 && depth<65536 && !point_key_live(xy))outside_pause(xy,(int)x,(int)y,depth);
        return;
    }
    unsigned z=modelZ_world[l][slot];
    if(!z)return;
    v->x=(int)x;v->y=(int)y;v->owner=g->current;
    if(l<2 && g->current && channels_render[l][bank][g->current-1].track){
        v->depth=z;
        savePose_render(l,bank,index,xy,v);
    }
    v->depth=z;v->link=g->head[slot];g->head[slot]=index+1;
    if(precision_live.motion.disabled_native || index!=t->count)return;
    lastDepth_pause[l][bank][index]=z;
}
Model_pause models_pause[1025];
typedef struct { int16_t x,y,z; } Local_pause;
// Intern exact signed local XYZ triples, independent of camera and material.
// Slots referenced by either live frame are pinned. An overflowing set
// returns zero (unavailable for remapping), never an approximate match.
typedef struct {Local_pause xyz;uint16_t stamp;} LocalEntry_pause;
static LocalEntry_pause pool_pause[8192];
static uint16_t local_pause[3][2][TRACK_motion];
static inline uint16_t intern_pause(const uint8_t *v,unsigned serial){
    Local_pause p;memcpy(&p,v,6);
    // Mix all signed components independently. The old polynomial collided
    // on regularly spaced vertices. Keep live references stable across both sets.
    unsigned hash=(unsigned)p.x*0x9e3779b1u ^ (unsigned)p.y*0x85ebca77u ^ (unsigned)p.z*0xc2b2ae3du;
    hash^=hash>>16;
    unsigned freeSlot=8192;
    for(unsigned probe=0;probe<2;probe++){
        unsigned base=((hash>>(probe*11))&2047)*4;
        for(unsigned i=base;i<base+4;i++){
            LocalEntry_pause *e=pool_pause+i;
            if(e->xyz.x==p.x && e->xyz.y==p.y && e->xyz.z==p.z){
                e->stamp=serial;localStats_pause[0]++;return i+1;
            }
            if((uint16_t)(serial-e->stamp)>1)freeSlot=i;
        }
        // Check the alternate set before inserting when a slot aged out.
        if(freeSlot!=8192 && probe==0){
            unsigned alt=((hash>>11)&2047)*4;
            for(unsigned i=alt;i<alt+4;i++){
                LocalEntry_pause *e=pool_pause+i;
                if((uint16_t)(serial-e->stamp)<=1 && e->xyz.x==p.x && e->xyz.y==p.y && e->xyz.z==p.z){
                    e->stamp=serial;localStats_pause[0]++;return i+1;
                }
            }
            break;
        }
    }
    if(freeSlot==8192){localStats_pause[2]++;return 0;}
    pool_pause[freeSlot]=(LocalEntry_pause){p,serial};localStats_pause[1]++;return freeSlot+1;
}
static Point_motion player_pause[TRACK_motion];
static uint16_t slots_pause[TRACK_motion];
static unsigned valid_pause;
static inline void remember_pause(unsigned l,Track_motion *t,unsigned slot,const uint8_t *v){
    if(t->count>=TRACK_motion || !v)return;
    unsigned bank=l==2?t->serial&1:precision_live.motion.objects[l].bank;
    // Verify all six bytes before reusing an ordinal across draw-list changes.
    unsigned serial=precision_live.motion.serial+2;
    unsigned id=local_pause[l][!bank][t->count];
    if(id && (uint16_t)(serial-pool_pause[id-1].stamp)<=1 &&
       !__builtin_memcmp(&pool_pause[id-1].xyz,v,6)){
        pool_pause[id-1].stamp=serial;
        localStats_pause[0]++;
    }else id=intern_pause(v,serial);
    local_pause[l][bank][t->count]=id;
    if(l==2){
        if(!t->count)valid_pause=t->valid;
        slots_pause[t->count]=slot;
    }
}
// Ordinals survive animation. For changed spans accept only unique local
// positions nearby, never another actor's projection or an arbitrary index.
static int match_pause(const uint16_t *a,unsigned n,const uint16_t *b,unsigned m,unsigned i){
    if(n==m)return i; // Stable topology keeps local vertex indices across poses.
    if(!b[i])return -1;
    int hit=-1;
    for(unsigned j=i>4?i-4:0;j<n && j<=i+4;j++)
        if(b[i] && a[j]==b[i]){
            if(hit>=0)return n==m?(int)i:-1;
            hit=j;
        }
    return hit>=0?hit:n==m?(int)i:-1;
}
static Model_pause *stats_pause(unsigned l,unsigned model){
    unsigned level=precision_live.motion.pose.level;
    unsigned h=((model+level*31+l)*2654435769u)>>22;
    for(unsigned i=0;i<32;i++,h=(h+1)&1023){
        Model_pause *r=models_pause+h;
        if(!r->draws || (r->model==model && r->layer==l+2 && r->level==level)){
            r->model=model;r->level=level;r->layer=l+2;return r;
        }
    }
    return models_pause+1024;
}
static void finish_pause(unsigned layer){
    History_motion *h=&precision_live.motion;
    if(!layer || h->disabled_native)return;
    unsigned l=layer-PRIMARY_live;
    Track_motion *t=h->model+l;
    Objects_pacing *o=l<2?h->objects+l:NULL;
    unsigned bank=o?o->bank:t->serial&1;
    if(!o)t->valid=t->count && t->count<=TRACK_motion && valid_pause;
    for(unsigned k=0;k<(o?o->used[bank]:1);k++){
        Actor_pacing player={0,0,0,t->count};
        Actor_pacing *cur=o?&o->items[bank][k]:&player;
        Model_pause *r=stats_pause(l,cur->model);
        if(o){
            ActorMeta_render m=meta_render[l][k];
            r->type=m.type;r->anim=m.anim;r->mode=m.mode;r->charge+=m.charge;
        }
        r->draws++;r->vertices+=cur->count;
        if(!cur->count || cur->start+cur->count>TRACK_motion)continue;
        unsigned start=0,n=t->previous;
        if(o){
            if(!o->usable)continue;
#ifdef X_matched_MATCHED_ACTOR
            if(starts_pause[l][k]){
                start=starts_pause[l][k]-1;
                n=cur->count;
            }else
#endif
            {
            const Actor_pacing *old=NULL;
            for(unsigned id=o->heads[bucket_actor_native(cur->actor)];id;id=o->links[id-1]){
                Actor_pacing *q=&o->items[!bank][id-1];
                if(q->actor==cur->actor && q->model==cur->model){
                    if(old){old=NULL;break;}
                    old=q;
                }
            }
            if(!old || !old->count){r->noPrior++;continue;}
            start=old->start;n=old->count;r->changed+=n!=cur->count;
            }
        }else if(!t->valid)continue;
        Point_motion *a=(o?bank_pacing(o,t,!bank):player_pause)+start;
        Point_motion *b=(o?bank_pacing(o,t,bank):t->last)+cur->start;
        for(unsigned i=0;i<cur->count;i++){
            unsigned s=o?o->slot[cur->start+i]:slots_pause[i];
            if(s>=4096)continue;
            int j=match_pause(local_pause[l][!bank]+start,n,local_pause[l][bank]+cur->start,cur->count,i);
            if(j<0){r->unmapped++;continue;}
            // Equal topologies with no usable projected vertex already have
            // a verified legacy delta from end_actor_pacing. Do not rebuild it.
            if(o && n==cur->count && (t->count!=geo_pause[l].count ||
               !geo_pause[l].vertices[cur->start+i].depth)){
                if(o->owner[s]==k+1)r->paired+=!!o->scale[s];
                continue;
            }
            int dx=a[j].x-b[i].x,dy=a[j].y-b[i].y;
            if(t->count==geo_pause[l].count && cur->start+i<t->count){
                Vertex_pause *v=geo_pause[l].vertices+cur->start+i;
                unsigned prior=lastDepth_pause[l][!bank][start+j];
                if((!o || v->owner==k+1) && v->depth && prior){
                    int mx=dx,my=dy;
                    if((dx || dy) && prior!=v->depth){
                        float weight=2.f*prior/(v->depth+prior);
                        mx=(int)(dx*weight);my=(int)(dy*weight);
                    }
                    if((unsigned)(mx+127)<=254 && (unsigned)(my+127)<=254){
                        v->delta=(uint8_t)mx|((unsigned)(uint8_t)my<<8);v->matched=1;
                    }else if(o && !o->sprite && n==cur->count && v->owner &&
                             (unsigned)(dx+1008)<=2016 && (unsigned)(dy+1008)<=2016 &&
                             (unsigned)(mx+1008)<=2016 && (unsigned)(my+1008)<=2016){
                        // Preserve wider motion by source vertex even if the
                        // shared screen slot rejected the actor displacement.
                        int peak=__builtin_abs(mx)>__builtin_abs(my)?__builtin_abs(mx):__builtin_abs(my);
                        int step=peak<=252?2:peak<=504?4:8;
                        mx=(mx+(mx<0?-step/2:step/2))/step;
                        my=(my+(my<0?-step/2:step/2))/step;
                        v->delta=(uint8_t)mx|((unsigned)(uint8_t)my<<8);
                        v->matched=step;r->wide++;
                    }else if(o)r->tooFast++;
                }
            }
            if(o && o->owner[s]!=k+1)continue;
            if(o && n==cur->count && (unsigned)j==i){r->paired+=!!o->scale[s];continue;}
            if((unsigned)(dx+127)>254 || (unsigned)(dy+127)>254)continue;
            t->delta[s]=(uint8_t)dx|((unsigned)(uint8_t)dy<<8);
            if(o)o->scale[s]=1;
            r->paired++;r->remapped+=(unsigned)j!=i;
        }
    }
    if(o && geo_pause[l].actors && channels_render[l][bank][0].scene)
        finishTrack_render(l,o,&geo_pause[l]);
    if(!o && t->count<=TRACK_motion)memcpy(player_pause,t->last,t->count*sizeof(Point_motion));
}
#endif
