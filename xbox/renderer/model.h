// Reuse the motion map insertion slot for depth capture. An unsuccessful
// insertion has no matching depth slot either.
extern unsigned enabled_world,padLayer_world,telemetry_world[28];
extern uint16_t modelZ_world[3][4096];
static inline void store_sky(unsigned layer,unsigned k,unsigned sz,unsigned shift){
    if(layer==PLAYER_live)shift=0;
    unsigned d=shift<=6?(sz<<shift)>>2:0;
    if(layer==padLayer_world && d>88 && d<65535){d-=20;telemetry_world[9]++;}
    modelZ_world[layer-PRIMARY_live][k]=d<65535?d:0;
}
#define model_point_live(x,y,z) point_sky((x),(y),(z),(uint16_t)s16g_live(p+60),((uint32_t)s32g_live(p+148)>>8)&255,p,NULL,NULL)

#include "project.h"
#include "geometry.h"
