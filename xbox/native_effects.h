#pragma once
_Static_assert(QUADS_native+FIRST_QUAD_native<=256,"OT tag range");
/* All addresses here are numeric identities. The original checked stores
 * still emit the packet. We only inspect the validated, expanded copy. */
static inline void begin_draw_native(History_motion *h){
    ++h->serial;
    h->disabled_native=h->requested_off_native;
    Effects_native *e=&h->effects;
    e->bank^=1;
    e->count[e->bank]=e->next=0;
    h->sprite_lo=h->sprite_hi=h->sprites.active=0;
    h->sky_lo=h->sky_hi=0;
}
static inline void emit_end_native(unsigned cursor){
    Effects_native *e=&precision_live.motion.effects;
    unsigned src=e->next;
    e->next=0;
    if(!src || cursor-src!=40 || ((cursor-1)^src)>=0x80000u)return;
    unsigned n=e->count[e->bank];
    if(n==QUADS_native){++e->saturated;return;}
    Quad_native *q=e->item[e->bank]+n;
    /* An arena wrap is also a boundary for the monotone source search. */
    if(n && (q[-1].src>=src || q[-1].slot>=e->slot))return;
    q->src=src;q->slot=e->slot;q->kind=e->kind;q->valid=0;
    e->count[e->bank]=n+1;
}
static inline void emit_begin_native(unsigned slot,unsigned kind,unsigned cursor){
    if(precision_live.motion.disabled_native)return;
    Effects_native *e=&precision_live.motion.effects;
    if(e->next)emit_end_native(cursor);
    unsigned cls=kind>>8;
    if((cls!=2 && cls!=3 && cls!=5 && cls!=6) || (slot|cursor)&3 ||
       slot-0x80000000u>0x200000u-32 || cursor-0x80200000u>0x100000u-40)return;
    e->next=cursor;e->slot=slot;e->kind=kind;
}
static inline unsigned effect_tag_native(const Effects_native *e,unsigned src){
    unsigned lo=0,hi=e->count[e->bank];
    const Quad_native *q=e->item[e->bank];
    if(!hi || src<q->src || src>q[hi-1].src)return 0;
    while(lo<hi){
        unsigned mid=(lo+hi)/2;
        if(q[mid].src<src)lo=mid+1;
        else if(q[mid].src>src)hi=mid;
        else return FIRST_QUAD_native+mid;
    }
    return 0;
}
static inline unsigned read_effect_native(const void *wire,unsigned word){
    unsigned x;
    memcpy(&x,(const uint8_t *)wire+4*word,sizeof x);
    return x;
}
static inline int effect_packet_native(Effects_native *e,unsigned layer,const void *wire,uint16_t *delta){
    unsigned id=layer-FIRST_QUAD_native;
    if(id>=e->count[e->bank])return 0;
    Quad_native *q=e->item[e->bank]+id;
    if(q->valid){q->valid=2;return 0;}
    q->clut=read_effect_native(wire,2);
    q->page=read_effect_native(wire,5);
    for(unsigned j=0;j<4;j++)q->xy[j]=read_effect_native(wire,1+3*j);
    q->valid=1;
    unsigned prev=e->bank^1u,lo=0,hi=e->count[prev];
    const Quad_native *a=e->item[prev];
    if(id<hi && a[id].slot==q->slot)lo=id;
    else while(lo<hi){
        unsigned mid=(lo+hi)/2;
        if(a[mid].slot<q->slot)lo=mid+1;else hi=mid;
    }
    if(lo>=e->count[prev])return 0;
    a+=lo;
    if(a->slot!=q->slot || a->kind!=q->kind || a->valid!=1 ||
       a->clut!=q->clut || a->page!=q->page)return 0;
    unsigned moved=0;
    for(unsigned j=0;j<4;j++){
        int dx=(int16_t)a->xy[j]-(int16_t)q->xy[j];
        int dy=(int16_t)(a->xy[j]>>16)-(int16_t)(q->xy[j]>>16);
        if((unsigned)(dx+72)>144 || (unsigned)(dy+72)>144)return 0;
        delta[j]=(uint8_t)dx|((uint16_t)(uint8_t)dy<<8);
        moved|=delta[j];
    }
    ++e->matched;
    if(!moved)return 0;
    ++e->moving;
    e->bands+=q->kind==BAND_native;
    return 1;
}
