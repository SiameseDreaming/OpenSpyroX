#pragma once
#include <stdint.h>
typedef struct {uint32_t time[18],next,used,tenths;} Fps_live;
static void present_live(Fps_live *f,uint32_t now){
    f->time[f->next]=now;
    f->next=(f->next+1)%18;
    if(f->used<18)++f->used;
    for(unsigned n=1;n<f->used;n++){
        uint32_t elapsed=now-f->time[(f->next+17-n)%18];
        if(elapsed && (elapsed>=250 || n+1==f->used)){
            f->tenths=(n*10000u+elapsed/2)/elapsed;
            break;
        }
    }
}
static void drawfps_live(unsigned fps,unsigned wide){
    if(!diagnostics_session)return;
    const unsigned top=wide?443:22;
    static const uint8_t glyph[14][5]={
        {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
        {7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7},
        {0,0,0,0,2},{7,4,6,4,4},{6,5,6,4,4},{7,4,7,1,7}};
    if(fps>999)fps=999;
#ifdef PBKIT_PUSHBUFFER_SIZE
    _Static_assert(PBKIT_PUSHBUFFER_SIZE/4096>=112,"pbkit block size");
    uint32_t *cmd=pb_begin();
    unsigned batch=0;
#endif
    unsigned symbols[]={fps/100,(fps/10)%10,10,fps%10,11,12,13};
    for(unsigned i=0;i<7;i++){
        if(!i && fps<100)continue;
        unsigned x=24+12*i+(i>=4?6:0);
        for(unsigned y=0;y<5;y++){
            unsigned mask=glyph[symbols[i]][y];
            for(unsigned k=0;k<3;){
                if(!(mask&(4u>>k))){k++;continue;}
                unsigned left=k++;
                while(k<3 && (mask&(4u>>k)))k++;
#ifdef PBKIT_PUSHBUFFER_SIZE
                /* A8R8G8B8 back buffer. Group the original colour-only
                 * clears into <=112 DWORDs without changing their order. */
                if(batch==16){pb_end(cmd);cmd=pb_begin();batch=0;}
                unsigned a=x+3*left,b=top+3*y;
                cmd=pb_push2(cmd,NV20_TCL_PRIMITIVE_3D_CLEAR_VALUE_HORIZ,
                            ((x+3*k-1)<<16)|a,((b+2)<<16)|b);
                cmd=pb_push3(cmd,NV20_TCL_PRIMITIVE_3D_CLEAR_VALUE_DEPTH,0,0x003aff56,0xf0);
                ++batch;
#else
                pb_fill(x+3*left,top+3*y,3*(k-left),3,0x003aff56);
#endif
            }
        }
    }
#ifdef PBKIT_PUSHBUFFER_SIZE
    pb_end(cmd);
#endif
}
