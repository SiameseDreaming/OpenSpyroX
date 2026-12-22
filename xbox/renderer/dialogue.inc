/* Dialogue has a fixed camera and animated sprite text. Only reuse the
 * previous page's glyphs when the conversation and selection still match. */
static unsigned page_timing(void){
    return (title_word(0x800777f4u)&255u) |
        ((title_word(0x800777f8u)&255u)<<8) |
        ((title_word(0x800777f0u)&255u)<<16);
}
#include "geometry.h"
#include "history.h"
#include "channel.inc"
#define draw_actor_pacing normalActor_world
#define page_pad original_page_timing
#define sprite_pass_pacing original_sprite_timing
#include "../native_actor.inc"
#undef sprite_pass_pacing
#undef page_pad
#undef draw_actor_pacing
#include "gem.h"
extern unsigned padLayer_world;
void draw_actor_pacing(unsigned producer,unsigned entry){
    channel_render(producer,entry);
    normalActor_world(producer,entry);
    if(producer>=PRIMARY_live && producer<=SECONDARY_live &&
       precision_live.producer==producer && !precision_live.motion.disabled_native){
        unsigned l=producer-PRIMARY_live;
        Objects_pacing *o=precision_live.motion.objects+l;
        if(o->active){
            unsigned i=o->active-1;
            unsigned a=o->items[o->bank][i].actor;
            ActorMeta_render m={0};
            if(!(a&3) && a-0x80000000u<=0x200000u-0x58u){
                m.type=title_word(a+0x34)>>16;
                m.anim=title_word(a+0x3c)&255;
                m.mode=title_word(a+0x48)&255;
                m.charge=!!(title_word(a+0x18)&0x20000);
            }
            meta_render[l][i]=m;
            tags_sample[l][i]=(GemTag_sample){o->gem?o->items[o->bank][i].actor:0,o->serial};
        }
    }
    padLayer_world=0;
    if(entry-0x800712f4u<=0xc00u-56u && !((entry-0x800712f4u)%56u)){
        unsigned actor=title_word(entry+52);
        if(!(actor&3) && actor-0x80000000u<=0x200000u-0x58u &&
           title_word(actor+0x34)>>16==331)padLayer_world=producer;
    }
}
static inline unsigned page_pad(unsigned state){
    return state==12?page_timing():original_page_timing(state);
}
static unsigned passes_timing,matched_timing,rejected_timing;
static void close_pause(void);
void sprite_pass_pacing(int begin){
    if(!begin)close_pause();
    static unsigned last_page,first_serial,have_first,prior_matches,prior_rejects;
    if(precision_live.motion.disabled_native)return;
    if(!begin){
        Glyphs_pad *g=&precision_live.motion.sprites;
        original_sprite_timing(0);
        if(precision_live.motion.sprite_hi && g->state==12){
            ++passes_timing;matched_timing+=g->matched-prior_matches;rejected_timing+=g->rejected-prior_rejects;
        }
        return;
    }
    unsigned state=title_word(0x800757d8u);
    if(state!=12 && state!=11){original_sprite_timing(1);return;}
    unsigned page=state==11?title_word(0x80078d00):page_timing();
    int live=state==11 || balloon_live(12,title_word(0x80075714u),title_word(0x800777e8u));
    /* ComposeFrameScene submits world sprites first. Only the second
     * queue holds dialogue. Rotating history twice discards the last
     * frame and matches text against world sprites instead. */
    History_motion *h=&precision_live.motion;
    if(!live || !have_first || first_serial!=h->serial){
        first_serial=h->serial;have_first=live;
        h->sprite_hi=h->sprite_lo=0;
        return;
    }
    have_first=0;
    prior_matches=h->sprites.matched;
    prior_rejects=h->sprites.rejected;
    sprite_begin_pacing(title_word(0x800757b0u),state);
    if(last_page!=page)precision_live.motion.sprites.usable=0;
    last_page=page;
}
Bank_pause pickup_pause[2];
unsigned bank_pause;
static Pickup_pause *active_pause;
static void close_pause(void){
    if(active_pause)active_pause->end=title_word(0x800757b0u);
    active_pause=NULL;
}
void spriteCursor_pause(unsigned actor,unsigned model){
    close_pause();
    Bank_pause *b=pickup_pause+bank_pause;
    if(!enabled_world || !model || b->used>=64 || (actor&3) ||
       actor-0x80000000u>0x200000-88 || (title_word(actor+52)>>16)-83u>=5)return;
    unsigned cursor=title_word(0x800757b0u);
    if(cursor-0x80200000u>=0x100000u || title_word(0x800757d8u))return;
    active_pause=b->item+b->used++;
    *active_pause=(Pickup_pause){actor,model,cursor,cursor,b->n,0};
}
static int16_t read16_291(const uint8_t *p){int16_t x;memcpy(&x,p,2);return x;}
static int32_t read32_291(const uint8_t *p){int32_t x;memcpy(&x,p,4);return x;}
// Apply the live model matrix before screen quantization. Sprite vertices
// use twice the terrain depth units. Retain integer XY only as packet keys.
void vertexGem_pause(const uint8_t *p){
    Bank_pause *b=pickup_pause+bank_pause;
    if(!active_pause || !p || b->n>=1024)return;
    unsigned xy=read32_291(p+46);
    Corner_pause *v=b->point+b->n++;
    active_pause->count++;
    memcpy(v->local,p,6);v->xy=xy;
    float a[3];
    for(int row=0;row<3;row++){
        float dot=0;
        for(int k=0;k<3;k++)dot+=read16_291(p+96+6*row+2*k)*(float)v->local[k];
        a[row]=read32_291(p+116+4*row)+dot/4096.f;
    }
    float h=(uint16_t)read16_291(p+200);
    float f=a[2]>h*.5f?h/a[2]:2.f;
    v->x=read32_291(p+192)+a[0]*f-.5f;
    v->y=read32_291(p+196)+a[1]*f-.5f;
    v->z=a[2]*.5f;
    if(__builtin_fabsf(v->x-(int16_t)xy)>2.f || __builtin_fabsf(v->y-(int16_t)(xy>>16))>2.f){
        v->x=(int16_t)xy;v->y=(int16_t)(xy>>16);
    }
}
