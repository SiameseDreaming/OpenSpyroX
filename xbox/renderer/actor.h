#pragma once
#include "project.h"
#include "track.h"
// Packet indices are valid for one parked capture. Index zero means unresolved.
enum { Faces_measure=8192, Points_measure=4096 };
extern Shift_render frozen_render[Points_measure+1];
extern unsigned miss_sample[4];
extern uint8_t cause_sample[Faces_measure];
extern uint16_t faces_measure[Faces_measure][4];
extern Projected_measure positions_measure[Points_measure+1];
extern unsigned actorStats_launch[4],actorReuse_measure,actorNew_measure;
