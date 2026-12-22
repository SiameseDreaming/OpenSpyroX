/* Xbox_gpu live PS1 texture atlas. Bounded, no GPU commands, no framebuffer reads.
 * GP0 UVs/CLUT/TPage follow the format validated by Xbox_sampler's static decoder.
 * The visible RGB textures are reconstructed from PS1 CPU VRAM at a VSync park,
 * not from the original draw-time VRAM. Texture windows remain
 * future compatibility tasks. If atlas capacity is exceeded, fall back to colour.
 */
#include "platform_texture.h"
#include "../renderer/order.h"
extern unsigned frozen_world;
extern int nativeStrip_pause(const uint32_t *);
#include "../native_blocks.h"
#include "../native_flame.h"
#include "platform_visibility.h"
unsigned guard_frame,retained_frame;
#include <stddef.h>
#include <string.h>

extern uint16_t xbox_vram_pixel(uint32_t x,uint32_t y);

static inline uint32_t spread9(uint32_t n){
    n&=511u;
    n=(n|(n<<8))&0x00ff00ffu;
    n=(n|(n<<4))&0x0f0f0f0fu;
    n=(n|(n<<2))&0x33333333u;
    return (n|(n<<1))&0x55555555u;
}
uint32_t xbox_gpu_morton9(uint32_t x,uint32_t y){
    /* Non-square NV2A swizzle appends the extra V bit above the
     * interleaved low nine pairs. The original logo occupies the top half. */
    return spread9(x)|(spread9(y)<<1)|((y&(X_live_HEIGHT-512u))<<9);
}
static uint32_t rgb555(uint16_t p){
    uint32_t r,g,b;
    if(p==0u)return 0u;
    r=p&31u;g=(p>>5u)&31u;b=(p>>10u)&31u;
    r=(r<<3u)|(r>>2u);g=(g<<3u)|(g>>2u);b=(b<<3u)|(b>>2u);
    return 0xff000000u|(r<<16u)|(g<<8u)|b;
}
static uint32_t pixel_at(uint32_t tx,uint32_t ty){
    if(tx>=1024u||ty>=512u)return 0u;
    return xbox_vram_pixel(tx,ty);
}
static uint16_t sample555(uint16_t tpage,uint16_t clut,uint32_t u,uint32_t v,int wrap){
    if(flame_key_live(tpage,clut))return flame_pixel_live(u,v);
    uint32_t fmt=((uint32_t)tpage>>7u)&3u;
    uint32_t tx=((uint32_t)tpage&15u)*64u;
    uint32_t ty=(((uint32_t)tpage>>4u)&1u)*256u;
    uint32_t px,index,cx,cy;
    ty+=v;
    if(fmt==0u){
        px=pixel_at(tx+u/4u,ty);
        index=(px>>((u&3u)*4u))&15u;
    }else if(fmt==1u){
        px=pixel_at((tx+u/2u)&(wrap?1023u:~0u),ty);
        index=(px>>((u&1u)*8u))&255u;
    }else if(fmt==2u){
        return (uint16_t)pixel_at((tx+u)&(wrap?1023u:~0u),ty);
    }else{return 0u;}
    cx=((uint32_t)clut&63u)*16u+index;
    cy=((uint32_t)clut>>6u)&511u;
    return (uint16_t)pixel_at(cx,cy);
}
static uint32_t decode_texel(uint16_t tp,uint16_t cl,uint32_t u,uint32_t v){
    return rgb555(sample555(tp,cl,u,v,0));
}
static uint32_t uv_word(const uint32_t rec[32],uint32_t i){
    return rec[22u+3u*i];
}
static int valid_record(const uint32_t rec[32]){
    uint32_t op=rec[5];
    return (op&~10u)==0x34u && rec[4]==((op&8)?12u:9u);
}
static int match_patch(const X_gpu_TexPatch *p,uint16_t tp,uint16_t cl,
                       uint8_t u0,uint8_t v0,uint8_t u1,uint8_t v1){
    /* Both keys are contiguous on the Xbox. Loads may be unaligned. */
    _Static_assert(offsetof(X_gpu_TexPatch,clut)==2 && offsetof(X_gpu_TexPatch,v1)==offsetof(X_gpu_TexPatch,u0)+3,"atlas layout");
    uint32_t source,bounds;
    __builtin_memcpy(&source,p,4);
    __builtin_memcpy(&bounds,(const uint8_t *)p+offsetof(X_gpu_TexPatch,u0),4);
    return source==(tp|((uint32_t)cl<<16)) &&
           bounds==(u0|(v0<<8)|(u1<<16)|((uint32_t)v1<<24));
}
static uint32_t patch_height(const X_gpu_TexPatch *p){return (uint32_t)p->v1-p->v0+1u;}
static uint32_t patch_width(const X_gpu_TexPatch *p){return (uint32_t)p->u1-p->u0+1u;}

/* Each row offset is shifted once by the tile writers. */
static inline unsigned offset_live(unsigned i){
    return spread9(i)|((i&(X_live_HEIGHT-512u))<<8);
}
#include "platform_scalar_atlas.inc"
static uint32_t keys16[16],keys_tracked[4];
#ifdef X_live_DIRECT_TEXTURES
extern const uint16_t *texture_row_live(unsigned,unsigned,unsigned);
#else
static const uint16_t *texture_row_live(unsigned x,unsigned y,unsigned words){
    (void)x;(void)y;(void)words;
    return NULL;
}
#endif
#include "platform_atlas4.inc"
#include "platform_atlas8.inc"
#include "platform_cache.inc"
#include "platform_pack.inc"
#include "platform_fit.inc"
#ifdef X_live_ATLAS_COST
unsigned refill_texels_audio,refill_patches_audio;
unsigned discovery_us_live,placement_us_live,refresh_us_live,placement_mode_live;
#endif
static int build_live(uint32_t packets,uint32_t *dst,X_gpu_TexFrame *out,int strict,uint8_t *skip,unsigned clear_count,int gather){
    uint32_t i,j,pix,used=0,order[X_gpu_MAX_PATCHES];
    uint32_t sx=0u,sy=0u,row_h=0u;
    const uint32_t *rec;
    if(!dst||!out)return 0;
#ifdef X_live_ATLAS_COST
    uint64_t start_live=xbox_timing_read_tsc();
#endif
    /* Build is serialized on the parked UI thread. Keep the scratch
     * arrays off the Xbox stack. A zero bucket denotes an empty chain. */
    /* Packet coordinates and colours can change while the material
     * and all three/four UV pairs remain identical. Reuse only a complete
     * key from this discovery pass. The key includes polygon size. No IDs survive a merge. */
    typedef struct {unsigned first,second,last;uint16_t id,epoch;} Material_project;
    static Material_project materials[256];
    static uint16_t epoch;
    if(!++epoch){zero_audio(materials,sizeof materials);++epoch;}
    static uint16_t heads[512],next[X_gpu_MAX_PATCHES],heights[257];
    zero_audio(heads,sizeof heads);
    zero_audio(heights,sizeof heights);
    zero_audio(out,offsetof(X_gpu_TexFrame,packet_patch));
    memset(&out->patches,0,sizeof(*out)-offsetof(X_gpu_TexFrame,patches));
    if(packets>X_capture_MAX_RECORDS)packets=X_capture_MAX_RECORDS;
    /* X_gpu_NO_PATCH fills both halves of each 32-bit word. Keep the
     * entire lookup invalid outside this frame's packet range. */
#if defined(__i386__) || defined(__x86_64__)
    _Static_assert(sizeof out->packet_patch%4==0 && X_gpu_NO_PATCH==0xffffu,"patch fill");
    void *fill=out->packet_patch;
    size_t words=(clear_count+1u)/2u;
    __asm__ volatile("cld; rep stosl" : "+D"(fill),"+c"(words) : "a"(~0u) : "memory","cc");
#else
    memset(out->packet_patch,0xff,clear_count*sizeof out->packet_patch[0]);
#endif
    X_live_Page *page=next_live;
    next_live=NULL;
    uint8_t hit[X_gpu_MAX_PATCHES];
    zero_audio(hit,sizeof hit);
#ifdef X_resident_RESIDENT
    RecordSpan_resident span=resident_resident(packets);
#endif
    for(i=0;i<packets;++i){
        uint16_t tp,cl;
        uint8_t u0=255u,v0=255u,u1=0u,v1=0u;
        uint32_t n;
#ifdef X_resident_RESIDENT
        rec=span?span[i]:x_live_record(i);
        /* Warm only the next checked records on the CPU side. The
         * three lines cover the opcode and all payload words. */
#if defined(__i386__) && defined(__SSE__)
        if(span && i+3<packets){
            __builtin_prefetch(span[i+3]+4,0,1);
            __builtin_prefetch(span[i+3]+20,0,1);
            __builtin_prefetch(span[i+3]+28,0,1);
        }
#endif
#else
        rec=x_live_record(i);
#endif
#ifdef X_live_SUBPIXEL
        extern void gather_tour(unsigned,const uint32_t *);
        if(gather){
            if(frozen_world && rec && order_pause.count<512 && isShadow_pause(rec[0]))
                order_pause.list[order_pause.count++]=i;
            gather_tour(i,rec);
        }
#else
        (void)gather;
#endif
        if(!rec||!valid_record(rec))continue;
        // Native pause strips bind the linear snapshot directly. No PS1
        // texture page or CLUT is sampled for these four quads.
        if(gather && !frozen_world && nativeStrip_pause(rec))continue;
        /* Retain one valid textured draw so a fully clipped batch still
         * follows normal submission and clear semantics. Fail open on
         * malformed input, including mask, opcode and texture depth. */
        tp=(uint16_t)(rec[25]>>16u);cl=(uint16_t)(rec[22]>>16u);
        if((rec[20]>>24)!=rec[5] || (rec[17]|rec[18]) || ((tp>>7)&3)==3){
            ++out->textured_packets;
            ++out->missing_patches;
            continue;
        }
        n=(rec[5]&8)?4u:3u;
        if(skip && out->textured_packets && outside_live(rec,n)){
            skip[i>>3]|=1u<<(i&7);
            continue;
        }
        ++out->textured_packets;
        if(rec[13]|rec[14]|rec[15]|rec[16])++out->window_packets;
        unsigned last=(rec[28]&65535u)|(n==4?(rec[31]<<16):0);
        unsigned hash=((rec[22]+3u*rec[25]+last)*2654435761u)>>24;
        Material_project *m=materials+hash;
        /* The high half of the patch index carries quad membership. */
        unsigned kind=(n==4)<<15;
        if(m->epoch==epoch && (m->id&32768)==kind && m->first==rec[22] &&
           m->second==rec[25] && m->last==last){
            unsigned id=m->id&32767;
            if(rec[5]&2)out->patch[id].stp=1;
            out->packet_patch[i]=id;
            continue;
        }
        bounds_live(rec,n,&u0,&v0,&u1,&v1);
        unsigned bucket=bucket_live(tp,cl,u0,v0,u1,v1);
        unsigned link=heads[bucket];
        while(link && !match_patch(&out->patch[link-1],tp,cl,u0,v0,u1,v1))
            link=next[link-1];
        j=link?link-1u:out->patches;
        if(j==out->patches){
            if(out->patches>=X_gpu_MAX_PATCHES){
                if(strict && !out->missing_patches){
                    return 2;
                }
                ++out->missing_patches;continue;
            }
            {
                X_gpu_TexPatch *p=&out->patch[j];
                p->tpage=tp;p->clut=cl;p->u0=u0;p->v0=v0;p->u1=u1;p->v1=v1;
            }
            next[j]=heads[bucket];
            heads[bucket]=(uint16_t)(j+1);
            ++heights[patch_height(&out->patch[j])];
            ++out->patches;
        }
        if(rec[5]==0x36u||rec[5]==0x3eu)out->patch[j].stp=1;
        *m=(Material_project){rec[22],rec[25],last,j|kind,epoch};
        out->packet_patch[i]=(uint16_t)j;
    }
#ifdef X_live_ATLAS_COST
    uint64_t layout_live=xbox_timing_read_tsc();
#endif
    x_live_skyline=0;
    const X_live_Page *prior=skip && page && page->dst==dst && page->live && out->patches &&
        !out->missing_patches && current_live_page(page)?page:NULL;
    /* A complete page match already supplies sorted, disjoint placements.
     * Sort by height only for hole filling or a fresh shelf layout. */
    int retained=0;
    if(prior && !prior->merged)retained=retain_live(prior,out,order,heads,next,heights);
    else height_order_live(out,order,heights);
    if(retained){
        used=out->patches;
    }else{
        for(i=0;i<out->patches;++i){
            X_gpu_TexPatch *p=&out->patch[order[i]];
            uint32_t w=patch_width(p),h=patch_height(p);
            if(sx+w+2u>X_gpu_ATLAS_DIM){sx=0;sy+=row_h;row_h=0;}
            if(sy+h+2u>X_live_HEIGHT){p->valid=0;continue;}
            p->atlas_x=(uint16_t)(sx+1u);
            p->atlas_y=(uint16_t)(sy+1u);
            p->valid=1u;
            sx+=w+2u;
            if(h+2u>row_h)row_h=h+2u;
            order[used++]=order[i]; /* compact valid shelf entries */
        }
        out->atlas_height=sy+row_h;
        if(used<out->patches){
            if(x_live_pack(out,order,0)){
                used=out->patches;
                x_live_skyline=1;
            }else if(!out->missing_patches && x_live_merge(out,order,packets,skip!=NULL,prior,heads,next)){
                used=out->patches;
                if(x_live_skyline!=4)x_live_skyline=3;
            }else x_live_skyline=2;
        }
    }
    if(strict && !out->missing_patches && used<out->patches)return 2;
    uint64_t before_clear=xbox_timing_read_tsc();
    for(unsigned j=0;j<16;j++)keys16[j]=UINT32_MAX;
    for(unsigned j=0;j<4;j++)keys_tracked[j]=UINT32_MAX;
#ifdef X_live_DIRTY_TILES
    track_tracked(page);
#endif
    if(retained==2){
        x_live_hits=x_live_saved=0;
        /* Identical padded placement still needs a STP, texel and CLUT
         * check. Decide all hits against the OLD revision before advancing. */
        for(i=0;i<used;i++){
            X_gpu_TexPatch *old=page->sorted+i;
            const X_gpu_TexPatch *now=out->patch+order[i];
            hit[order[i]]=old->stp==now->stp && unchanged_live(page,now);
            old->stp=now->stp;
        }
        page->revision=revision_live;
    }else prepare_live(page,dst,out,order,used,hit,strict);
    x_wait_clear=(uint32_t)(xbox_timing_read_tsc()-before_clear);
    for(i=0;i<out->patches;++i){
        X_gpu_TexPatch *p=&out->patch[i];
        uint32_t width=patch_width(p),height=patch_height(p),y,x;
        if(!p->valid)continue;
        if(hit[i]){
            uint32_t n=(width+2)*(height+2);
            ++x_live_hits;x_live_saved+=n;
            /* Preserve logical workload counters for Xbox_debug comparisons. */
            out->texels_decoded+=n;
            if(x_textured_fast && ((p->tpage>>7)&3u)==1u)x_textured_texels+=n;
            else if(x_wait_fast && ((p->tpage>>7)&3u)==0u)x_wait_texels+=n;
            continue;
        }
        if(x_textured_fast && (((p->tpage>>7)&3u)==1u || ((p->tpage>>7)&3u)==2u)){x_textured_patch(p,dst,out);continue;}
        /* Reject out-of-range ribbon coordinates from the fast row path.
         * The scalar sampler clips these independently on both axes. */
        int flame=flame_key_live(p->tpage,p->clut);
        if(x_wait_fast && (!flame || (p->u1<32 && p->v1<128)) && (!p->stp || ((p->tpage>>7)&3u)==0u)){x_wait_patch(p,dst,out);continue;}
        if(!flame && !p->stp && x_gte_fast){x_gte_patch(p,dst,out);continue;}
        for(y=0;y<height+2u;++y){
            uint32_t v=p->v0+(y? (y>height?height-1u:y-1u):0u);
            for(x=0;x<width+2u;++x){
                uint32_t u=p->u0+(x? (x>width?width-1u:x-1u):0u);
                uint32_t xx=(uint32_t)p->atlas_x+x-1u;
                uint32_t yy=(uint32_t)p->atlas_y+y-1u;
                if(xx>=X_gpu_ATLAS_DIM||yy>=X_live_HEIGHT)continue;
                /* Zero stays cut out. Shared opaque draws accept either nonzero alpha. */
                uint16_t color=sample555(p->tpage,p->clut,u,v,p->stp);
                pix=rgb555(color);
                if(p->stp && (color&0x8000u))pix=(pix&0xffffffu)|0x80000000u;
                dst[xbox_gpu_morton9(xx,yy)]=pix;
                ++out->texels_decoded;
            }
        }
    }
#ifdef X_live_ATLAS_COST
    discovery_us_live=(layout_live-start_live)/733u;
    placement_us_live=(before_clear-layout_live)/733u;
    refill_texels_audio=out->texels_decoded-x_live_saved;
    refill_patches_audio=used-x_live_hits;
    refresh_us_live=(xbox_timing_read_tsc()-before_clear)/733u;
    placement_mode_live=retained?4u+(unsigned)retained:x_live_skyline;
#endif
    /* Every textured packet was assigned a validated index on discovery.
     * If all patches fit, every assignment survived placement. The slow
     * pass still resolves partial shelves and malformed records. */
    if(used==out->patches && !out->missing_patches){
        out->valid_packets=out->textured_packets;
        return 1;
    }
    for(i=0;i<packets;++i){
        uint16_t id=out->packet_patch[i];
        if(id==X_gpu_NO_PATCH)continue;
        if(id>=out->patches || !out->patch[id].valid){
            ++out->missing_patches;out->packet_patch[i]=X_gpu_NO_PATCH;
        }else{++out->valid_packets;}
    }
    return 1;
}
/* Owned by the two static GPU batch pages. Invalidate the whole table
 * on first use and only the prior live prefix thereafter. This includes
 * partially written attempts when the atlas allocation fails. */
int texture_page_tour(unsigned packets,uint32_t *dst,X_gpu_TexFrame *out,uint8_t *skip,unsigned page){
    static unsigned prior[2]={X_capture_MAX_RECORDS,X_capture_MAX_RECORDS};
    if(page>=2 || !skip || !out || !dst || packets>X_capture_MAX_RECORDS)return 0;
    unsigned span=prior[page];
    prior[page]=packets;
    memset(skip,0,(packets+7)/8);
    return build_live(packets,dst,out,1,skip,span,1);
}
int x_live_texture_live(uint32_t packets,uint32_t *dst,X_gpu_TexFrame *out,uint8_t *skip){
    if(!skip || packets>X_capture_MAX_RECORDS)return 0;
    memset(skip,0,(packets+7)/8);
    return build_live(packets,dst,out,1,skip,X_capture_MAX_RECORDS,0);
}
int x_live_texture_try(uint32_t packets,uint32_t *dst,X_gpu_TexFrame *out){
    return build_live(packets,dst,out,1,NULL,X_capture_MAX_RECORDS,0);
}
void xbox_gpu_texture_build(uint32_t packets,uint32_t *dst,X_gpu_TexFrame *out){
    (void)build_live(packets,dst,out,0,NULL,X_capture_MAX_RECORDS,0);
}
int xbox_gpu_texture_uv(const X_gpu_TexFrame *frame,uint32_t packet,
                      uint32_t word,float *u,float *v){
    const X_gpu_TexPatch *p;
    uint32_t x,y;
    uint16_t id;
    if(!frame||!u||!v||packet>=X_capture_MAX_RECORDS)return 0;
    id=frame->packet_patch[packet];
    if(id==X_gpu_NO_PATCH || id>=frame->patches)return 0;
    p=&frame->patch[id];if(!p->valid)return 0;
    x=word&255u;y=(word>>8u)&255u;
    if(x<p->u0||x>p->u1||y<p->v0||y>p->v1)return 0;
    *u=((float)p->atlas_x+(float)(x-p->u0)+0.5f)/512.0f;
    *v=((float)p->atlas_y+(float)(y-p->v0)+0.5f)/X_live_HEIGHT;
    return 1;
}

/* Diagnostic lookup uses CPU VRAM only. Require all four surrounding
 * texels to be nonzero, including at palette cutouts. No draw is removed. */
int opaque_live_sample(const X_gpu_TexPatch *p,float u,float v){
    if(!p || !p->valid || !(u>=p->u0 && u<=p->u1 && v>=p->v0 && v<=p->v1))return 0;
    unsigned x=(unsigned)u,y=(unsigned)v;
    unsigned x1=x+(x<p->u1),y1=y+(y<p->v1);
    return sample555(p->tpage,p->clut,x,y,p->stp) &&
           sample555(p->tpage,p->clut,x1,y,p->stp) &&
           sample555(p->tpage,p->clut,x,y1,p->stp) &&
           sample555(p->tpage,p->clut,x1,y1,p->stp);
}

#include "../renderer/tile.inc"
unsigned tile_pause(uint32_t *dst,const uint32_t *records,unsigned i,unsigned large,unsigned compact){
    unsigned pixels=0,lastClut=~0u;
    uint16_t pal[256];
        unsigned wide=large && !i,side=wide?4:2;
        for(unsigned q=0;q<side*side;q++){
            const uint32_t *r=records+(wide?10:2)+2*q;
            unsigned left=(i%8)*64+(q%side)*32,top=(wide?896:(i/8)*64)+(q/side)*32;
            if(compact){pixels+=compactBlock_pause((uint16_t*)dst+xbox_gpu_morton9(left,top),r,&lastClut,pal);continue;}
            for(unsigned y=0;y<32;y++)for(unsigned x=0;x<32;x++){
                // High page bits select the original quadrant orientation.
                unsigned u=x,v=y;
                switch(r[1]>>28&7){
                    case 1:u=31-y;v=x;break;
                    case 2:u=31-x;v=31-y;break;
                    case 3:u=y;v=31-x;break;
                    case 4:u=y;v=x;break;
                    case 5:u=31-x;break;
                    case 6:u=31-y;v=31-x;break;
                    case 7:v=31-y;break;
                }
                uint32_t c=decode_texel(r[1]>>16,r[0]>>16,(r[0]&255)+u,((r[0]>>8)+v)&255);
                pixels+=!!c;
                unsigned address=xbox_gpu_morton9(left+x,top+y);
                dst[address]=c;
            }
        }
    return pixels;
}
unsigned atlas_terrain(uint32_t *dst,const uint32_t *records,unsigned count,unsigned large,unsigned compact){
    unsigned pixels=0;
    for(unsigned i=0;i<count;i++)pixels+=tile_pause(dst,records+42*i,i,large,compact);
    return pixels;
}
