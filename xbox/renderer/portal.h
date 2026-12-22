#pragma once
#include "play.h"
#include "mesh.h"
#include "camera.h"
// The portal ring is in world space. Sky vertices stay in destination space.
typedef struct { float p[3]; uint32_t rgb; } SkyVertex_uncapped;
typedef struct { unsigned first,n; float center[3],extent[3]; } Block_uncapped;
enum { BlockLimit_uncapped=280, MaxSky_uncapped=13000 };
typedef struct { SkyVertex_uncapped *v; uint16_t *idx; unsigned unique; Block_uncapped block[BlockLimit_uncapped]; unsigned blocks,n,addr; } Sky_uncapped;
typedef struct { unsigned n,sky,color,fade; float p[8][3],normal[3]; } Gate_uncapped;
typedef struct { Gate_uncapped gate[5]; float rot[3][3]; unsigned captured; } Surface_world;
static float dot_world(const float *a,const float *b){
    return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
}
static float sin_math(const int16_t *lut,unsigned phase){
    unsigned i=(phase>>4)&255;
    return (lut[i]+(lut[(i+1)&255]-lut[i])*(phase&15)/16.f)/4096.f;
}
static const uint32_t *ring_uncapped(const uint8_t *ram,unsigned id){
    const uint32_t *table=span_terrain(ram,0x80078640,5);
    const uint32_t *r=span_terrain(ram,table[id],8);
    if(!r || r[1]<3 || r[1]>8)return NULL;
    return span_terrain(ram,table[id],8+3*r[1]);
}
// First pass sizes the allocation exactly. Second pass writes sequentially.
static int decode_uncapped(Sky_uncapped *s,const uint8_t *ram,unsigned id){
    const uint32_t *r=ring_uncapped(ram,id);
    const uint32_t *h=r?span_terrain(ram,r[0],5):NULL;
    if(!h||!h[0]||h[0]>BlockLimit_uncapped)return 0;
    const uint32_t *list=span_terrain(ram,h[1],h[0]);
    if(!list)return 0;
    unsigned cap=s->v?s->n:MaxSky_uncapped;
    unsigned limit=s->v?s->unique:MaxSky_uncapped;
    s->unique=s->n=s->blocks=0;s->addr=r[0];
    for(unsigned i=0;i<h[0];i++){
        const uint32_t *b=span_terrain(ram,list[i],6);
        if(!b)return 0;
        unsigned nv=b[3]&65535,nc=b[4]>>16,nf=b[4]&65535;
        if(nv>256||nc>256||s->n+nf*3>cap||!span_terrain(ram,list[i],6+nv+nc+2*nf))return 0;
        if(!nf)continue;
        uint16_t colors[256],map[256];
        memset(colors,255,sizeof colors);
        const uint32_t *xyz=b+6,*rgb=xyz+nv,*face=rgb+nc;
        for(unsigned start=0;start<nf;start+=24){
        if(s->blocks==BlockLimit_uncapped)return 0;
        unsigned count=nf-start>24?24:nf-start;
        Block_uncapped *g=s->block+s->blocks++;
        g->first=s->n;g->n=count*3;
        float lo[3]={1e9f,1e9f,1e9f},hi[3]={-1e9f,-1e9f,-1e9f};
        for(unsigned j=0;j<count;j++,face+=2)for(int l=22;l>=2;l-=10){
            unsigned vi=face[0]>>l&255,ci=face[1]>>l&255;
            if(vi>=nv||ci>=nc)return 0;
            if(colors[vi]!=ci){
                if(s->unique>=limit)return 0;
                colors[vi]=ci;map[vi]=s->unique++;
            }
            if(!s->v){s->n++;continue;}
            unsigned p=xyz[vi];
            SkyVertex_uncapped v={{64.f*((int16_t)(b[3]>>16)+(int)(p>>21)),
                64.f*(-(int16_t)b[2]+(int)(p>>10&2047)),
                64.f*(-(int16_t)(b[2]>>16)+(int)(p&1023))},rgb[ci]|0xff000000u};
            for(int k=0;k<3;k++){
                if(v.p[k]<lo[k])lo[k]=v.p[k];
                if(v.p[k]>hi[k])hi[k]=v.p[k];
            }
            s->idx[s->n++]=map[vi];s->v[map[vi]]=v;
        }
        for(int k=0;k<3;k++){
            g->center[k]=(hi[k]+lo[k])*.5f;
            g->extent[k]=(hi[k]-lo[k])*.5f+1.f;
        }
        }
    }
    return s->n!=0;
}
static void snapshot_uncapped(Surface_world *s,const uint8_t *ram,const Rings_world *rings){
    memset(s,0,sizeof *s);
    if(!rings->mask)return;
    if(rings->valid){
        // outMtx is already vertically scaled. Undo the guest axis packing
        // (world x,y,z -> -y,-z,x), preserving the game's fixed-point rows.
        s->captured=1;
        for(int k=0;k<3;k++){
            const int16_t *r=rings->projection+3*k;
            s->rot[k][0]=r[2]/4096.f;
            s->rot[k][1]=-r[0]/4096.f;
            s->rot[k][2]=-r[1]/4096.f;
        }
    }
#ifdef REFERENCE_profile
    else {
    const int16_t *lut=(const int16_t*)span_terrain(ram,0x8006cbf8,128);
    unsigned angle=*span_terrain(ram,0x80075858,1),tilt=*span_terrain(ram,0x800758fc,1),yaw=*span_terrain(ram,0x80076e20,1);
    extern unsigned angle_profile; if(angle_profile)angle=angle_profile-1;
    float cs=sin_math(lut,angle+1024),sn=sin_math(lut,angle);
    float ct=sin_math(lut,tilt+1024),st=sin_math(lut,tilt);
    float fx=sin_math(lut,yaw+1024),fy=sin_math(lut,yaw);
    for(int k=0;k<3;k++){
        float x=k==0?cs:k==1?sn:0,y=k==0?-sn:k==1?cs:0,z=k==2;
        float f=x*fx+y*fy,d=(ct-1)*f+st*z;
        s->rot[k][0]=x+fx*d;s->rot[k][1]=y+fy*d;s->rot[k][2]=ct*z-st*f;
    }
    }
#endif
    for(unsigned i=0;i<5;i++)if(rings->mask&(1u<<i)){
        const uint32_t *r=ring_uncapped(ram,i);
        if(!r){telemetry_world[8]++;telemetry_world[12]++;continue;}
        Gate_uncapped *g=s->gate+i;
        const uint32_t *sky=span_terrain(ram,r[0],5);
        for(int k=0;k<3;k++)g->normal[k]=(int32_t)r[k+2]/4096.f;
        g->n=r[1];g->sky=(sky && (rings->sky&(1u<<i)))?r[0]:0;
        g->color=g->sky?sky[4]:rings->color[i];
        if(rings->fog&(1u<<i)){
            g->color=rings->color[i];
            g->fade=rings->fade[i]>4096?4096:rings->fade[i];
        }
        for(unsigned j=0;j<g->n;j++)for(int k=0;k<3;k++)g->p[j][k]=(int32_t)r[8+3*j+k];
    }
}
static void skyMatrix_uncapped(float m[5][4],const Surface_world *s,const Camera_model *cam){
    memset(m,0,5*4*sizeof(float));
#ifdef REFERENCE_profile
    if(!s->captured){
        float base[5][4];projection_model(cam,1,base);
        for(int row=0;row<3;row++)for(int j=0;j<3;j++)m[row][j]=dot_world(base[row],s->rot[j]);
        return;
    }
#endif
    for(int j=0;j<3;j++){
        float z=s->rot[2][j];
        m[2][j]=z;
        m[0][j]=320*z+cam->fx*s->rot[0][j];
        m[1][j]=240*z+(cam->fy*1.6f)*s->rot[1][j];
    }
}
// A conservative box test rejects offscreen sectors. Mixed sectors require
// clipping because the native shader emits post-divide screen coordinates.
static float span_uncapped(const Block_uncapped *b,const float *p){
    return __builtin_fabsf(p[0])*b->extent[0]+__builtin_fabsf(p[1])*b->extent[1]+__builtin_fabsf(p[2])*b->extent[2];
}
static int classify_uncapped(const Block_uncapped *b,float m[5][4],const float limits[4]){
    float z=dot_world(b->center,m[2]),r=span_uncapped(b,m[2]);
    if(z+r<Near_terrain)return 0;
    for(int k=0;k<4;k++){
        float p[3];
        for(int l=0;l<3;l++)p[l]=(m[k/2][l]-limits[k]*m[2][l])*(k&1?-1:1);
        if(dot_world(p,b->center)+span_uncapped(b,p)<0)return 0;
    }
    return z-r>=Near_terrain?1:2;
}
static unsigned mask_uncapped(const Gate_uncapped *g,float m[5][4],Vertex_terrain dst[36],float bounds[4]){
    unsigned n=0;
    bounds[0]=640;bounds[1]=0;bounds[2]=480;bounds[3]=0;
    for(unsigned i=2;i<g->n;i++){
        Vertex_terrain v[3]={0};float d[3];
        for(int j=0;j<3;j++){
            memcpy(v[j].a,g->p[j?i-2+j:0],12);
            for(int k=0;k<3;k++)v[j].a[k+3]=((g->color>>(8*k))&255)/255.f;
            d[j]=dot_world(v[j].a,m[2])+m[2][3]-Near_terrain;
        }
        n+=clip_terrain(v,d,dst+n);
    }
    for(unsigned i=0;i<n;i++){
        float *a=dst[i].a,z=dot_world(a,m[2])+m[2][3];
        for(int k=0;k<2;k++){
            float x=(dot_world(a,m[k])+m[k][3])/z;
            if(x-2<bounds[2*k])bounds[2*k]=x-2;
            if(x+2>bounds[2*k+1])bounds[2*k+1]=x+2;
        }
    }
    if(bounds[0]>=640||bounds[1]<=0||bounds[2]>=480||bounds[3]<=0)return 0;
    if(bounds[0]<0)bounds[0]=0;
    if(bounds[2]<0)bounds[2]=0;
    if(bounds[1]>640)bounds[1]=640;
    if(bounds[3]>480)bounds[3]=480;
    return n;
}
static unsigned clipSky_uncapped(const SkyVertex_uncapped *src,const float *depth,Vertex_terrain *dst){
    Vertex_terrain v[3]={0};float d[3];
    for(int k=0;k<3;k++){
        SkyVertex_uncapped a=src[k];
        memcpy(v[k].a,a.p,sizeof a.p);
        for(int j=0;j<3;j++)v[k].a[3+j]=((a.rgb>>(8*j))&255)/255.f;
        d[k]=dot_world(a.p,depth)-Near_terrain;
    }
    return clip_terrain(v,d,dst);
}

static unsigned code_profile(const float *p,float m[5][4],const float *lim){
    float x=dot_world(p,m[0]),y=dot_world(p,m[1]),z=dot_world(p,m[2]);
    return (z<Near_terrain)|((x<lim[0]*z)<<1)|((x>lim[1]*z)<<2)|
        ((y<lim[2]*z)<<3)|((y>lim[3]*z)<<4);
}

// Match DPCS with a 12-bit fraction. Colour channels are packed R,G,B,command.
static unsigned fog_render(unsigned src,unsigned dst,unsigned fade){
    unsigned rgb=0xff000000u;
    for(int k=0;k<24;k+=8){
        unsigned a=(src>>k)&255,b=(dst>>k)&255;
        rgb|=((a*(4096-fade)+b*fade)>>12)<<k;
    }
    return rgb;
}
// Hash decoded triangles in submission order, independent of index sharing.
static unsigned fingerprint_render(const Sky_uncapped *s){
    unsigned h=2166136261u;
    for(unsigned i=0;i<s->n;i++){
        const SkyVertex_uncapped *v=s->v+s->idx[i];
        for(int k=0;k<3;k++)h=(h^(unsigned)(int)v->p[k])*16777619u;
        h=(h^v->rgb)*16777619u;
    }
    return h;
}

// Mixed triangles can project thousands of pixels beyond the hardware viewport.
// Clip in homogeneous space against near and all four padded mask edges.
// A triangle clipped by five planes has at most eight corners (six triangles).
static unsigned clipBounds_render(SkyVertex_uncapped *tri,float m[5][4],const float *bounds){
    Vertex_terrain poly[2][8]={0};
    unsigned n=3;
    for(int i=0;i<3;i++){
        memcpy(poly[0][i].a,tri[i].p,12);
        for(int j=0;j<3;j++)poly[0][i].a[j+3]=(tri[i].rgb>>(8*j))&255;
    }
    for(unsigned k=0;k<5;k++){
        Vertex_terrain *in=poly[k&1],*out=poly[1-(k&1)];
        float d[8];
        for(unsigned i=0;i<n;i++){
            float z=dot_world(in[i].a,m[2]);
            d[i]=k==4?z-Near_terrain:(dot_world(in[i].a,m[k/2])-bounds[k]*z)*(k&1?-1:1);
        }
        unsigned used=0;
        for(unsigned i=0,j=n-1;i<n;j=i++){
            if((d[i]<0)!=(d[j]<0)){
                if(used>=8)return 0;
                float t=d[j]/(d[j]-d[i]);
                for(unsigned c=0;c<6;c++)out[used].a[c]=in[j].a[c]+t*(in[i].a[c]-in[j].a[c]);
                used++;
            }
            if(d[i]>=0){
                if(used>=8)return 0;
                out[used++]=in[i];
            }
        }
        if(used<3)return 0;
        n=used;
    }
    unsigned count=0;
    for(unsigned i=2;i<n;i++)for(unsigned j=0;j<3;j++){
        float *v=poly[1][j?i+j-2:0].a;
        memcpy(tri[count].p,v,12);
        unsigned rgb=0xff000000;
        for(unsigned c=0;c<3;c++)rgb|=(unsigned)(v[3+c]+.5f)<<(8*c);
        tri[count++].rgb=rgb;
    }
    return count;
}
