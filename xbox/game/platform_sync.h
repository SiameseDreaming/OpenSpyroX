#pragma once
#include <stdint.h>
enum { FLY_live=1, OPEN_live=2, RESCUE_live=3 };
typedef struct {
    unsigned updates,ticks,played,limited,resets;
} Track_live;
typedef struct {
    uint32_t scene,previous;
    int balance;
    Track_live track[4];
} Sync_live;
/* The output consumes 800 stereo frames per 60 Hz tick. Retain signed
 * fractional credit across 1024-frame device callbacks. Bound both lag
 * and lead so loading pauses cannot accelerate the next scene. */
static unsigned advance_scene_live(Sync_live *s,unsigned scene,uint32_t played,unsigned nominal){
    if(!scene || scene>RESCUE_live){s->scene=0;return nominal;}
    Track_live *t=&s->track[scene];
    unsigned delta=played-s->previous;
    s->previous=played;
    if(s->scene!=scene || delta>9600){
        s->scene=scene;s->balance=0;++t->resets;
        return nominal;
    }
    t->played+=delta;
    s->balance+=(int)delta;
    int step=scene==FLY_live?2*((s->balance+800)/1600):(s->balance+400)/800;
    if(step<2)step=2;
    if(step>4){step=4;++t->limited;}
    s->balance-=step*800;
    if(s->balance>3200)s->balance=3200;
    if(s->balance< -1600)s->balance=-1600;
    t->ticks+=step;++t->updates;
    return step;
}
