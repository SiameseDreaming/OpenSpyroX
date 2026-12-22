#pragma once
#include "mesh.h"
// Solve barycentric height at the footprint, independently of the view ray.
// A near-vertical triangle or another storey must not pull a decal onto a wall.
static int height_pause(const Cached_sky *t,const float *p,float *best){
    const float *a=t[0].a,*b=t[1].a,*c=t[2].a;
    float dx=p[0]-a[0],dy=p[1]-a[1],u=b[0]-a[0],v=b[1]-a[1],s=c[0]-a[0],w=c[1]-a[1];
    float area=u*w-v*s,l=dx*w-dy*s,r=u*dy-v*dx;
    if(area<0){area=-area;l=-l;r=-r;}
    if(area<1 || l<0 || r<0 || l+r>area)return 0;
    float h=b[2]-a[2],k=c[2]-a[2],nx=v*k-h*w,ny=h*s-u*k;
    if(area*area<.25f*(nx*nx+ny*ny))return 0;
    float dz=a[2]+(l*h+r*k)/area-p[2];
    if(__builtin_fabsf(dz)>=__builtin_fabsf(*best))return 0;
    *best=dz;return 1;
}
static int scanFloor_actor(const Mesh_terrain *m,const float *p,unsigned *last,float *dz){
    *dz=160;
    if(*last+2<m->count && height_pause(m->v+*last,p,dz) && __builtin_fabsf(*dz)<32)return 1;
    for(unsigned i=0;i<m->chunks;i++){
        const float *o=m->bounds[i].xyz;float r=m->bounds[i].radius;
        if(__builtin_fabsf(p[0]-o[0])>r || __builtin_fabsf(p[1]-o[1])>r ||
           __builtin_fabsf(p[2]-o[2])>r+160)continue;
        for(unsigned j=m->bounds[i].start;j<m->bounds[i].end;j+=3)
            if(height_pause(m->v+j,p,dz)){
                *last=j;
                if(__builtin_fabsf(*dz)<8)return 1;
            }
    }
    return *dz!=160;
}

// Cell lists retain source chunk and triangle order, including overlapping
// floors. Cache geometry only. Every sample still uses its own height and ray.
enum { Side_actor=128, Cells_actor=Side_actor*Side_actor, Links_actor=147456 };
static struct {
    const Mesh_terrain *mesh;
    float origin[2],scale[2];
    unsigned start[Cells_actor+1];
    uint16_t face[Links_actor];
    uint8_t chunk[TerrainLimit_match/3];
} grid_actor;

static int cell_actor(float v,int k){
    float x=(v-grid_actor.origin[k])*grid_actor.scale[k];
    return x<=0?0:x>=Side_actor?Side_actor-1:(int)x;
}
static void indexFloor_actor(const Mesh_terrain *m){
    grid_actor.mesh=NULL;
    if(!m->count || m->count>TerrainLimit_match || m->chunks>256)return;
    for(int k=0;k<2;k++){
        float lo=m->v[0].a[k],hi=lo;
        for(unsigned j=1;j<m->count;j++){
            float x=m->v[j].a[k];
            if(x<lo)lo=x;
            if(x>hi)hi=x;
        }
        grid_actor.origin[k]=lo;
        grid_actor.scale[k]=Side_actor/(hi-lo+1);
    }
    unsigned *s=grid_actor.start;
    // Count, prefix-sum, then fill backwards so no write cursor array is needed.
    for(int pass=0;pass<2;pass++){
        if(!pass)memset(s,0,sizeof grid_actor.start);
        unsigned total=0;
        for(unsigned i=m->chunks;i--;){
            unsigned begin=m->bounds[i].start,end=m->bounds[i].end;
            if(begin>end || end>m->count || begin%3 || end%3)return;
            for(unsigned j=end;j>begin;){
                j-=3;
                grid_actor.chunk[j/3]=i;
                int lo[2],hi[2];
                for(int k=0;k<2;k++){
                    float a=m->v[j].a[k],b=a;
                    for(int n=1;n<3;n++){
                        float x=m->v[j+n].a[k];
                        if(x<a)a=x;
                        if(x>b)b=x;
                    }
                    lo[k]=cell_actor(a-1,k);hi[k]=cell_actor(b+1,k);
                }
                for(int y=lo[1];y<=hi[1];y++)for(int x=lo[0];x<=hi[0];x++){
                    int h=y*Side_actor+x;
                    if(pass)grid_actor.face[--s[h]]=j;
                    else {s[h]++;if(++total>Links_actor)return;}
                }
            }
        }
        if(!pass)for(int i=1;i<=Cells_actor;i++)s[i]+=s[i-1];
    }
    grid_actor.mesh=m;
}
static int terrainHeight_pause(const Mesh_terrain *m,const float *p,unsigned *last,float *dz){
    if(grid_actor.mesh!=m)return scanFloor_actor(m,p,last,dz);
    *dz=160;
    if(*last+2<m->count && height_pause(m->v+*last,p,dz) && __builtin_fabsf(*dz)<32)return 1;
    unsigned h=cell_actor(p[1],1)*Side_actor+cell_actor(p[0],0);
    unsigned prev=256;
    int valid=0;
    for(unsigned q=grid_actor.start[h];q<grid_actor.start[h+1];q++){
        unsigned j=grid_actor.face[q],i=grid_actor.chunk[j/3];
        if(i!=prev){
            const float *o=m->bounds[i].xyz;
            float r=m->bounds[i].radius;
            valid=__builtin_fabsf(p[0]-o[0])<=r && __builtin_fabsf(p[1]-o[1])<=r &&
                  __builtin_fabsf(p[2]-o[2])<=r+160;
            prev=i;
        }
        if(valid && height_pause(m->v+j,p,dz)){
            *last=j;
            if(__builtin_fabsf(*dz)<8)return 1;
        }
    }
    return *dz!=160;
}
