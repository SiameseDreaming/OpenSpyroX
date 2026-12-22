#pragma once
#include "mesh.h"
// Immutable frame samples. The draw thread never rereads the animation clock.
enum { Tracks_world=32, Points_world=1536 };
typedef struct {unsigned id,first,n; } Track_world;
typedef struct {Track_world track[Tracks_world]; unsigned count,used,dirty; float xyz[Points_world][3];} Sample_world;
static uint16_t baseline_world[Points_world][3];
static unsigned dirty_world(const Sample_world *s){
    unsigned mask=0;
    for(unsigned i=0;i<s->count;i++){
        Track_world t=s->track[i];
        for(unsigned j=t.first;j<t.first+t.n;j++){
            const float *v=s->xyz[j];const uint16_t *b=baseline_world[j];
            if(v[0]!=16*b[0] || v[1]!=16*b[1] || v[2]!=16*b[2]){
                mask|=1u<<i;break;
            }
        }
    }
    return mask;
}
static int sample_world(Sample_world *out,const uint8_t *ram){
    const uint32_t *world=span_terrain(ram,0x800785a8,2),*list=span_terrain(ram,0x80078580,2);
    out->count=out->used=out->dirty=0;
    if(!world[1] || world[1]>255 || list[0]>Tracks_world)return 0;
    const uint32_t *table=span_terrain(ram,world[0],world[1]),*anim=span_terrain(ram,list[1],list[0]);
    if(!table||!anim)return 0;
    for(unsigned j=0;j<list[0];j++){
        const uint32_t *a=span_terrain(ram,anim[j],3);
        if(!a)return 0;
        unsigned chunk=a[1]&65535,bytes=a[1]>>16,step=a[0]>>16&255;
        if(chunk>=world[1] || !bytes || (bytes&3) || out->used+bytes/4>Points_world ||
           a[2]<20+step*8 || a[2]>65536 || !span_terrain(ram,anim[j],5+step*2))return 0;
        const uint32_t *h=span_terrain(ram,table[chunk],7);
        if(!h || bytes/4>(h[5]&255))return 0;
        unsigned key=a[4+step*2],base=anim[j]+a[2],blend=key&255;
        const uint32_t *x=span_terrain(ram,base+(key>>8&255)*bytes,bytes/4);
        const uint32_t *y=blend?span_terrain(ram,base+(key>>16&255)*bytes,bytes/4):x;
        if(!x||!y)return 0;
        out->track[j]=(Track_world){chunk,out->used,bytes/4};
        for(unsigned k=0;k<bytes/4;k++){
            float *p=out->xyz[out->used++];
            for(unsigned l=0;l<3;l++){
                unsigned shift=l==0?21:l==1?10:0,mask=l==2?1023:2047;
                int left=x[k]>>shift&mask,right=y[k]>>shift&mask;
                unsigned origin=l==1?h[2]&65535:h[2+(l==2)]>>16;
                p[l]=16.f*(origin+left)+(right-left)*(blend/16.f);
            }
        }
        out->count++;
    }
    out->dirty=dirty_world(out);
    return 1;
}
static void sampleCopy_pause(Sample_world *dst,const Sample_world *src){
    dst->count=src->count;dst->used=src->used;dst->dirty=src->dirty;
    memcpy(dst->track,src->track,src->count*sizeof *src->track);
    memcpy(dst->xyz,src->xyz,src->used*sizeof *src->xyz);
}
static void average_world(Sample_world *half,const Sample_world *a,const Sample_world *b){
    if(a->count!=b->count || a->used!=b->used || memcmp(a->track,b->track,b->count*sizeof(Track_world))){
        sampleCopy_pause(half,b);return;
    }
    half->count=b->count;half->used=b->used;half->dirty=b->dirty|a->dirty;
    memcpy(half->track,b->track,b->count*sizeof(Track_world));
    for(unsigned j=0;j<b->used;j++)for(unsigned l=0;l<3;l++)
        half->xyz[j][l]=(a->xyz[j][l]+b->xyz[j][l])*.5f;
}
// Per-corner indices follow the original strip split, including UV seams.
static unsigned char indices_world[9216];
static unsigned offsets_world[256],mask_world[256];
static int map_world(const Mesh_terrain *m,const uint8_t *ram,const Sample_world *s){
    unsigned used=0;
    const uint32_t *table=span_terrain(ram,span_terrain(ram,0x800785a8,2)[0],m->chunks);
    memset(offsets_world,0,sizeof offsets_world);memset(mask_world,0,sizeof mask_world);
    if(!table)return 0;
    for(unsigned i=0;i<s->count;i++){
        unsigned id=s->track[i].id;
        if(id>=m->chunks)return 0;
        const uint32_t *h=span_terrain(ram,table[id],7);
        if(!h)return 0;
        unsigned nf=h[5]>>16&255,start=7+(h[5]>>24)+(h[5]&255)+2*(h[5]>>8&255);
        if(!span_terrain(ram,table[id],start+nf*4))return 0;
        offsets_world[id]=used+1;mask_world[id]=1u<<i;
        const uint32_t *xyz=h+7+(h[5]>>24);
        for(unsigned j=0;j<s->track[i].n;j++){
            unsigned p=xyz[j];
            uint16_t *b=baseline_world[s->track[i].first+j];
            b[0]=(h[2]>>16)+(p>>21);b[1]=(h[2]&65535)+(p>>10&2047);
            b[2]=(h[3]>>16)+(p&1023);
        }
        for(unsigned j=0;j<nf;j++){
            unsigned word=h[start+4*j],n=((word^(word>>8))&255)?6:3;
            static const unsigned shifts[]={24,16,0,16,0,8};
            if(used+n>sizeof indices_world)return 0;
            for(unsigned k=0;k<n;k++)indices_world[used++]=word>>shifts[k];
        }
        if(used+1-offsets_world[id]!=m->bounds[id].end-m->bounds[id].start)return 0;
    }
    return 1;
}
// TickCutsceneBundleLoadStream uses UnpackWorldDataChunks(...,1).
// Only geometry and sky are supplied. Gameplay pointers may be stale.
static int prepareTracks_render(const Mesh_terrain *mesh,const uint8_t *ram,Sample_world *sample,int reduced){
    if(reduced){
        sample->count=sample->used=sample->dirty=0;
        memset(offsets_world,0,sizeof offsets_world);
        memset(mask_world,0,sizeof mask_world);
        return 0;
    }
    if(!sample_world(sample,ram))return -9;
    return map_world(mesh,ram,sample)?0:-10;
}
static unsigned deform_world(const Mesh_terrain *m,const Sample_world *s,unsigned i,const float *depth,
                           Vertex_terrain *dst,unsigned room,unsigned *overflow){
    const Track_world *t=&s->track[i];
    unsigned id=t->id,first=m->bounds[id].start,end=m->bounds[id].end,n=0;
    if(!offsets_world[id])return 0;
    for(unsigned j=first;j<end;j+=3){
        Vertex_terrain v[3]; float d[3];

        for(unsigned k=0;k<3;k++){
            v[k]=animatedVertex_pause(m->v+j+k);
            unsigned idx=indices_world[offsets_world[id]-1+j-first+k];
            float *p=v[k].a;
            if(idx<t->n)memcpy(p,s->xyz[t->first+idx],3*sizeof(float));
            d[k]=p[0]*depth[0]+p[1]*depth[1]+p[2]*depth[2]+depth[3]-Near_terrain;
        }
        if(d[0]<0 && d[1]<0 && d[2]<0)continue;
        if(d[0]>=0 && d[1]>=0 && d[2]>=0 && n+3<=room){
            memcpy(dst+n,v,sizeof v);n+=3;continue;
        }
        if(n+6>room){(*overflow)++;break;}
        n+=clip_terrain(v,d,dst+n);
    }
    return n;
}
