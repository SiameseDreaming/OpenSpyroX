#pragma once
#include <stdint.h>
#include <string.h>

typedef struct { float a[8]; } Vertex_terrain;
enum { TerrainLimit_match=42000, Max_terrain=52500, Near_terrain=256 };
// Positions are hot in culling. Expand the byte colours and exact half-texel
// coordinates only at initial upload or when a face needs software clipping.
typedef struct {float a[3]; uint32_t rgb; uint16_t u,v;} Cached_sky;
static inline Vertex_terrain expand_sky(const Cached_sky *p){
    return (Vertex_terrain){{p->a[0],p->a[1],p->a[2],(p->rgb&255)/255.f,
        (p->rgb>>8&255)/255.f,(p->rgb>>16&255)/255.f,p->u/1024.f,p->v/2048.f}};
}
typedef struct {
    Cached_sky v[Max_terrain];
    unsigned count, faces, chunks, tiles, skyEnd, tint, large;
    struct { float xyz[3],radius; unsigned start,end; } bounds[256];
    int16_t normal[TerrainLimit_match/3][3];
} Mesh_terrain;

static int offsetUV_pause[128];
static inline unsigned slotUV_pause(unsigned id){return id+offsetUV_pause[id];}
static inline int shiftUV_pause(const Cached_sky *v){
    unsigned id=(v->v>>7)*8+(v->u>>7);
    return id<128?offsetUV_pause[id]:0;
}
static inline Vertex_terrain animatedVertex_pause(const Cached_sky *v){
    Vertex_terrain p=expand_sky(v);
    int shift=shiftUV_pause(v);
    if(shift){
        int id=(v->v>>7)*8+(v->u>>7),dst=id+shift;
        p.a[6]+=((dst%8)-(id%8))*.125f;
        p.a[7]+=((dst/8)-(id/8))*.0625f;
    }
    return p;
}
static const uint32_t *span_terrain(const uint8_t *ram,unsigned addr,unsigned words){
    unsigned off=addr-0x80000000u;
    if((off&3)||off>=2097152||words>(2097152-off)/4)return NULL;
    return (const uint32_t *)(ram+off);
}

static int decode_terrain(Mesh_terrain *m,const uint8_t *ram){
    // Quad source order ABCD, strip order ABDC. Triangle C and D coincide.
    static const unsigned strip[6]={0,1,3,1,3,2};
    static const unsigned corners[8][4]={
        {0,1,2,3},{1,3,0,2},{3,2,1,0},{2,0,3,1},
        {0,2,1,3},{1,0,3,2},{3,1,2,0},{2,3,0,1}
    };
    const uint32_t *world=span_terrain(ram,0x800785a8,9);
    m->count=m->faces=0;
    m->chunks=world[1];m->tiles=world[8];
    if(!m->chunks||m->chunks>256||!m->tiles||m->tiles>128)return 0;
    const uint32_t *table=span_terrain(ram,world[0],m->chunks);
    if(!table||!span_terrain(ram,world[7],42*m->tiles))return 0;
    // Artisans material 0 has a separate 4x4 array of full 32px tiles.
    // Reserve the bottom-left 128px square only when the detail records agree.
    const uint32_t *detail=span_terrain(ram,world[7],42*m->tiles);
    m->large=m->tiles<112;
    for(unsigned j=5;j<21;j++)
        if(((detail[2*j+1]-detail[2*j])&255)!=31 || ((detail[2*j+1]>>28)&7))m->large=0;
    for(unsigned i=0;i<m->chunks;i++){
        const uint32_t *h=span_terrain(ram,table[i],7);
        if(!h)return 0;
        unsigned nv=h[5]&255,nc=h[5]>>8&255,nf=h[5]>>16&255;
        unsigned start=7+(h[5]>>24);
        if(!span_terrain(ram,table[i],start+nv+2*nc+4*nf))return 0;
        m->bounds[i].start=m->count;
        m->bounds[i].xyz[0]=(h[0]>>16)*16;
        m->bounds[i].xyz[1]=(h[0]&65535)*16;
        m->bounds[i].xyz[2]=(h[1]>>16)*16;
        m->bounds[i].radius=((h[1]&65535)+2)*16;
        const uint32_t *xyz=h+start,*rgb=xyz+nv,*face=rgb+nc*2;
        for(unsigned j=0;j<nf;j++,face+=4){
            // 0xff is a Gouraud face. A neutral atlas tile cancels the 2x modulation.
            unsigned plain=(face[2]&255)==255;
            unsigned id=face[2]&127,orient=0;
            unsigned n=((face[0]^(face[0]>>8))&255)?6:3;
            // Triangle rotation is in the texture word. Quads already have
            // their corners ordered. Flags 3..5 adjust ordering-table depth.
            if(n==3)orient=face[2]>>8&3;
            if(plain)id=m->tiles;
            if((!plain && id>=m->tiles)||id>=128||m->count+n>TerrainLimit_match)return 0;
            m->faces++;
            for(unsigned k=0;k<n;k++){
                unsigned shift=24-strip[k]*8;
                unsigned vi=face[0]>>shift&255,ci=face[1]>>shift&255;
                if(vi>=nv||ci>=nc)return 0;
                static const unsigned order[6]={0,1,2,1,2,3};
                unsigned p=xyz[vi],c=rgb[ci],uv=corners[orient][order[k]];
                unsigned large=m->large && id==0;
                m->v[m->count++]=(Cached_sky){{
                    16*((h[2]>>16)+(p>>21)),16*((h[2]&65535)+(p>>10&2047)),
                    16*((h[3]>>16)+(p&1023))},c,
                    (id%8)*128+1+(uv&1)*(large?254:126),
                    (large?1792:(id/8)*128)+1+(uv>>1)*(large?254:126)};
            }
            for(unsigned t=m->count-n;t<m->count;t+=3){
                float normal[3];
                float sign=(face[3]&4)?0.f:(face[3]&2)?1.f:-1.f;
                if(t==m->count-n+3)sign=-sign;
                float *a=m->v[t].a,*b=m->v[t+1].a,*d=m->v[t+2].a;
                for(unsigned l=0;l<3;l++){
                    unsigned u=(l+1)%3,v=(l+2)%3;
                    normal[l]=sign*((b[u]-a[u])*(d[v]-a[v])-(b[v]-a[v])*(d[u]-a[u]));
                }
                float scale=1.f/256.f;
                for(unsigned l=0;l<3;l++)while(__builtin_fabsf(normal[l]*scale)>32767.f)scale*=.5f;
                for(unsigned l=0;l<3;l++)m->normal[t/3][l]=(int16_t)(normal[l]*scale);
            }
        }
        m->bounds[i].end=m->count;
    }
    return m->count!=0;
}

// Only triangles intersecting the near plane need new vertices.
static unsigned clip_terrain(const Vertex_terrain *v,const float d[3],Vertex_terrain *out){
    Vertex_terrain poly[4];
    unsigned n=0;
    for(unsigned i=0,j=2;i<3;j=i++){
        if((d[i]>=0)!=(d[j]>=0)){
            float f=d[j]/(d[j]-d[i]);
            for(unsigned k=0;k<8;k++)poly[n].a[k]=v[j].a[k]+f*(v[i].a[k]-v[j].a[k]);
            n++;
        }
        if(d[i]>=0)poly[n++]=v[i];
    }
    if(n<3)return 0;
    memcpy(out,poly,3*sizeof(*out));
    if(n==3)return 3;
    out[3]=poly[0];out[4]=poly[2];out[5]=poly[3];
    return 6;
}

// EmitSkyMesh uses camera-relative coordinates and byte offsets into two tables.
static int sky_camera(Mesh_terrain *m,const uint8_t *ram){
    const uint32_t *sky=span_terrain(ram,0x80077780,5);
    m->tint=sky[4];
    if(!sky[0]){m->skyEnd=m->count;return 1;}
    if(sky[0]>256)return 0;
    const uint32_t *list=span_terrain(ram,sky[1],sky[0]);
    if(!list)return 0;
    m->skyEnd=m->count;
    for(unsigned i=0;i<sky[0];i++){
        const uint32_t *h=span_terrain(ram,list[i],6);
        if(!h)return 0;
        unsigned nv=h[3]&65535,nc=h[4]>>16,nf=h[4]&65535;
        if(!span_terrain(ram,list[i],6+nv+nc+2*nf)||m->skyEnd+3*nf>Max_terrain)return 0;
        const uint32_t *xyz=h+6,*rgb=xyz+nv,*f=rgb+nc;
        for(unsigned j=0;j<nf;j++,f+=2)for(int shift=22;shift>=2;shift-=10){
            unsigned vi=f[0]>>shift&255,ci=f[1]>>shift&255;
            if(vi>=nv||ci>=nc)return 0;
            unsigned p=xyz[vi],c=rgb[ci];
            int x=(int16_t)(h[3]>>16)+(int)(p>>21);
            int y=-(int16_t)h[2]+(int)(p>>10&2047);
            int z=-(int16_t)(h[2]>>16)+(int)(p&1023);
            m->v[m->skyEnd++]=(Cached_sky){{64*x,64*y,64*z},c,0,0};
        }
    }
    return 1;
}

static int visible_camera(const float *centre,float radius,const float *eye,const float matrix[5][4]){
    float d[3]={0};
    for(unsigned i=0;i<3;i++)for(unsigned j=0;j<3;j++)
        d[i]+=matrix[i][j]*(centre[j]-eye[j]);
    return d[2]+radius>=Near_terrain && d[0]>=-505*radius && d[0]<=640*d[2]+505*radius &&
           d[1]>=-458*radius && d[1]<=480*d[2]+458*radius;
}
