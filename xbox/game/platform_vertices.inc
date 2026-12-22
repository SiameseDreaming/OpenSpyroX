#include "native_copy.h"
#include "platform_view.h"
#include "platform_visibility.h"
#ifdef X_live_SUBPIXEL
#include "precision_uv.h"
#include "platform_shared.h"
#include "terrain.inc"
#ifdef X_launch_ACTORS
#include "../renderer/emit.inc"
#include "../renderer/gem.h"
#endif
#endif
/* Specialize the corner stride and colour lookup once per polygon.
 * The four clip bits are separate from a failed UV check. */
static inline __attribute__((always_inline)) unsigned corners_tracked(const uint32_t *r,
        X_gpu_GpuVertex *v,const X_gpu_TexPatch *p,const X_live_Viewport *view,
        const float *table,int ox,int oy,unsigned tex,unsigned corners,unsigned mapped){
    unsigned stride=tex?3:2;
    /* Bias once per polygon. Odd integer coordinates encode half texels
     * exactly for both power-of-two atlas sizes, including border texels. */
    int bx=tex?2*((int)p->atlas_x-p->u0)+1:0,by=tex?2*((int)p->atlas_y-p->v0)+1:0;
    if(tex && !mapped && (p->u0>p->u1 || p->v0>p->v1))return UINT32_MAX;
    unsigned du=tex?(unsigned)(p->u1-p->u0):0,dv=tex?(unsigned)(p->v1-p->v0):0;
#ifdef X_live_SUBPIXEL
    unsigned layer=captured_layer_live(r[0]),resolved=0,moved=0;
#endif
    unsigned clip=0;
    #pragma GCC unroll 4
    for(unsigned j=0;j<4;j++){
        if(j==3 && corners==3)break;
        const uint32_t *src=r+20+j*stride;
        unsigned rgb=src[0],xy=src[1];
        X_gpu_GpuVertex *dst=v+j;
        int x=(int16_t)xy+ox,y=(int16_t)(xy>>16)+oy;
        float u=0,t=0;
        if(tex){
            unsigned a=src[2]&255,b=(src[2]>>8)&255;
            if(!mapped && (a-p->u0>du || b-p->v0>dv))return UINT32_MAX;
            u=(float)(bx+2*(int)a)*(1.f/1024.f);
            t=(float)(by+2*(int)b)*(0.5f/X_live_HEIGHT);
        }
        /* Keep the destination in sixteenths until the final float
         * conversion. Validated offsets and signed XY fit in 21 bits. */
        int vx=x*16,vy=y*16;
#ifdef X_live_SUBPIXEL
        /* Centre the recovered fraction on the old pixel. This bounds the
         * difference from an unmatched neighbouring vertex to half a pixel. */
        if(layer){
            unsigned q=precision_live.captured[r[0]][j]&1023u;
            /* A missing projection is exactly the integer centre. */
            resolved+=q!=0;
            if(layer==TERRAIN_live && (precision_live.captured[r[0]][j]&0x400)){
                Shared_precision *centre=corner_precision(xy,0);
                if(centreReady_precision(centre)){
                    vx+=centre->sumX/4;
                    vy+=centre->sumY/4;
                    x=vx>>4;
                    y=vy>>4;
                }
            }else if(layer==SKY_motion && q){
                vx+=4*((int)(q&31)-16);
                vy+=4*((int)(q>>5)-16);
            }else{
                q=q?q-1:264u;
                vx+=(int)(q&31)-8;
                vy+=(int)(q>>5)-8;
            }
            moved+=q!=264u;
        }
#endif
        float sx=(float)vx*(view->sx/16.f),sy=(float)vy*(view->sy/16.f);
        dst->position[0]=sx*(2.f/640.f)-1.f;
        dst->position[1]=1.f-sy*(2.f/480.f);
        /* An integral coordinate inside the validated 1024x512 bounds
         * is at least one pixel inside the far edge. Test the rounded
         * floats for all exterior points and both far edges. */
        if(tex && ((unsigned)(x-1)>=view->width-1 || (unsigned)(y-1)>=view->height-1))
            clip|=outcode_live(dst->position[0],dst->position[1]);
        dst->color[0]=table[rgb&255];
        dst->color[1]=table[(rgb>>8)&255];
        dst->color[2]=table[(rgb>>16)&255];
#ifdef X_live_SUBPIXEL
        if(layer==TERRAIN_live && precision_live.lighting.mask && !(r[5]&2u)){
            float light[3];
            __builtin_memcpy(light,dst->color,sizeof light);
            light_precision(&precision_live.lighting,xy,precision_live.packet_z[r[0]][j],light);
            __builtin_memcpy(dst->color,light,sizeof light);
        }
#endif
        dst->uv[0]=u;dst->uv[1]=t;dst->uv[2]=0;
    }
#ifdef X_live_SUBPIXEL
    if(tex && layer==TERRAIN_live && !(r[5]&2u)){
        float q[4];
        if(factors_audio(r[0],corners,q)){
            for(unsigned j=0;j<corners;j++){
                v[j].uv[0]*=q[j];
                v[j].uv[1]*=q[j];
                v[j].uv[2]=q[j]-1.f;
            }
        }
    }
    if(layer>=PRIMARY_live && layer<=PLAYER_live){
        unsigned i=layer-PRIMARY_live;
        precision_live.submitted[i]+=corners;
        precision_live.resolved[i]+=resolved;
        precision_live.moved[i]+=moved;
    }else if(layer==TERRAIN_live){
        precision_live.changed+=moved;
        ++precision_live.polys;
        precision_live.corners+=corners;
        precision_live.adjusted+=resolved;
    }
#endif
    return clip;
}
/* The eight Gouraud opcodes have consecutive color/XY[/UV] words.
 * Write each distinct corner once in CPU memory. Nothing is published
 * until all format, capacity, viewport and texture checks have passed. */
static inline __attribute__((unused)) unsigned corners_live(const uint32_t *r,
        X_gpu_GpuVertex *v,const X_gpu_TexPatch *p,const X_live_Viewport *view,
        const float *table,int ox,int oy,unsigned tex,unsigned corners){
    return corners_tracked(r,v,p,view,table,ox,oy,tex,corners,0);
}
/* Only the parked batch can pass mapped=1. Atlas discovery bounds all
 * source UVs, and merging takes the union before remapping patch IDs.
 * resolve_precision only changes precision side data. Standalone callers still
 * need the full per-corner range checks. */
static __attribute__((noinline)) unsigned distinct_tracked(const uint32_t *r,X_gpu_GpuVertex *v,unsigned room,
                            const X_gpu_TexPatch *p,X_live_Viewport *view,unsigned *cross,unsigned submitted,unsigned mapped,X_gpu_GpuVertex *direct){
    unsigned op=r[5],quad=op&8u,tex=op&4u,stride=tex?3:2;
    unsigned corners=quad?4:3,n=quad?6:3;
    int flat=op==0x20 && mapped && r[0]<Faces_measure &&
        captured_layer_live(r[0])>=PRIMARY_live && captured_layer_live(r[0])<=PLAYER_live;
    if((!flat && (op&~14u)!=0x30) || r[4]!=(flat?4:stride*corners) || room<n || r[17] || r[18] ||
       r[20]>>24!=op || (!tex && (op&2) && r[19]>3) || (tex && !p) ||
       r[6]>=r[8] || r[7]>=r[9] || r[8]>=1024 || r[9]>=512 ||
       r[10]+1024u>=2048u || r[11]+512u>=1024u)return 0;
    unsigned w=r[8]-r[6]+1,h=r[9]-r[7]+1;
    int extra=margin_live(w);
    w+=2*extra;
    if(view->width!=w || view->height!=h){
        view->width=w;view->height=h;
        view->sx=640.f/(float)w;view->sy=480.f/(float)h;
    }
    int ox=(int32_t)r[10]-(int)r[6]+extra,oy=(int32_t)r[11]-(int)r[7];
    /* Reuse the validated viewport. Only inspect the other corners
     * when vertex zero already lies beyond the guard band. */
    if(submitted && !flat && !tex && !(op&2)){
        unsigned first=r[21];
        unsigned x=(int16_t)first+ox+1,y=(int16_t)(first>>16)+oy+1;
        if((x>w+2 || y>h+2) && hidden_live(r)){
            *cross=16; /* outside, distinct from the four clip bits */
            return n;
        }
    }
    static float colors[2][256];
    if(!colors[0][255]){
        for(unsigned j=0;j<256;j++){
            colors[0][j]=(float)j/255.f;
            colors[1][j]=x_live_channel(colors[0][j]);
        }
    }
    const float *table=colors[!!tex];
#ifdef X_launch_ACTORS
    unsigned layer=captured_layer_live(r[0]);
    if(mapped && layer==SPRITE_pacing && r[0]<PRECISION_SLOTS_live && gemFace_sample[r[0]]){
        unsigned mask=0;
        for(unsigned j=0;j<corners;j++){
            unsigned k=precision_live.packet_z[r[0]][j];
            const uint32_t *src=r+20+j*stride;
            float x=k?frozenGem_pause[k-1].x:(int16_t)src[1];
            float y=k?frozenGem_pause[k-1].y:(int16_t)(src[1]>>16);
            v[j].position[0]=(x+ox)*view->sx*(2.f/640.f)-1.f;
            v[j].position[1]=1.f-(y+oy)*view->sy*(2.f/480.f);
            for(unsigned c=0;c<3;c++)v[j].color[c]=table[(src[0]>>(8*c))&255];
            v[j].uv[0]=v[j].uv[1]=v[j].uv[2]=0;
            if(tex){
                v[j].uv[0]=((int)p->atlas_x-p->u0+(int)(src[2]&255)+.5f)/512.f;
                v[j].uv[1]=((int)p->atlas_y-p->v0+(int)((src[2]>>8)&255)+.5f)/X_live_HEIGHT;
            }
            mask|=outcode_live(v[j].position[0],v[j].position[1]);
        }
        *cross=mask;return n;
    }
    if(mapped && layer>=PRIMARY_live && layer<=PLAYER_live){
        if(r[0]<Faces_measure){
            if(direct && canStream_actor(r) && dualReady_dual){
                if(dual_dual(r,direct,view,table,ox,oy,layer)){*cross=96;return 3;}
            }else if(direct && canStream_actor(r)){
                *cross=64|emit_measure(r,direct,NULL,view,table,ox,oy,3,layer);
                return 3;
            }
            *cross=emit_measure(r,v,tex?p:NULL,view,table,ox,oy,corners,layer);
            return n;
        }
        miss_sample[3]++;
        actorStats_launch[2*(layer==PLAYER_live)+1]++;
    }
#endif
#ifdef X_live_SUBPIXEL
    if(!tex && !(op&2) && terrain_packet_live(r[0]) && !precision_live.lighting.mask){
        const uint16_t *a=precision_live.captured[r[0]];
        if(!((a[0]|a[1]|a[2]|(quad?a[3]:0))&0x400)){
            *cross=quad?terrain_project(r,v,NULL,view,table,ox,oy,4):terrain_project(r,v,NULL,view,table,ox,oy,3);
            return n;
        }
    }
#endif
    unsigned flags=tex?corners_tracked(r,v,p,view,table,ox,oy,1,corners,mapped):
               corners_tracked(r,v,NULL,view,table,ox,oy,0,corners,0);
    if(flags==UINT32_MAX)return 0;
    *cross=flags;
    return n;
}

static inline unsigned distinct_live(const uint32_t *r,X_gpu_GpuVertex *v,unsigned room,
        const X_gpu_TexPatch *p,X_live_Viewport *view,unsigned *cross,unsigned submitted){
    return distinct_tracked(r,v,room,p,view,cross,submitted,0,NULL);
}

/* Two contiguous ranges 012 and 123 form the original quad. The fast
 * submission writes both straight from CPU memory. Only the clipper
 * needs the duplicate pair materialized in a six-vertex input array. */
static inline void expand_live(X_gpu_GpuVertex *v){
    block_resident(v+5,v+3,sizeof *v);
    block_resident(v+4,v+2,sizeof *v);
    block_resident(v+3,v+1,sizeof *v);
}
static inline __attribute__((unused)) unsigned vertices_live(const uint32_t *r,X_gpu_GpuVertex *v,unsigned room,
                            const X_gpu_TexPatch *p,X_live_Viewport *view,unsigned *cross){
    unsigned n=distinct_live(r,v,room,p,view,cross,0);
    if(n==6)expand_live(v);
    return n;
}

/* Force a single packed transfer even on the Pentium III target where
 * a small unaligned memcpy can expand into four separate load/store pairs. */
static inline __attribute__((always_inline)) void vertex_block_frame(unsigned char *out,const unsigned char *in){
#if defined(__SSE__)
    typedef float Block_frame __attribute__((vector_size(16)));
    Block_frame v;
    __builtin_memcpy(&v,in,16);
    __builtin_memcpy(out,&v,16);
#else
    __builtin_memcpy(out,in,16);
#endif
}
/* Keep the 96-byte triangle a forward stream of constant-size writes.
 * Avoid i386 rep movsb or a call to the general copy routine. A quad's
 * second triangle reads CPU scratch, never the write-combined page. */
static inline __attribute__((always_inline)) void stream_triangle_live(X_gpu_GpuVertex *dst,const X_gpu_GpuVertex *src){
    _Static_assert(sizeof(X_gpu_GpuVertex)==32,"NV2A vertex stride");
    const unsigned char *in=(const unsigned char *)src;
    unsigned char *out=(unsigned char *)dst;
    #pragma GCC unroll 6
    for(unsigned j=0;j<96;j+=16)vertex_block_frame(out+j,in+j);
}



/* A published atlas patch proves the complete texture record, opcode,
 * length and masks. Recheck viewport and capacity before skipping the
 * general decoder. The common path only reads CPU-side capture data. */
static inline unsigned batch_project(const uint32_t *r,X_gpu_GpuVertex *v,unsigned room,
        const X_gpu_TexPatch *p,X_live_Viewport *view,unsigned *cross,unsigned submitted,X_gpu_GpuVertex *direct){
#ifdef X_live_SUBPIXEL
    if(p && !(r[5]&2) && terrain_packet_live(r[0]) && !precision_live.lighting.mask &&
       room>=6 && r[6]<r[8] && r[7]<r[9] && r[8]<1024 && r[9]<512 &&
       r[10]+1024u<2048u && r[11]+512u<1024u){
        unsigned quad=r[5]&8;
        const uint16_t *a=precision_live.captured[r[0]];
        if(!((a[0]|a[1]|a[2]|(quad?a[3]:0))&0x400)){
            unsigned w=r[8]-r[6]+1,h=r[9]-r[7]+1;
            int extra=margin_live(w);
            w+=2*extra;
            if(view->width!=w || view->height!=h){
                view->width=w;view->height=h;
                view->sx=640.f/(float)w;view->sy=480.f/(float)h;
            }
            int ox=(int32_t)r[10]-(int)r[6]+extra,oy=(int32_t)r[11]-(int)r[7];
            static float table[256];
            if(!table[255])for(unsigned j=0;j<256;j++)table[j]=x_live_channel((float)j/255.f);
            *cross=quad?terrain_project(r,v,p,view,table,ox,oy,4):terrain_project(r,v,p,view,table,ox,oy,3);
            return quad?6:3;
        }
    }
#endif
    return distinct_tracked(r,v,room,p,view,cross,submitted,1,direct);
}
