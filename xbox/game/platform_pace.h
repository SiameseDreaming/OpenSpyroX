#pragma once
#include <stdint.h>
#include "platform_balloon.h"
/* The actual swap remains queued through pb_finished. Count only VBlanks
 * since the previous successful submission. No stale credit across menus. */
typedef struct { uint32_t armed,last,elapsed,busy,waits,late,covered; } X_live_Pace;
static inline int x_live_due(const X_live_Pace *p,uint32_t current,int gameplay){
    return gameplay && p->armed && (uint32_t)(current-p->last)>=2u;
}
/* An ordinary gameplay, credits or title flyby backbuffer may use the last refresh
 * interval for drawing. Never carry a missed deadline to another frame. */
static inline int overlap_live(const X_live_Pace *p,uint32_t current,unsigned route,int split){
    return (route==1 || route==3 || route==6) && !split && p->armed && current-p->last==1u;
}
static inline void x_live_submitted(X_live_Pace *p,uint32_t current,int gameplay){
    p->last=current;
    p->armed=!!gameplay;
}
/* Distinct histories prevent a long menu or a scene switch paying for
 * the first frame. Zero marks an ineligible presentation. */
static inline unsigned route_live(unsigned state,unsigned demo,unsigned opening){
    /* Playback presents the same two-refresh gameplay frames. Only
     * presentation changes. Demo input and guest time stay on their
     * original callback clock, including during the exit fade. */
    if(state==0 && demo<=1)return 1;
    return !demo && state==14 && scripted_render(opening)?2:0;
}
static inline X_live_Pace *select_live(X_live_Pace *game,X_live_Pace *intro,unsigned route){
    if(route!=1)game->armed=0;
    if(route!=2)intro->armed=0;
    return route==2?intro:game;
}
/* The 3D title flyby has a two-tick cadence. Menus and logo
 * uploads have single-refresh portions and stay outside this route. */
static inline int flyby_live(unsigned state,unsigned demo,unsigned mode,unsigned phase,unsigned step){
    return state==13 && !demo && mode==0 && phase==2 && step==2;
}
static inline X_live_Pace *history_live(X_live_Pace *game,X_live_Pace *intro,X_live_Pace *fly,unsigned route){
    X_live_Pace *normal=select_live(game,intro,route);
    if(route==3)return fly;
    fly->armed=0;
    return normal;
}
/* A validated empty guest VSync does not present a new buffer. Only the
 * first such handoff in a flyby interval may use the first refresh since
 * the last flip. The next flip still needs both hardware refreshes. */
static inline int hold_elapsed_live(const X_live_Pace *p,unsigned streak,uint32_t tick){
    return p->armed && streak==1 && tick-p->last==1u;
}
/* Secondary routes are independent. Guest waits still happen at each
 * empty handoff. Only the presentation after those waits can be due. */
static inline unsigned secondary_live(unsigned state,unsigned demo,unsigned step){
    if(demo || step<2 || step>3)return 0;
    return (state==2 || state==3)?4:(state==8 || state==11)?5:0;
}
/* Credits_Draw uses a two-VBlank anchor during scrolling. Exclude
 * the initial image copy (-1) and ReturningHome_Draw (99,100). */
static inline int scrolling_live(unsigned state,unsigned demo,unsigned mode){
    return state==15 && !demo && mode<=4;
}
static inline X_live_Pace *presentation_live(X_live_Pace *game,X_live_Pace *intro,X_live_Pace *fly,
                                       X_live_Pace *menu,X_live_Pace *rescue,X_live_Pace *credits,unsigned route){
    X_live_Pace *normal=history_live(game,intro,fly,route);
    if(route!=4)menu->armed=0;
    if(route!=5)rescue->armed=0;
    if(route!=6)credits->armed=0;
    return route==4?menu:route==5?rescue:route==6?credits:normal;
}
static inline int eligible_live(unsigned route,unsigned holds){
    return route && (route<4 || route==6 || holds!=0);
}
/* A split has already drained the last GPU group on this backbuffer.
 * Only accept ordinary captures with all packets accounted for. */
static inline int split_ready_live(unsigned ready,unsigned batches,unsigned packets,
                                 unsigned captured,unsigned limit,unsigned errors){
    return ready && batches>=2 && captured && captured<=limit &&
           packets==captured && !errors;
}
