#define VIEW_WIDEN(x) (x)
/* Offline capture of model-space coordinates before projection. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "handasm.h"
static unsigned char ram[0x210000];
#undef HA_PTR
#define HA_PTR(t,a) ((t*)(ram+(((a)>>16)==0x1f80?0x200000+((a)&65535):((a)&0x1fffff))))
static uint32_t v[32],c[32];
static int xyz[3];
uint32_t ha_gte_read(unsigned i){return v[i];}
void ha_gte_write(unsigned i,uint32_t x){v[i]=x;}
uint32_t ha_gte_ctrl_read(unsigned i){return c[i];}
void ha_gte_ctrl_write(unsigned i,uint32_t x){c[i]=x;}
void ha_gte_command(uint32_t op){
    if(op==0x180001){
        xyz[0]=(short)v[0];xyz[1]=(short)(v[0]>>16);xyz[2]=(short)v[1];
        for(int j=0;j<3;j++)v[9+j]=xyz[j];
        v[19]=2000;
    }
}
void ha_bad_jump(const char*a,uint32_t b,uint32_t d){abort();}
#include "pose.inc"
#ifndef BUILDER_POSE
int main(int argc,char **argv){
    if(fread(ram,1,2097152,stdin)!=2097152)return 1;
    memset(ram+0x78a58+24,0,15);
    if(argc==3){ram[0x78a58+26]=atoi(argv[1]);ram[0x78a58+32]=atoi(argv[2]);}
    HaRegs r={0};
    ha_RasterizeSpyroModel(&r,0x80023ac4u);
    return 1;
}
#endif
