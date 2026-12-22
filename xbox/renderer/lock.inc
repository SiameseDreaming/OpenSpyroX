unsigned effect_pause[3];
#include "gem.h"
Frozen_pause frozenGem_pause[1024];
static uint16_t group_pause[64];
GemTag_sample tags_sample[2][ACTORS_pacing];
GemMotion_sample gems_sample[2*ACTORS_pacing+1];
uint16_t gemFace_sample[PRECISION_SLOTS_live];
unsigned gemCount_sample,gemStats_sample[6];
static unsigned short group_sample[2][ACTORS_pacing];
static void resetGems_sample(void){
    gemCount_sample=0;
    memset(group_pause,0,sizeof group_pause);
    memset(group_sample,0,sizeof group_sample);
    memset(gemStats_sample,0,sizeof gemStats_sample);
}
static int shift_sample(Objects_pacing *o,Track_motion *track,Actor_pacing *cur,GemMotion_sample *g){
    if(!o->usable || !cur->count || cur->start+cur->count>TRACK_motion)return 0;
    unsigned prev=1-o->bank;
    Actor_pacing *old=NULL;
    for(unsigned i=o->heads[bucket_actor_native(cur->actor)];i;i=o->links[i-1]){
        Actor_pacing *candidate=&o->items[prev][i-1];
        if(candidate->actor!=cur->actor || candidate->model!=cur->model || candidate->count!=cur->count)continue;
        if(old)return 0;
        old=candidate;
    }
    if(!old || old->start+old->count>TRACK_motion)return 0;
    Point_motion *a=bank_pacing(o,track,prev)+old->start,*b=bank_pacing(o,track,o->bank)+cur->start;
    int dx=0,dy=0;
    for(unsigned i=0;i<cur->count;i++){
        dx+=a[i].x-b[i].x;dy+=a[i].y-b[i].y;
    }
    // Disallow camera cuts. Quarter pixels times one half for the midpoint.
    int limit=504*cur->count;
    if(dx< -limit || dx>limit || dy< -limit || dy>limit)return 0;
    g->dx=dx/(8.f*cur->count);g->dy=dy/(8.f*cur->count);
    return 1;
}
static void lock_sample(unsigned id,unsigned layer,const int *slots,unsigned count,unsigned op){
    gemFace_sample[id]=0;
    if(precision_live.motion.disabled_native || layer<PRIMARY_live || layer>SECONDARY_live)return;
    unsigned l=layer-PRIMARY_live;
    Objects_pacing *o=precision_live.motion.objects+l;
    unsigned owner=0;
    for(unsigned i=0;i<count;i++){
        if(slots[i]<0)continue;
        unsigned found=o->owner[slots[i]];
        if(!found)continue;
        if(found>o->used[o->bank] || (owner && owner!=found))return;
        owner=found;
    }
    if(!owner)return;
    --owner;
    Actor_pacing *cur=&o->items[o->bank][owner];
    GemTag_sample tag=tags_sample[l][owner];
    if(!tag.actor || tag.serial!=o->serial || tag.actor!=cur->actor)return;
    unsigned group=group_sample[l][owner];
    if(!group){
        // Primary and secondary material lists may refer to the same pickup.
        for(group=1;group<=gemCount_sample;group++)if(gems_sample[group].actor==cur->actor)break;
        if(group>gemCount_sample){
            if(gemCount_sample==2*ACTORS_pacing)return;
            gems_sample[++gemCount_sample]=(GemMotion_sample){.actor=cur->actor};
        }
        group_sample[l][owner]=group;
        GemMotion_sample *g=gems_sample+group;
        if(!g->matched)g->matched=shift_sample(o,precision_live.motion.model+l,cur,g);
    }
    gemFace_sample[id]=group;
    gemStats_sample[!!(op&2)]++;
}
// Resolve a copied polygon inside its original model only. Carry native
// subpixel vertices across the park, including a perspective midpoint.
static void pickupFace_pause(unsigned id,unsigned index,unsigned op,const void *wire,uint16_t *z){
    Bank_pause *b=pickup_pause+bank_pause,*prev=pickup_pause+!bank_pause;
    if(index>=b->used)return;
    Pickup_pause *cur=b->item+index,*old=NULL;
    if(!cur->count || cur->first+cur->count>b->n)return;
    if(prev->level==b->level)for(unsigned i=0;i<prev->used;i++){
        Pickup_pause *p=prev->item+i;
        if(p->actor==cur->actor && p->model==cur->model && p->count==cur->count){old=p;break;}
    }
    unsigned group=group_pause[index];
    if(!group){
        if(gemCount_sample>=2*ACTORS_pacing)return;
        group=group_pause[index]=++gemCount_sample;
        gems_sample[group]=(GemMotion_sample){.actor=cur->actor,.matched=!!old};
        for(unsigned i=0;i<cur->count;i++){
            unsigned n=cur->first+i;
            Corner_pause *v=b->point+n;
            Frozen_pause *p=frozenGem_pause+n;
            *p=(Frozen_pause){v->x,v->y,0,0,v->z};
            if(!old)continue;
            Corner_pause *a=prev->point+old->first+i;
            if(memcmp(a->local,v->local,6) || a->z<=0 || v->z<=0 ||
               __builtin_fabsf(a->x-v->x)>126 || __builtin_fabsf(a->y-v->y)>126){
                gems_sample[group].matched=0;continue;
            }
            float f=a->z/(a->z+v->z);
            p->dx=(a->x-v->x)*f;p->dy=(a->y-v->y)*f;p->halfZ=(a->z+v->z)*.5f;
        }
    }
    gemFace_sample[id]=group;gemStats_sample[!!(op&2)]++;
    effect_pause[1]++;
    unsigned step=op==0x20?1:(op&4)?3:2;
    for(unsigned j=0;j<((op&8)?4:3);j++){
        unsigned xy=xy_view(wire,1+j*step),k=cur->first;
        while(k<cur->first+cur->count && b->point[k].xy!=xy)k++;
        unsigned hit=k<cur->first+cur->count;
        if(!hit){effect_pause[2]++;k=cur->first;gems_sample[group].matched=0;}
        float depth=b->point[k].z;
        z[j]=depth>0 && depth<65535?(unsigned)(depth+.5f):0;
        precision_live.packet_z[id][j]=hit?k+1:0;
    }
}
