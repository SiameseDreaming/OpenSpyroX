#pragma once
#include "actor.h"
extern unsigned filmMoved_render[2];
static inline int filmShift_render(unsigned id,unsigned j,float *dx,float *dy){
    if((mid_motion.previous.state!=14 && mid_motion.previous.state!=13) || id>=Faces_measure)return 0;
    Shift_render d=frozen_render[faces_measure[id][j]];
    if(!d.x && !d.y)return 0;
    *dx=d.x*(1.f/64.f);*dy=d.y*(1.f/64.f);
    filmMoved_render[0]++;filmMoved_render[1]+=mid_motion.fixed_view;
    return 1;
}
