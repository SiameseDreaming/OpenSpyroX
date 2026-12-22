#pragma once
/* The shell may still be holding Start, A or Back during title launch.
 * Only R3 opts into the picker. Start and the tour chords still work there. */
enum Boot_start { GAME_start, QUICK_start, MANUAL_start };
static inline enum Boot_start boot_start(unsigned quick,unsigned right,unsigned back){
#ifndef OPENSPYROX_DEV
    (void)quick; (void)right; (void)back;
    return GAME_start;
#else
    if(right && back)return MANUAL_start;
    return quick || right ? QUICK_start : GAME_start;
#endif
}
static inline int reference_start(int diagnostic,int leftTrigger){
    return diagnostic && leftTrigger;
}
