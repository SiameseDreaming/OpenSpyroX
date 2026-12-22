/* Project the actual sprite queue, including pages with more than 2048
 * points. All history is worker-owned. Only per-packet deltas cross the park. */
enum { SPRITE_pacing=6 };
static inline unsigned glyph_hash_pad(unsigned xy){return (xy*2654435769u)>>19;}
static inline void finish_glyph_pad(Glyphs_pad *g){
    if(!g->active)return;
    unsigned now=g->bank,prev=now^1u;
    Actor_pacing *cur=&g->items[now][g->active-1];
    g->active=0;
    if(g->count>GLYPH_POINTS_pad)return;
    unsigned n=g->count-cur->start;
    cur->count=n;
    if(!n || !g->usable)return;
    if(!g->populated){zero_audio(g->key,sizeof g->key);g->populated=1;}
    const Actor_pacing *old=NULL;
    /* Previous bank stays immutable. Check all candidates for ambiguity. */
    for(unsigned id=g->heads[(cur->actor*2654435769u)>>24];id;id=g->links[id-1]){
        unsigned i=id-1;
        const Actor_pacing *candidate=&g->items[prev][i];
        if(candidate->actor==cur->actor && candidate->model==cur->model && candidate->count==n){
            if(old){old=NULL;break;}
            old=candidate;
        }
    }
    const Point_motion *b=g->point[now]+cur->start,*a=old?g->point[prev]+old->start:NULL;
    unsigned limit=(menu_pad(g->state) || g->state>=13)?72:24;
    /* During horizontal gameplay pans a rigid piece of scenery can move
     * farther than the legacy sprite limit. Require the same identity,
     * at least three points, and consistent travel for the entire span. */
    int wide=0;
    for(unsigned i=0;a && i<n;i++){
        int dx=a[i].x-b[i].x;
        if((unsigned)(dx+limit)>2*limit)wide=1;
    }
    if(wide && g->state==0 && n>=3){
        int x=a[0].x-b[0].x,y=a[0].y-b[0].y;
        for(unsigned i=1;i<n;i++){
            if((unsigned)(a[i].x-b[i].x-x+4)>8 || (unsigned)(a[i].y-b[i].y-y+4)>8){
                a=NULL;break;
            }
        }
        if(a)limit=96;
    }
    for(unsigned i=0;a && i<n;i++){
        if((unsigned)(a[i].x-b[i].x+limit)>2*limit ||
           (unsigned)(a[i].y-b[i].y+(limit==96?24:limit))>2*(limit==96?24:limit))a=NULL;
    }
    if(a)++g->matched;else ++g->rejected;
    for(unsigned i=0;i<n;i++){
        unsigned xy=(uint16_t)b[i].x|((uint32_t)(uint16_t)b[i].y<<16);
        unsigned delta=a?((uint8_t)(a[i].x-b[i].x)|((unsigned)(uint8_t)(a[i].y-b[i].y)<<8)):0;
        unsigned hash=glyph_hash_pad(xy);
        for(unsigned j=0;xy && j<6;j++){
            unsigned k=(hash+j)&8191u;
            if(!g->key[k]){g->key[k]=xy;g->delta[k]=delta;break;}
            /* Shared edges keep a single offset. Conflicting projections
             * stay still even if a third polygon later reuses the pixel. */
            if(g->key[k]==xy){if(g->delta[k]!=delta)g->delta[k]=0;break;}
        }
    }
}
static inline void sprite_begin_pacing(unsigned cursor,unsigned state){
    History_motion *h=&precision_live.motion;
    h->sprite_lo=h->sprite_hi=0;
    unsigned low=(menu_pad(state) || state>=13)?0x80100000u:0x80200000u;
    if(cursor<low || cursor>=0x80300000u || (cursor&3))return;
    h->sprite_lo=cursor;
    Glyphs_pad *g=&h->sprites;
    g->bank^=1;
    g->used[g->bank]=g->count=g->active=0;
    g->usable=h->serial-g->serial==1 && state==g->state;
    g->state=state;g->serial=h->serial;
    if(g->usable){
        zero_audio(g->heads,sizeof g->heads);
        for(unsigned i=0;i<g->used[g->bank^1u];i++){
            unsigned k=(g->items[g->bank^1u][i].actor*2654435769u)>>24;
            g->links[i]=g->heads[k];g->heads[k]=i+1;
        }
    }
    g->populated=0;
}
static inline void glyph_pacing(unsigned actor,unsigned model){
    History_motion *h=&precision_live.motion;
    Glyphs_pad *g=&h->sprites;
    if(!h->sprite_lo)return;
    finish_glyph_pad(g);
    if(!actor || !model)return;
    /* EnqueuePendingSpritePrims builds the same record from the top of
     * alternating 512 KiB primitive buffers. Key only these scratch records
     * by their offset. Persistent game objects keep their full addresses. */
    if(actor-0x80200000u<0x100000u && (actor^h->sprite_lo)<0x80000u)
        actor&=~0x80000u;
    unsigned *size=&g->used[g->bank];
    if(*size==256 || g->count>=GLYPH_POINTS_pad){++g->overflow;return;}
    g->items[g->bank][*size]=(Actor_pacing){actor,model,g->count,0};
    g->active=++*size;
}
static inline void glyph_point_pacing(unsigned xy){
    Glyphs_pad *g=&precision_live.motion.sprites;
    if(!g->active)return;
    if(g->count>=GLYPH_POINTS_pad){
        if(g->count==GLYPH_POINTS_pad){++g->count;++g->overflow;}
        return;
    }
    g->point[g->bank][g->count++]=(Point_motion){(int16_t)xy,(int16_t)(xy>>16)};
}
static inline void sprite_end_pacing(unsigned end){
    History_motion *h=&precision_live.motion;
    if(!h->sprite_lo)return;
    finish_glyph_pad(&h->sprites);
    if(end<=h->sprite_lo || (end&3) || ((end-1)^h->sprite_lo)>=0x80000u)return;
    h->sprite_hi=end;
    precision_live.ready=1;
}
static inline unsigned glyph_delta_pacing(unsigned xy){
    const Glyphs_pad *g=&precision_live.motion.sprites;
    if(!g->populated)return 0;
    unsigned hash=glyph_hash_pad(xy);
    for(unsigned i=0;xy && i<6;i++){
        unsigned k=(hash+i)&8191u;
        if(!g->key[k])break;
        if(g->key[k]==xy)return g->delta[k];
    }
    return 0;
}
