#include "backdrop.h"
static int x_live_idle(void);
static unsigned cleanPage_pause[2],portalFirst_pause,pauseStripMask_pause;
unsigned pauseStrips_pause;
static uint16_t *gray_pause;
unsigned pauses_pause[5];
static unsigned menuPage_pause[2];
// The UI thread owns this one-shot capture. Only the converted pixels survive
// the flip. Never hold a pointer into pbkit's rotating back buffers.
unsigned armPause_pause,pauseReason_pause;
static unsigned savedLevel_pause,savedTick_pause;
static unsigned gameplayPage_pause[2];
static int releaseBackdrop_pause(void){
    if(gray_pause){
        if(!x_live_idle())return 0;
        MmFreeContiguousMemory(gray_pause);
        gray_pause=NULL;
    }
    return 1;
}
static unsigned readyGray_pause;
static void captureBackdrop_pause(void){
    savedLevel_pause=readyGray_pause=0;
    if(!levelRam_world || pb_back_buffer_width()!=640 || pb_back_buffer_height()!=480 ||
       pb_back_buffer_pitch()<2560 || !x_live_idle())return;
    if(!gray_pause)gray_pause=MmAllocateContiguousMemoryEx(640*480*sizeof(*gray_pause),0,X_gpu_MAX_PHYS,0,PAGE_READWRITE|PAGE_WRITECOMBINE);
    if(!gray_pause)return;
    luma_pause(gray_pause,(const uint32_t *)pb_back_buffer(),pb_back_buffer_pitch()/4,levelRam_world);
    __asm__ volatile("sfence":::"memory");
    readyGray_pause=1;pauses_pause[0]++;
}
