#pragma once
#include "platform_burst.h"
#include "../math_seek.h"
enum {BOOT_MANUAL,BOOT_INIT,BOOT_ADVANCE,BOOT_LAUNCH};
static inline int boot_action(int step){
    switch(step){
        case 0:return BOOT_INIT;
        case 3:case 4:case 5:return BOOT_ADVANCE;
        case 6:return BOOT_LAUNCH;
        default:return BOOT_MANUAL;
    }
}
/* Enter exactly the Down + Start mode at the first fresh drawable park.
 * Only manual benchmarks use the scene signature. */
static inline int boot_title(X_backend_Burst *burst,X_math_Seek *seek,int paused,int fresh){
    if(!paused || !fresh || burst->state!=X_backend_IDLE)return 0;
    if(!x_backend_arm(burst,X_backend_SKIP) || !x_sample_flight(burst))return 0;
    burst->title=1;
    *seek=(X_math_Seek){0};
    return 1;
}
