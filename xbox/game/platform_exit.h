#pragma once
/* Check the resumed terminal path only. A stop code of 4 also covers
 * cancellation, so verify route completion and every relevant export. */
typedef struct {
    unsigned stopped,parked,clean,boot,audio,csv,stop_file,trace;
    unsigned actions,tour,quick,detail;
    unsigned hot,debug,flight_ok,mid_ok,visual_ok,detail_ok,actions_ok;
} Export_audio;
static inline int dashboard_audio(Export_audio e){
    if(!e.stopped || !e.parked || !e.clean || !e.boot || !e.audio ||
       !e.csv || !e.stop_file || !e.trace)return 0;
    if(!e.quick && (!e.hot || !e.debug))return 0;
    if(!e.actions)return !e.tour && !e.quick && !e.detail;
    if(e.quick && (!e.mid_ok || !e.tour || e.detail))return 0;
    if(e.tour && !e.quick && !e.visual_ok)return 0;
    if(e.detail && (!e.tour || !e.detail_ok))return 0;
    if(e.detail==2)return 1;
    return e.actions_ok && (!e.tour || e.flight_ok);
}
