#pragma once
// Signed screen coordinates in 1/256 pixel units, produced once per transform.
typedef struct {int x,y;} Projected_measure;
extern uint16_t projected_measure[3][4096];
static inline void project_measure(unsigned layer,unsigned slot,unsigned xy,unsigned fx,unsigned fy){
    // Integral coordinates are already present in the source command.
    (void)xy;
    projected_measure[layer-PRIMARY_live][slot]=((fx>>8)&255)|(fy&0xff00);
}
