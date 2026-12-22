/* Textures read only the right half. Blended triangles and quads read their own
 * destination pixel, so a covering clear can discard prior writes to
 * that pixel. A partial clear forces replay before the overwrite.
 * A record owns its words, never a pointer into guest RAM. */
typedef struct {
    uint32_t words[12],ox,oy;
    uint16_t x0,y0,x1,y1;
} X_live_Draw;
static uint32_t x_submit_draw_quad(const uint32_t *,const Xbox_state_GpuState *,int);
static int draw_g4151(const uint32_t *,const Xbox_state_GpuState *,int);
static Xbox_triangle_Stats x_live_draw_g3(const uint32_t *,const Xbox_state_GpuState *);
_Alignas(64) static X_live_Draw x_live_list[X_live_TITLE_CAP];
/* Only live entries use circular indexing. The separate pause page
 * stays linear. At each run start this byte gives the number of extra
 * commands with identical draw bounds (at most 255). Scalar entries,
 * including every fade, always start a singleton. No references to the
 * guest OT or short-lived capture slots survive here. */
_Static_assert(X_live_TITLE_CAP==8192,"power of two replay capacity");
static unsigned front_atlas;
static uint8_t extra_atlas[X_live_TITLE_CAP];
static inline unsigned slot_atlas(unsigned logical){
    return (front_atlas+logical)&(X_live_TITLE_CAP-1);
}
static inline X_live_Draw *entry_atlas(unsigned logical){
    return x_live_list+slot_atlas(logical);
}
X_live_Stats x_live;
Snapshot_live shot_live;
static uint32_t x_live_enabled;
enum { PARK_CAP_live=1536 };
static X_live_Draw page_live[PARK_CAP_live];
static void replay_live(const X_live_Draw *list,unsigned n){
    if(!n)return;
    uint64_t begin=xbox_timing_read_tsc();
    /* Immediate per-packet sample counters exclude replay. */
    uint32_t save4=x_raster_samples,save8=x_textured_samples;
    unsigned prefix=list==x_live_list?x_live.prefix:0;
    if(prefix){
        shot_live.replaying=1;
        x_live.saved_replays+=prefix;
        x_live.prefix=0;
    }
    x_live.pending=0;
    for(uint32_t i=0;i<n;i++){
        if(prefix && i==prefix)shot_live.replaying=0;
        const X_live_Draw *p=list==x_live_list?entry_atlas(i):list+i;
        Xbox_state_GpuState st={.area_x0=p->x0,.area_y0=p->y0,.area_x1=p->x1,
            .area_y1=p->y1,.offset_x=p->ox,.offset_y=p->oy};
        if((p->words[0]>>24)==0x40u || (p->words[0]>>24)==0x50u){
            x_live_draw_line(p->words,&st);
            ++x_live.lines_replayed;
            continue;
        }
        if((p->words[0]>>24)==0x3au){
            if(!draw_g4151(p->words,&st,1))__builtin_trap();
            continue;
        }
        if((p->words[0]>>24)==0x32u){
            if(x_live_draw_g3(p->words,&st).unsupported)__builtin_trap();
            continue;
        }
        if((p->words[0]>>24)==0x2au){
            uint32_t saved=x_submit_abr;
            x_submit_abr=p->words[5];
            if(x_submit_draw_quad(p->words,&st,1)!=5)__builtin_trap();
            x_submit_abr=saved;
            if(p->words[5]==2)++x_live.fade_replay;
            ++x_live.quad_replays[p->words[5]];
            continue;
        }
        unsigned quad=(p->words[0]>>24)==0x3cu || (p->words[0]>>24)==0x3eu;
        X_texture_V v[4]; X_texture_Tex t;
        /* Inputs and all decode-relevant state were validated on entry. */
        if(!validate_tex_live(p->words,&st,&t,3+quad))__builtin_trap();
        sample_state_live(p->words,&t);
        unpack_tex_live(p->words,&st,v,3+quad);
        (void)x_texture_draw_triangle(quad,v,&t,&st);
        if(quad)(void)x_texture_draw_triangle(t.semi && x_texture_area(v,v+1,v+2)?2:1,v+1,&t,&st);
    }
    if(prefix)shot_live.replaying=0;
    x_raster_samples=save4;x_textured_samples=save8;
    x_live.replayed+=n;
    x_live.replay_cycles+=xbox_timing_read_tsc()-begin;
}
void x_live_drain(void){replay_live(x_live_list,x_live.pending);}
#include "platform_upload.inc"
void flush_page_live(void){
    if(!shot_live.n)return;
    unsigned n=shot_live.n,live=x_live.pending;
    shot_live.n=0;
    shot_live.replaying=shot_live.shadow;
    replay_live(page_live,n);
    shot_live.replaying=shot_live.shadow=0;
    x_live.pending=live;
    shot_live.replayed+=n;
}
void x_live_finish(void){flush_page_live();x_live_drain();x_live_enabled=0;}
void x_live_start(void){flush_page_live();x_live_drain();shot_live=(Snapshot_live){0};x_live=(X_live_Stats){0};front_atlas=0;x_live_enabled=1;}
void x_live_title_start(void){x_live_start();x_live_enabled=2;}
void x_live_clear(uint32_t x,uint32_t y,uint32_t w,uint32_t h){
    if(shot_live.n && w && h){
        if(x+w>512)flush_page_live();
        else if(x<=shot_live.x0 && y<=shot_live.y0 && x+w>shot_live.x1 && y+h>shot_live.y1){
            shot_live.discarded+=shot_live.n;x_live.discarded+=shot_live.n;
            shot_live.n=shot_live.shadow=0;
        }else if(intersects_live(x,y,w,h))flush_page_live();
    }
    if(!x_live.pending || !w || !h)return;
    /* Any source change or partial overwrite requires ordered replay. */
    if(x+w>512){++x_live.transfers;x_live_drain();return;}
    unsigned leading=0,keep=0,partial=0,old_kept=0,stationary=0;
    for(unsigned i=0;i<x_live.pending;){
        const X_live_Draw *p=entry_atlas(i);
        unsigned n=1u+extra_atlas[slot_atlas(i)];
        if(n>x_live.pending-i)__builtin_trap();
        unsigned old=i<x_live.prefix?x_live.prefix-i:0;
        if(old>n)old=n;
        if(x<=p->x0 && y<=p->y0 && x+w>p->x1 && y+h>p->y1){
            if(n==1 && p->words[0]>>24==0x2au && p->words[5]==2)++x_live.fade_discard;
            x_live.saved_discards+=old;
            x_live.discarded+=n;
            if(!keep)leading+=n;
        }else{
            if(x<=p->x1 && y<=p->y1 && x+w>p->x0 && y+h>p->y0)partial=1;
            old_kept+=old;
            unsigned dst=leading+keep;
            if(dst!=i){
                /* An interior hole, possibly spanning the ring boundary.
                 * dst < i, so forward order never clobbers unread entries. */
                extra_atlas[slot_atlas(dst)]=(uint8_t)(n-1);
                for(unsigned j=0;j<n;j++)*entry_atlas(dst+j)=*entry_atlas(i+j);
                x_live.moved_atlas+=n;
            }else stationary+=n;
            keep+=n;
        }
        i+=n;
    }
    if(leading){
        front_atlas=slot_atlas(leading);
        x_live.advanced_atlas+=leading;
        x_live.stationary_atlas+=stationary;
    }
    x_live.prefix=old_kept;
    x_live.pending=keep;
    if(partial){++x_live.partial;x_live_drain();}
}
static void x_live_append(const uint32_t *w,const Xbox_state_GpuState *s,unsigned n){
    unsigned limit=x_live_enabled==2?X_live_TITLE_CAP:X_live_CAP;
    if(x_live.pending>=limit){++x_live.capacity;x_live_drain();}
    extra_atlas[slot_atlas(x_live.pending)]=0;
    X_live_Draw *p=entry_atlas(x_live.pending++);
    switch(n){
    case 12:__builtin_memcpy(p->words,w,48);break;
    case 9:__builtin_memcpy(p->words,w,36);break;
    case 5:__builtin_memcpy(p->words,w,20);break;
    default:for(unsigned i=0;i<n;i++)p->words[i]=w[i];
    }
    p->ox=s->offset_x;p->oy=s->offset_y;
    p->x0=s->area_x0;p->x1=s->area_x1;p->y0=s->area_y0;p->y1=s->area_y1;
    if(x_live.pending>x_live.peak)x_live.peak=x_live.pending;
    ++x_live.queued;
}
static int x_live_enqueue(const uint32_t *w,const Xbox_state_GpuState *s,const X_texture_Tex *t,unsigned n){
    if(!x_live_enabled)return 0;
    if(s->area_x1>=512 || t->page_x<512 || t->page_x+(64u<<t->depth)>1024 ||
       (t->depth<2 && t->clut_x<512)){
        ++x_live.unsafe;
        x_live_drain();
        return 0;
    }
    x_live_append(w,s,n);
    return 1;
}

// StoreImage is a read. Queued primitives that only read this texture
// page need no replay until a write would invalidate their sources.
int pendingWrites_pause(unsigned x,unsigned y,unsigned w,unsigned h){
    for(unsigned i=0;i<x_live.pending;i++){
        const X_live_Draw *d=entry_atlas(i);
        if(d->x0>d->x1 || d->y0>d->y1)return 1;
        if(d->x0<x+w && d->x1>=x && d->y0<y+h && d->y1>=y)return 1;
    }
    return 0;
}

/* Always use complete immediate CPU rendering for the menu image.
 * Retain earlier work until its page is read, reused or cleared. */
unsigned pause_begin_live(void){
    unsigned saved=(x_live_enabled<<1)|xbox_backend_skip_enabled();
    ++x_live.pause_snapshots;
    /* Release prefix ownership before reusing the same backup for pause. */
    if(x_live.prefix)x_live_drain();
    flush_page_live();
    if(x_live_enabled==2 && x_live.pending && x_live.pending<=PARK_CAP_live){
        shot_live.n=x_live.pending;
        shot_live.x0=1024;shot_live.y0=512;shot_live.x1=shot_live.y1=0;
        for(unsigned i=0;i<shot_live.n;i++){
            const X_live_Draw *p=entry_atlas(i);
            if(p->x0<shot_live.x0)shot_live.x0=p->x0;
            if(p->y0<shot_live.y0)shot_live.y0=p->y0;
            if(p->x1>shot_live.x1)shot_live.x1=p->x1;
            if(p->y1>shot_live.y1)shot_live.y1=p->y1;
        }
        unsigned first=X_live_TITLE_CAP-front_atlas;
        if(first>shot_live.n)first=shot_live.n;
        __builtin_memcpy(page_live,entry_atlas(0),first*sizeof *page_live);
        if(first<shot_live.n)__builtin_memcpy(page_live+first,x_live_list,(shot_live.n-first)*sizeof *page_live);
        shot_live.parked+=shot_live.n;x_live.pending=0;
    }else{
        if(x_live.pending>PARK_CAP_live)++shot_live.misses;
        x_live_drain();
    }
    x_live_enabled=0;
    xbox_backend_skip_set(0);
    return saved;
}
void pause_end_live(unsigned saved){
    x_live_enabled=saved>>1;
    xbox_backend_skip_set(saved&1);
}
