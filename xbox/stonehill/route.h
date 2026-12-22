#pragma once
#include "../playback/replay.h"
typedef struct {unsigned ticks,keys;} Input_route;
#define CH PAD_SQUARE
#define LEFT_CH (PAD_LEFT|CH)
#define RIGHT_CH (PAD_RIGHT|CH)
/* Physical input only. The first 353 updates are the movie's 706 neutral
 * reports. The controller route from then on is authored for OpenSpyroX. */
static const Input_route toStone[]={
    {353,0},{22,PAD_DOWN|LEFT_CH},{20,LEFT_CH},{38,CH},{20,RIGHT_CH},
    {22,CH},{32,RIGHT_CH},{104,CH}
};
static const Input_route stone[]={
    {72,0},{145,CH},{30,PAD_CIRCLE},{35,0},{1,PAD_START},{18,0},
    {1,PAD_UP},{8,0},{1,PAD_CROSS}
};
static const Input_route reenter[]={
    {135,0},{69,RIGHT_CH},{56,CH},{5,LEFT_CH},{28,CH}
};
static const Input_route home[]={{135,0},{15,PAD_UP},{20,0}};
typedef struct {unsigned level,to,duration,gems;const Input_route *input;unsigned n;} Segment_route;
#define SEG_route(from,to,len,gems,p) {from,to,len,gems,p,sizeof p/sizeof *p}
static const Segment_route segments_route[]={
    SEG_route(10,11,578,2,toStone),
    SEG_route(11,10,311,7,stone),
    SEG_route(10,11,293,7,reenter),
    SEG_route(11,10,311,7,stone),
    SEG_route(10,0,170,7,home)
};
enum { phases_route=sizeof segments_route/sizeof *segments_route };
#ifndef RECORD_route
static const unsigned ref_route[]={
#include "reference.inc"
};
#endif
#ifndef RECORD_route
enum { expected_route=sizeof ref_route/sizeof *ref_route };
_Static_assert(expected_route==1663,"incomplete extension");
#endif
