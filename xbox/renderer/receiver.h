#pragma once
#include "mesh.h"
// Locate the rendered floor along the eye-to-shadow ray. Collision and
// render meshes can disagree. Ignore vertical faces and unrelated floors.
static int receiver_sky(const Mesh_terrain *mesh,const float p[3],const float ray[3]){
    float best=129;
    for(unsigned i=0;i<mesh->chunks;i++){
        const float *o=mesh->bounds[i].xyz;
        float r=mesh->bounds[i].radius+256;
        if(__builtin_fabsf(p[0]-o[0])>r || __builtin_fabsf(p[1]-o[1])>r ||
           __builtin_fabsf(p[2]-o[2])>r)continue;
        for(unsigned j=mesh->bounds[i].start;j<mesh->bounds[i].end;j+=3){
            const float *a=mesh->v[j].a,*b=mesh->v[j+1].a,*c=mesh->v[j+2].a;
            float x=b[0]-a[0],y=b[1]-a[1],z=b[2]-a[2];
            float u=c[0]-a[0],v=c[1]-a[1],w=c[2]-a[2];
            float nx=y*w-z*v,ny=z*u-x*w,nz=x*v-y*u;
            if(nz*nz<1.f+.16f*(nx*nx+ny*ny))continue;
            float den=nx*ray[0]+ny*ray[1]+nz*ray[2];
            if(__builtin_fabsf(den)<1)continue;
            float t=(nx*(a[0]-p[0])+ny*(a[1]-p[1])+nz*(a[2]-p[2]))/den;
            if(__builtin_fabsf(t)>=__builtin_fabsf(best))continue;
            float dx=p[0]+t*ray[0]-a[0],dy=p[1]+t*ray[1]-a[1];
            float s=(dx*v-dy*u)/nz,h=(x*dy-y*dx)/nz;
            if(s>=0 && h>=0 && s+h<=1)best=t;
        }
    }
    return best==129?999:(int)best;
}
