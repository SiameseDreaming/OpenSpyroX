#pragma once
#include "precision_lighting.h"
#include <stdint.h>
#include <string.h>
#include "native_blocks.h"
#include "precision_ring.h"
#include "precision_history.h"
/* Projection belongs to the world under construction. The game waits
 * before submitting that world and can project the next one before the UI
 * consumes the previous capture. Freeze only resolved offsets per record.
 * The UI never reads the live projection table. Spill packets use integers. */
enum { PRECISION_SLOTS_live=16384 };
enum { TERRAIN_live=1, PRIMARY_live=2, SECONDARY_live=3, PLAYER_live=4 };
typedef struct {
    uint32_t first,end,generation;
    uint32_t points[4096];
} ModelMap_live;
typedef struct {
    History_motion motion;
    ModelMap_live model[3];
    unsigned producer;
    uint32_t submitted[3],resolved[3],moved[3];
    unsigned generation;
    uint32_t points[16384];
    /* A projection entry owns its Z until the next world begins. The UI
     * consumes only packet-local depths frozen before the next projection. */
    uint16_t max_precision[16384],depth[16384],packet_z[PRECISION_SLOTS_live][4];
    uint32_t eligible_audio,corrected_audio,missing_audio,guard_audio,flat_audio;
    uint8_t ot[65536];
    uint16_t captured[PRECISION_SLOTS_live][4];
    uint32_t tagged,frozen,changed,spill;
    uint32_t first,end,base,collect,ready;
    uint32_t frames,polys,corners,adjusted;
    struct {unsigned lo,hi,z;} portal[32];
    unsigned portal_count,portal_packets,portal_full,recovered_frame;
    uint16_t sky_depth[65536];
    Ring_sync live_sync,rings_sync[32];
    unsigned extra_sync,fit_sync,fill_sync;
    uint8_t private_precision[PRECISION_SLOTS_live];
    unsigned shared_precision,conflict_precision,planes_precision;
    Lighting_precision lighting;
    /* Offscreen terrain still contributes to clipped polygons. */
    struct { uint32_t xy; uint16_t lo,hi; } outer[2048];
} Precision_live;
extern Precision_live precision_live;
/* The guest bins mean ring depth in 128 world units, adding 64
 * beyond bin 255. Camera reprojection uses four world units per Z.
 * Keep the two opening passes separate and reject arena wraps. */
static inline void portal_frame(unsigned lo,unsigned hi,unsigned bin){
    Precision_live *p=&precision_live;
    if(!bin || bin>2047 || (bin>=256 && bin<320) ||
       lo-0x80200000u>=0x100000u || hi<=lo || ((hi-1)^lo)>=0x80000u || ((lo|hi)&3))return;
    if(p->portal_count>=32){++p->portal_full;return;}
    unsigned i=p->portal_count++;
    p->rings_sync[i]=p->live_sync;
    p->portal[i].lo=lo;p->portal[i].hi=hi;
    p->portal[i].z=bin==2047?0:32*(bin>=320?bin-64:bin)+16;
    p->ready=1;
}
static inline unsigned portal_depth_frame(const Precision_live *p,unsigned src,unsigned bytes){
    for(unsigned i=0;i<p->portal_count;i++)
        if(src>=p->portal[i].lo && src<p->portal[i].hi && bytes<=p->portal[i].hi-src)
            return p->portal[i].z?i+1:0;
    return 0;
}
#include "native_effects.h"
/* The 19-bit XY and 10-bit fraction leave three generation bits.
 * Epoch zero is empty. Reuse a table for seven draws, then scrub before
 * reusing any stamp. Hash the original key to preserve collision order. */
static inline void recycle_native(uint32_t *points,unsigned bytes,unsigned *generation){
    if(*generation==(6u<<19)){zero_audio(points,bytes);*generation=0;}
    else *generation+=1u<<19;
}
static inline unsigned generation_native(const uint32_t *points){
    if(points==precision_live.points)return precision_live.generation;
    for(unsigned i=0;i<3;i++)if(points==precision_live.model[i].points)
        return precision_live.model[i].generation;
    return 0;
}
static inline int empty_native(unsigned v,unsigned key){
    return (v>>29)!=(key>>19);
}
static inline void world_clear_live(void){
    Precision_live *p=&precision_live;
    p->collect=p->ready=p->base=p->first=p->end=0;
}
static inline void precision_reset_live(void){
    world_clear_live();
    precision_live.producer=0;
    for(unsigned i=0;i<3;i++)precision_live.model[i].end=0;
}
static inline void model_begin_live(unsigned layer,unsigned first){
    Precision_live *p=&precision_live;
    p->producer=0;
    if(layer<PRIMARY_live || layer>PLAYER_live)return;
    ModelMap_live *m=&p->model[layer-PRIMARY_live];
    m->end=0;
    if(first-0x80200000u>=0x100000u || (first&3))return;
    recycle_native(m->points,sizeof m->points,&m->generation);
    m->first=first;
    p->producer=layer;
    unsigned i=layer-PRIMARY_live;
    if(p->motion.disabled_native)return;
    start_motion(&p->motion.model[i],p->motion.serial);
    if(i<2)reset_objects_pacing(&p->motion.objects[i],&p->motion.model[i],p->motion.serial);
}
static inline void model_finish_live(unsigned end){
    Precision_live *p=&precision_live;
    if(!p->producer)return;
    ModelMap_live *m=&p->model[p->producer-PRIMARY_live];
    Track_motion *track=&p->motion.model[p->producer-PRIMARY_live];
    if(!p->motion.disabled_native){
        if(p->producer<PLAYER_live)end_actor_pacing(&p->motion.objects[p->producer-PRIMARY_live],track);
        else if(track->count!=track->previous)track->valid=0;
    }
    p->producer=0;
    if(end>m->first && !(end&3) && ((end-1)^m->first)<0x80000u){
        m->end=end;
        /* Level transitions can draw the player without a terrain pass. */
        if(m==&p->model[PLAYER_live-PRIMARY_live])p->ready=1;
    }
}
static inline void precision_begin_live(unsigned first){
    Precision_live *p=&precision_live;
    world_clear_live();
    for(unsigned i=0;i<3;i++){
        ModelMap_live *m=&p->model[i];
        if(m->end>first || ((m->first^first)>=0x80000u))m->end=0;
    }
    if(first-0x80200000u>=0x100000u || (first&3))return;
    recycle_native(p->points,sizeof p->points,&p->generation);
    zero_audio(p->outer,sizeof p->outer);
    p->first=first;
    p->collect=1;
}
static inline void precision_finish_live(unsigned end){
    Precision_live *p=&precision_live;
    if(!p->collect)return;
    p->collect=0;
    /* Looking up can yield no terrain at all. Retain the separately
     * validated model and sky spans without inventing a terrain range. */
    if(end==p->first){p->ready=1;return;}
    if(end<p->first || (end&3) || end-1u-0x80200000u>=0x100000u ||
       ((end-1)^p->first)>=0x80000u)return;
    p->end=end;
    p->ready=1;
    ++p->frames;
}
/* The 19-bit key covers the visible view in both aspect ratios plus a
 * generous guard band. Use a bounded probe and verify the complete key.
 * Two different projections landing on the same pixel mark it ambiguous.
 * Missing, saturated and ambiguous corners retain the integer coordinate. */
static inline unsigned point_key_live(unsigned xy){
    /* Signed halves to biased unsigned coordinates. Borrow out of a
     * negative X is harmless because that entire key fails the mask. */
    unsigned v=(xy^0x80008000u)-0x7f807f00u;
    return (v&0xfe00fc00u)?0:0x80000u|((v>>6)&0x7fc00u)|(v&1023u);
}
/* Depth ambiguity is independent of XY ambiguity. Preserve a valid
 * fractional offset even if multiple surfaces project to the same pixel.
 * A newly inserted key always overwrites the previous generation's Z. */
static inline void point_audio(uint32_t *points,unsigned mask,unsigned xy,unsigned fx,unsigned fy,
                            uint16_t *depth,unsigned z){
    unsigned key=point_key_live(xy);
    if(!key)return;
    unsigned qx=((fx&65535u)+2048u)>>12,qy=((fy&65535u)+2048u)>>12;
    unsigned slot=(key*0x9e3779b1u)>>18;
    key+=generation_native(points);
    unsigned value=(key<<10)|(qy<<5)|qx;
    for(unsigned i=0;i<6;i++){
        unsigned k=(slot+i)&mask;
        unsigned prev=points[k];
        if(empty_native(prev,key)){
            points[k]=value;
            if(depth){
                depth[k]=(uint16_t)z;
                precision_live.max_precision[k]=(uint16_t)z;
            }
            return;
        }
        if(prev>>10==key){
            if(prev!=value && (prev&1023u)!=1023u)points[k]=(key<<10)|1023u;
            /* A fixed bin boundary can split consecutive depths. Bound
             * the full observed range instead, keeping rejection sticky. */
            if(depth && depth[k] && depth[k]!=z){
                unsigned lo=z<depth[k]?z:depth[k];
                unsigned hi=precision_live.max_precision[k];
                if(z>hi)hi=z;
                precision_live.max_precision[k]=hi;
                depth[k]=(hi-lo)*128u<=lo?lo:0;
            }
            return;
        }
    }
}
static inline void put_point_live(uint32_t *points,unsigned mask,unsigned xy,unsigned fx,unsigned fy){
    point_audio(points,mask,xy,fx,fy,points==precision_live.points?precision_live.depth:NULL,0);
}
/* All captured distances are in four world units. Only the distant
 * chunk loop uses sixteen, and the near retry scales inputs by 16.
 * Leave values outside the supported range unresolved, never wrap. */
static inline unsigned distance_precision(unsigned z,unsigned scale){
    if(scale==2)return z<16384?z*4:0;
    return z>>scale;
}
/* Keep the full signed XY outside the packed subpixel window. A zero
 * XY is always in the main table. Never match a clamped projection. */
static inline unsigned outerSlot_precision(const Precision_live *p,unsigned xy,int insert){
    int x=(int16_t)xy,y=(int16_t)(xy>>16);
    if(x<=-1024 || x>=1023 || y<=-1024 || y>=1023)return 2048;
    unsigned slot=(xy*0x9e3779b1u)>>21;
    for(unsigned i=0;i<6;i++){
        unsigned k=(slot+i)&2047;
        if(p->outer[k].xy==xy)return k;
        if(!p->outer[k].xy)return insert?k:2048;
    }
    return 2048;
}
static inline void remember_z_audio(unsigned xy,unsigned fx,unsigned fy,unsigned z){
    Precision_live *p=&precision_live;
    if(!p->collect)return;
    if(point_key_live(xy)){
        point_audio(p->points,16383u,xy,fx,fy,p->depth,z<65535u?z:0);
        return;
    }
    unsigned k=outerSlot_precision(p,xy,1);
    if(k==2048)return;
    if(z>=65535)z=0;
    if(!p->outer[k].xy){
        p->outer[k].xy=xy;
        p->outer[k].lo=p->outer[k].hi=z;
    }else{
        if(z<p->outer[k].lo)p->outer[k].lo=z;
        if(z>p->outer[k].hi)p->outer[k].hi=z;
    }
}
static inline void remember_live(unsigned xy,unsigned fx,unsigned fy){
    remember_z_audio(xy,fx,fy,0);
}
static inline void model_point_live(unsigned xy,unsigned fx,unsigned fy){
    unsigned layer=precision_live.producer;
    if(!layer)return;
    uint32_t *points=precision_live.model[layer-PRIMARY_live].points;
    Track_motion *track=&precision_live.motion.model[layer-PRIMARY_live];
    unsigned key=point_key_live(xy),slot=4096;
    int fresh=0;
    if(key){
        unsigned hash=(key*0x9e3779b1u)>>18;
        key+=precision_live.model[layer-PRIMARY_live].generation;
        for(unsigned i=0;i<6;i++){
            unsigned k=(hash+i)&4095u,prior=points[k];
            if(empty_native(prior,key) || prior>>10==key){
                slot=k;
                fresh=empty_native(prior,key);
                unsigned qx=((fx&65535u)+2048u)>>12,qy=((fy&65535u)+2048u)>>12;
                unsigned value=(key<<10)|(qy<<5)|qx;
                points[k]=fresh || prior==value?value:(key<<10)|1023u;
                break;
            }
        }
    }
    if(precision_live.motion.disabled_native)return;
    if(layer==PLAYER_live)track_motion(track,slot,xy,fx,fy,fresh);
    else point_pacing(&precision_live.motion.objects[layer-PRIMARY_live],track,slot,xy,fx,fy,fresh);
}
static inline unsigned find_audio(const uint32_t *points,unsigned mask,unsigned xy,uint16_t *depth){
    unsigned key=point_key_live(xy);
    if(!key)return 0;
    unsigned slot=(key*0x9e3779b1u)>>18;
    key+=generation_native(points);
    for(unsigned i=0;i<6;i++){
        unsigned k=(slot+i)&mask,v=points[k];
        if(empty_native(v,key))return 0;
        if(v>>10==key){
            unsigned frac=(v+1u)&1023u;
            if(depth)*depth=precision_live.depth[k];
            return frac;
        }
    }
    return 0;
}
static inline unsigned get_point_live(const uint32_t *points,unsigned mask,unsigned xy){
    return find_audio(points,mask,xy,NULL);
}
static inline unsigned fraction_live(unsigned xy){
    return get_point_live(precision_live.points,16383u,xy);
}
#include "precision_glyphs.inc"
static inline unsigned source_live(const Precision_live *p,unsigned src,unsigned words){
    if((src&3) || words>255)return 0;
    unsigned bytes=4*(words+1);
    if(src>=p->motion.sprite_lo && src<p->motion.sprite_hi && bytes<=p->motion.sprite_hi-src)return SPRITE_pacing;
    if(src>=p->motion.sky_lo && src<p->motion.sky_hi && bytes<=p->motion.sky_hi-src)return SKY_motion;
    if(src>=p->first && src<p->end)return bytes<=p->end-src;
    for(unsigned i=0;i<3;i++){
        const ModelMap_live *m=&p->model[i];
        if(src>=m->first && src<m->end && bytes<=m->end-src)return PRIMARY_live+i;
    }
    if(portal_depth_frame(p,src,bytes))return SKY_motion;
    if(words==9)return effect_tag_native(&p->motion.effects,src);
    return 0;
}
/* Carry source ownership through the shim's 64K-word copy, including
 * compound tags, flushes and reuse of the same destination offsets. */
static inline void precision_tag_live(unsigned src,unsigned dst,unsigned pos,unsigned words){
    Precision_live *p=&precision_live;
    if(!p->ready || pos>65534 || words>65534-pos || words>255)return;
    if(!pos)p->base=dst;
    if(!words || !p->base || dst!=p->base+4*pos)return;
    unsigned layer=source_live(p,src,words);
    uint8_t *to=p->ot+pos+2;
    if(layer==SKY_motion){
        unsigned z=portal_depth_frame(p,src,4*(words+1));
        for(unsigned j=0;j<words;j++)p->sky_depth[pos+2+j]=(uint16_t)z;
    }
    /* A dense scene has thousands of small payloads. Constant sizes
     * compile to inline stores on i386, preserving every word of a tag. */
    switch(words){
        case 12:__builtin_memset(to,layer,12);break;
        case 9:__builtin_memset(to,layer,9);break;
        case 8:__builtin_memset(to,layer,8);break;
        case 6:__builtin_memset(to,layer,6);break;
        default:memset(to,layer,words);
    }
}
/* Terrain is immutable during dispatch. Read each complete key and
 * depth pair together, then publish two adjacent results per store.
 * The out-of-line collision path starts at probe 1, never beyond probe 5. */
static __attribute__((noinline)) unsigned tail_texture(const Precision_live *p,unsigned key,unsigned slot){
    for(unsigned i=1;i<6;i++){
        unsigned k=(slot+i)&16383u,v=p->points[k];
        if(empty_native(v,key))return 0;
        if(v>>10==key)return ((unsigned)p->depth[k]<<16)|((v+1)&1023u);
    }
    return 0;
}
static inline __attribute__((always_inline)) unsigned pair_texture(const Precision_live *p,unsigned xy){
    unsigned key=point_key_live(xy);
    if(!key){
        unsigned k=outerSlot_precision(p,xy,0);
        if(k==2048)return 0;
        unsigned lo=p->outer[k].lo,hi=p->outer[k].hi;
        return (hi-lo)*128u<=lo?lo<<16:0;
    }
    unsigned k=(key*0x9e3779b1u)>>18,v=p->points[k];
    key+=p->generation;
    if(__builtin_expect((v>>10)==key,1))
        return ((unsigned)p->depth[k]<<16)|((v+1)&1023u);
    return empty_native(v,key)?0:tail_texture(p,key,k);
}
/* Called once for each accepted canonical packet before publishing it.
 * Slot reuse always invalidates old data, including on HUD and menu draws. */
/* Caller proves slot capacity and a complete canonical polygon. Keep
 * the OT mapping independent of those checks, even on the direct path. */
/* Read directly from the validated wire on the fast path. Crossing
 * store sizes on a just-written capture can block store forwarding. The
 * scalar path passes its canonical payload, with identical word offsets. */
static inline unsigned xy_view(const void *wire,unsigned word){
    unsigned v;
    __builtin_memcpy(&v,(const uint8_t *)wire+word*4,4);
    return v;
}
#include "precision_depth.h"
static inline void precision_polygon_wire(unsigned index,unsigned addr,const void *wire,unsigned op){
    Precision_live *p=&precision_live;
    uint16_t *saved=p->captured[index];
    unsigned off=addr-p->base;
    if(!p->ready || !p->base || off>=262144 || (off&3)){saved[0]=0;return;}
    unsigned stride=(op&4)?3:2,n=(op&8)?4:3;
    unsigned layer=p->ot[off>>2];
    if(__builtin_expect(layer>=FIRST_QUAD_native,0)){
        saved[0]=0;
        if((op&~2u)==0x3cu && !p->motion.disabled_native &&
           effect_packet_native(&p->motion.effects,layer,wire,p->packet_z[index])){
            saved[0]=(SPRITE_pacing<<12)|0x800;
            saved[1]=saved[2]=saved[3]=0;
        }
        return;
    }
    if(layer==SPRITE_pacing){
        saved[0]=SPRITE_pacing<<12;saved[1]=saved[2]=saved[3]=0;
        if(op==0x20)stride=1;
        for(unsigned j=0;j<n;j++)p->packet_z[index][j]=glyph_delta_pacing(xy_view(wire,1+j*stride));
        return;
    }
    /* Flat and Gouraud sky triangles share projected edges. */
    if(layer==SKY_motion){
        unsigned id=p->sky_depth[off>>2];
        unsigned z=id && id<=p->portal_count?p->portal[id-1].z:0;
        saved[0]=(SKY_motion<<12)|(z?0x800:0);saved[1]=saved[2]=saved[3]=0;
        if(z)++p->portal_packets;
        for(unsigned j=0;j<4;j++){
            uint16_t depth=z;
            if(z && j<n){
                unsigned xy=xy_view(wire,1+j*(op==0x20?1:stride));
                Ring_sync *ring=&p->rings_sync[id-1];
                unsigned q=fit_sync(ring,xy,&depth);
                if(!q && ring->q){depth=interior_precision(ring,xy,z);++p->planes_precision;}
                saved[j]|=q;
                p->fit_sync+=q!=0;
            }
            p->packet_z[index][j]=depth;
        }
        return;
    }
    if(layer<TERRAIN_live || layer>PLAYER_live){saved[0]=0;return;}
    if(op==0x20)stride=1;
    const uint32_t *points=layer==TERRAIN_live?p->points:p->model[layer-PRIMARY_live].points;
    unsigned mask=layer==TERRAIN_live?16383u:4095u;
    /* All validated polygons have three points. Only quads read
     * a fourth, and only terrain needs a coverage count. */
    /* All terrain retains Z for motion. UV correction remains opaque-only.
     * Zero marks missing, ambiguous and saturated projections. */
    uint16_t *z=layer==TERRAIN_live?p->packet_z[index]:NULL;
    /* Terrain keeps depth. Reuse its otherwise unused slots for actor
     * offsets, which are never consumed by the perspective UV path. */
    unsigned a,b,c,d=0;
    if(__builtin_expect(!!z,1)){
        p->private_precision[index]=0;
        unsigned aa=pair_texture(p,xy_view(wire,1)),bb=pair_texture(p,xy_view(wire,1+stride));
        unsigned cc=pair_texture(p,xy_view(wire,1+2*stride)),dd=n==4?pair_texture(p,xy_view(wire,1+3*stride)):0;
        z[0]=aa>>16;z[1]=bb>>16;z[2]=cc>>16;z[3]=dd>>16;
        if(op==0x3c && (!z[0] || !z[1] || !z[2] || !z[3])){
            /* Only the texture pass may use a private reconstruction.
             * Mark its corner so the shared motion pass can reconcile it. */
            unsigned k=!z[0]?0:!z[1]?1:!z[2]?2:3;
            if(recover_frame(wire,z)){
                ++p->recovered_frame;
                p->private_precision[index]=k+1;
            }
        }
        a=aa&1023u;b=bb&1023u;c=cc&1023u;d=dd&1023u;
    }else{
#ifndef CAPTURE_MODEL_SLOT_measure
        if(p->motion.disabled_native){
            for(unsigned j=0;j<n;j++)
                saved[j]=(uint16_t)get_point_live(points,mask,xy_view(wire,1+j*stride));
            saved[0]|=(uint16_t)(layer<<12);
            return;
        }
#endif
        const Track_motion *track=&p->motion.model[layer-PRIMARY_live];
        for(unsigned j=0;j<n;j++){
            unsigned xy=xy_view(wire,1+j*stride);
            unsigned key=point_key_live(xy),hash=(key*0x9e3779b1u)>>18;
            /* An unresolved actor corner can still follow camera rotation.
             * Keep a real zero displacement distinct from missing history. */
#ifdef CAPTURE_MODEL_SLOT_measure
            CAPTURE_MODEL_SLOT_measure(j,-1);
#endif
            unsigned q=0,delta=layer==PLAYER_live?0:0x8080;
            if(key)key+=p->model[layer-PRIMARY_live].generation;
            for(unsigned i=0;key && i<6;i++){
                unsigned k=(hash+i)&mask,v=points[k];
                if(empty_native(v,key))break;
                if(v>>10==key){
#ifdef CAPTURE_MODEL_SLOT_measure
                    CAPTURE_MODEL_SLOT_measure(j,k);
#endif
                    q=(v+1u)&1023u;
#ifdef CAPTURE_MODEL_SLOT_measure
                    if(p->motion.disabled_native)break;
#endif
                    if(layer==PLAYER_live){
                        if(track->valid)delta=track->delta[k];
                    }else{
                        unsigned scale=p->motion.objects[layer-PRIMARY_live].scale[k];
                        if(scale)delta=track->delta[k];
                        if(scale==3)q|=0x800u;
                        if(scale==2)q|=0x400u; /* bits 0..9 still hold subpixel XY */
                    }
                    break;
                }
            }
            saved[j]=(uint16_t)q;
            p->packet_z[index][j]=(uint16_t)delta;
        }
        saved[0]|=(uint16_t)(layer<<12);
        return;
    }
    if(n==4)saved[3]=(uint16_t)d;
    saved[0]=(uint16_t)a;saved[1]=(uint16_t)b;saved[2]=(uint16_t)c;
    if(layer==TERRAIN_live){++p->tagged;p->frozen+=(a!=0)+(b!=0)+(c!=0)+(d!=0);}
    saved[0]|=(uint16_t)(layer<<12);
}
static inline void precision_packet_live(unsigned index,unsigned addr,const uint32_t *r){
    if(index>=PRECISION_SLOTS_live){++precision_live.spill;return;}
    unsigned op=r[5],stride=(op&4)?3:2,n=(op&8)?4:3;
    if(op==0x20 && r[4]==4 && r[20]>>24==op){
        precision_polygon_wire(index,addr,r+20,op);return;
    }
    if((op&~14u)!=0x30 || r[4]!=n*stride || r[20]>>24!=op){
        precision_live.captured[index][0]=0;
        return;
    }
    precision_polygon_wire(index,addr,r+20,op);
}
static inline unsigned captured_layer_live(unsigned i){
    return i<PRECISION_SLOTS_live?precision_live.captured[i][0]>>12:0;
}
static inline unsigned terrain_packet_live(unsigned i){
    return captured_layer_live(i)==TERRAIN_live;
}
