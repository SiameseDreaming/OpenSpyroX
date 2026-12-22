#pragma once
// The motion list has one owner per model. Its ordinary per-corner deltas
// are unsuitable for a highlight whose visible triangles change each tick.
typedef struct {unsigned actor,serial;} GemTag_sample;
typedef struct {unsigned actor; float dx,dy; unsigned matched;} GemMotion_sample;
extern GemTag_sample tags_sample[2][ACTORS_pacing];
extern GemMotion_sample gems_sample[2*ACTORS_pacing+1];
extern uint16_t gemFace_sample[PRECISION_SLOTS_live];
extern unsigned gemCount_sample,gemStats_sample[6];
#include "pickup.h"
typedef struct {float x,y,dx,dy,halfZ;} Frozen_pause;
extern Frozen_pause frozenGem_pause[1024];
