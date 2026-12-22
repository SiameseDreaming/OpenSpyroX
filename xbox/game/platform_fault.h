#pragma once
#include <stdio.h>
#include "platform_gpu.h"
#include "platform_texture.h"

/* Only called on the UI thread while the failed capture is still parked. */
static inline const char *x_live_cause(Xbox_gpu_GpuStats g,unsigned render_failed){
    if(render_failed){
        if(!g.ready)return "render_not_ready";
        if(!g.vertices)return "render_empty";
        if(g.vertices%3)return "render_alignment";
        return "render_uninitialized";
    }
    if(g.alloc_fail)return "allocation";
    if(g.overflow)return "overflow";
    if(g.invalid)return "invalid_primitive";
    if(g.missing_textures)return "missing_texture";
    return "capture";
}
static inline int x_live_dump(FILE *f,unsigned count){
    if(!count || count>X_capture_MAX_RECORDS)return 0;
    if(fprintf(f,"packet_begin=%u\n",count)<0)return 0;
    for(unsigned i=0;i<count;i++){
        const uint32_t *r=x_live_record(i);
        if(!r || r[0]!=i)return 0;
        char line[X_capture_WORDS*8+2];
        for(unsigned j=0;j<X_capture_WORDS;j++)
            for(unsigned k=0;k<8;k++)
                line[8*j+k]="0123456789ABCDEF"[(r[j]>>(28-4*k))&15];
        line[X_capture_WORDS*8]='\n';
        line[X_capture_WORDS*8+1]=0;
        if(fputs(line,f)<0)return 0;
    }
    return fprintf(f,"packet_end=%u\n",count)>0;
}
