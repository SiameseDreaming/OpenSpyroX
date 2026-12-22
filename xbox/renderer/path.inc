static unsigned sweep_launch,finished_launch,firstWarp_render;
#define DURATION_launch ((sweep_launch && suite_tour.slot+1<LEVELS_tour?3u:5u)*PASS_tour)
/* Only a recorded capture advances the sweep. A game update can run
 * again before the renderer supplies a row, particularly after a warp. */
enum { ACTION_tour=1, SCAN_tour, STRESS_tour, PAIR_tour, LEVELS_tour=35,
       WARM_tour=16, KEYS_tour=128, PASS_tour=WARM_tour+KEYS_tour };
static struct {
    unsigned stage,slot,tick,wait,entered,pending,error,lab_done,pose,issued,overlaps,submitted;
    int32_t xyz[3];
    uint16_t angles[3];
} suite_tour;
static unsigned level_tour(unsigned slot){
    /* End at Artisans after visiting every other destination. */
    unsigned i=(slot+1)%LEVELS_tour;
    return 10*(1+i/6)+i%6;
}
#include "inspect.h"
static void camera_tour(void){
    unsigned t=(suite_tour.issued==DURATION_launch?DURATION_launch-1:suite_tour.issued)%PASS_tour;
    uint16_t v[3];
    memcpy(v,suite_tour.angles,sizeof v);
    v[2]=(v[2]+((t+KEYS_tour-WARM_tour)%KEYS_tour)*(4096/KEYS_tour))&4095;
    int eye[3];
    memcpy(eye,suite_tour.xyz,sizeof eye);
    if(sweep_launch && suite_tour.issued>=3*PASS_tour){
        inspect_sample(t<WARM_tour?0:t-WARM_tour,eye);
        v[0]=0;v[1]=160;v[2]=1024;
    }
    memcpy(xbox_memory_guest_checked(0x80076df8u,12),eye,12);
    memcpy(xbox_memory_guest_checked(0x80076e1cu,6),v,6);
    suite_tour.pose=1;
}
/* VSync inside GamestateDraw consumes the preceding DrawOTag. Keep
 * its tag live while the next camera and entity list are prepared. */
static void prepare_tour(void){
    suite_tour.issued=suite_tour.tick+suite_tour.pending;
    suite_tour.overlaps+=suite_tour.pending;
}
static void drawn_tour(void){
    if(suite_tour.error)return;
    if(!suite_tour.pose || title_word(0x800757d8u)){
        suite_tour.error=21;return;
    }
    suite_tour.pose=0;
    if(suite_tour.pending || suite_tour.tick!=suite_tour.issued){
        suite_tour.error=22;return;
    }
    /* Last draw only drains the final measured view before warping. */
    if(suite_tour.issued==DURATION_launch)return;
    suite_tour.submitted=tour_live.entities;
    suite_tour.pending=1;
}
static void advance_tour(void){
    suite_tour.pending=0;
    ++suite_tour.tick;
}
