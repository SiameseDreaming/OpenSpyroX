#include "native_copy.h"
/* Clip in the decoder's normalized viewport before the NV2A transform.
 * Position.w is constant. Clip the three UV lanes together before the texture divide.
 * A triangle clipped against four planes produces at most seven corners. */
static inline unsigned outcode_live(float x,float y){
    return (x<-1.f)|((x>1.f)<<1)|((y<-1.f)<<2)|((y>1.f)<<3);
}
static unsigned span_live(const X_gpu_GpuVertex *v){
    float span=0;
    for(unsigned d=0;d<2;d++){
        float lo=v[0].position[d],hi=lo;
        for(unsigned j=1;j<3;j++){
            float f=v[j].position[d];
            if(f<lo)lo=f;
            if(f>hi)hi=f;
        }
        float size=(hi-lo)*(d?240.f:320.f);
        if(size>span)span=size;
    }
    return (unsigned)(span+.5f);
}
/* Read both ends by reference, writing each interpolated corner once.
 * Always interpolate in increasing coordinate order on the clipping axis. */
static inline void cut_live(X_gpu_GpuVertex *out,const X_gpu_GpuVertex *a,const X_gpu_GpuVertex *b,unsigned axis,float limit){
    if(a->position[axis]>b->position[axis]){const X_gpu_GpuVertex *swap=a;a=b;b=swap;}
    float t=(limit-a->position[axis])/(b->position[axis]-a->position[axis]);
    if(t<0)t=0;
    if(t>1)t=1;
#if defined(__SSE__)
    /* Two exact SSE1 blocks cover XY, RGB and UVQ. */
    _Static_assert(sizeof *out==8*sizeof(float),"vertex stride");
    typedef float Four_tour __attribute__((vector_size(16)));
    Four_tour weights={t,t,t,t};
    for(unsigned i=0;i<32;i+=16){
        Four_tour va,vb;
        __builtin_memcpy(&va,(const unsigned char *)a+i,16);
        __builtin_memcpy(&vb,(const unsigned char *)b+i,16);
        Four_tour result=va+weights*(vb-va);
        __builtin_memcpy((unsigned char *)out+i,&result,16);
    }
#else
    for(unsigned j=0;j<3;j++){
        if(j<2)out->position[j]=a->position[j]+t*(b->position[j]-a->position[j]);
        out->uv[j]=a->uv[j]+t*(b->uv[j]-a->uv[j]);
    }
    for(unsigned j=0;j<3;j++)out->color[j]=a->color[j]+t*(b->color[j]-a->color[j]);
#endif
    out->position[axis]=limit;
}
static unsigned triangle_live(const X_gpu_GpuVertex *src,X_gpu_GpuVertex *dst){
    X_gpu_GpuVertex tmp[2][8];
    unsigned n=3,mask=0,common=15,bank=0,exterior=0;
    /* A convex combination cannot cross a plane containing all vertices. */
    for(unsigned i=0;i<3;i++){
        unsigned code=outcode_live(src[i].position[0],src[i].position[1]);
        mask|=code;common&=code;exterior|=(code!=0)<<i;
    }
    if(common)return 0;
    if(!mask){block_resident(dst,src,3*sizeof *src);return 3;}
    /* One plane, no on-plane endpoints. Emit the exact fan in
     * traversal order without the two general polygon scratch banks. */
    if(!(mask&(mask-1))){
        unsigned axis=mask>=4;
        float limit=(mask&10)?1.f:-1.f;
        const X_gpu_GpuVertex *a=src,*b=src+1,*c=src+2;
        if(a->position[axis]!=limit && b->position[axis]!=limit && c->position[axis]!=limit){
#define CUT_project(i,l,r) cut_live(dst+(i),l,r,axis,limit)
#define COPY_project(i,l) block_resident(dst+(i),l,sizeof *dst)
            switch(exterior){
            case 1: CUT_project(0,c,a);CUT_project(1,a,b);COPY_project(2,b);COPY_project(5,c);break;
            case 2: COPY_project(0,a);CUT_project(1,a,b);CUT_project(2,b,c);COPY_project(5,c);break;
            case 4: CUT_project(0,c,a);COPY_project(1,a);COPY_project(2,b);CUT_project(5,b,c);break;
            case 3: CUT_project(0,c,a);CUT_project(1,b,c);COPY_project(2,c);return 3;
            case 5: CUT_project(0,a,b);COPY_project(1,b);CUT_project(2,b,c);return 3;
            case 6: CUT_project(0,c,a);COPY_project(1,a);CUT_project(2,a,b);return 3;
            default: __builtin_unreachable();
            }
            COPY_project(3,dst);COPY_project(4,dst+2);
#undef CUT_project
#undef COPY_project
            return 6;
        }
    }
    const X_gpu_GpuVertex *v=src;
    for(unsigned plane=0;plane<4 && n>=3;plane++){
        if(!(mask&(1u<<plane)))continue;
        unsigned axis=plane>>1,used=0;
        float limit=(plane&1)?1.f:-1.f;
        X_gpu_GpuVertex *w=tmp[bank^1];
        for(unsigned j=0;j<n;j++){
            const X_gpu_GpuVertex *a=&v[j?j-1:n-1],*b=&v[j];
            float da=a->position[axis]*limit-1.f,db=b->position[axis]*limit-1.f;
            if((da<0 && db>0)||(da>0 && db<0)){
                if(used>=7)return 16;
                cut_live(&w[used++],a,b,axis,limit);
            }
            if(db<=0){
                if(used>=7)return 16;
                block_resident(w+used++,b,sizeof *b);
            }
        }
        n=used;bank^=1;v=w;
    }
    unsigned count=0;
    for(unsigned j=2;j<n;j++){
        block_resident(dst+count++,tmp[bank],sizeof *dst);
        block_resident(dst+count++,tmp[bank]+j-1,sizeof *dst);
        block_resident(dst+count++,tmp[bank]+j,sizeof *dst);
    }
    return count;
}
/* Screen-span telemetry belongs to the endpoint only. Retain every
 * clipping and capacity check in both views. */
static __attribute__((noinline)) unsigned clip_view_native(X_gpu_GpuVertex *dst,const X_gpu_GpuVertex *src,unsigned n,
                           unsigned capacity,Xbox_gpu_GpuStats *g,unsigned measure){
    X_gpu_GpuVertex result[30];
    unsigned used=0,before=0,after=0;
    for(unsigned k=0;k<n;k+=3){
        unsigned span=measure?span_live(src+k):0;
        if(span>before)before=span;
        unsigned count=triangle_live(src+k,result+used);
        if(count>15 || used+count>capacity){
            ++g->clip_fallback;
            words_resident(dst,src,n*(sizeof *src/4));
            return n;
        }
        used+=count;
    }
    /* Retain a zero-area draw when the batch would otherwise disappear. */
    if(!used){
        memset(result,0,3*sizeof *result);
        used=3;
    }
    if(measure)for(unsigned k=0;k<used;k+=3){
        unsigned span=span_live(result+k);
        if(span>after)after=span;
    }
    ++g->clipped;
    if(before>g->in_span)g->in_span=before;
    if(after>g->out_span)g->out_span=after;
    words_resident(dst,result,used*(sizeof *dst/4));
    return used;
}
static unsigned clipped_live(X_gpu_GpuVertex *dst,const X_gpu_GpuVertex *src,unsigned n,
                           unsigned capacity,Xbox_gpu_GpuStats *g){
    return clip_view_native(dst,src,n,capacity,g,1);
}
