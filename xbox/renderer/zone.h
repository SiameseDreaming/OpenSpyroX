#pragma once
#include "mesh.h"
typedef struct {
    const uint32_t *faces;
    const uint8_t *zone;
    unsigned count,zones;
    uint8_t visible[64][256];
} Floor_mesh;
static int floor_mesh(Floor_mesh *f,const uint8_t *ram){
    const uint32_t *w=span_terrain(ram,0x800785a8,12);
    const uint32_t *h=span_terrain(ram,w[11],7);
    if(!w[3]){memset(f,0,sizeof *f);return 1;}
    if(!h||!h[0]||h[0]>32768||w[1]>255||w[3]>64)return 0;
    f->faces=span_terrain(ram,h[4],3*h[0]);
    f->zone=(const uint8_t*)span_terrain(ram,h[5],(h[0]+3)/4);
    const uint32_t *lists=span_terrain(ram,w[2],w[3]);
    if(!lists||!f->faces||!f->zone)return 0;
    f->count=h[0];f->zones=w[3];
    memset(f->visible,0,sizeof f->visible);
    for(unsigned i=0;i<f->zones;i++){
        unsigned off=lists[i]-0x80000000u;
        if(off>2097152-256)return 0;
        unsigned j=0;
        for(;j<256 && ram[off+j]!=255;j++){
            unsigned id=ram[off+j];
            if(id>=w[1])return 0;
            f->visible[i][id]=1;
        }
        if(j==256)return 0;
    }
    return 1;
}
static int zone_mesh(const Floor_mesh *f,int x,int y,int z){
    int zone=-1;
    float best=-1;
    for(unsigned i=0;i<f->count;i++){
        const uint32_t *t=f->faces+3*i;
        int dx=x-(int)(t[0]&16383),dy=y-(int)(t[1]&16383);
        if(dx< -256||dx>255||dy< -256||dy>255)continue;
        int ax=(int32_t)t[0]>>23,ay=(int32_t)t[1]>>23;
        int bx=(int32_t)(t[0]<<9)>>23,by=(int32_t)(t[1]<<9)>>23;
        int area=ax*by-ay*bx,u=dx*by-dy*bx,v=ax*dy-ay*dx;
        if(area<=0)continue;
        if(u<0||v<0||u+v>area)continue;
        float height=(t[2]&16383)+(float)(u*(t[2]>>24)+v*((t[2]>>16)&255))/area;
        if(height<=z && height>best){zone=f->zone[i];best=height;}
    }
    return (unsigned)zone<f->zones?zone:-1;
}
