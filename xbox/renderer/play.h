#pragma once
extern unsigned cleanFrame_pause;
extern unsigned shadowStats_pause[2];
#include "order.h"
#include "../precision_history.h"
extern unsigned live_world,enabled_world,frozen_world,modelPackets_world,withDepth_world,terrainFrames_world,halfFrames_world;
extern Camera_motion camera_world;
extern uint16_t capturedZ_world[16384][4];
int prepareGame_world(const uint8_t *ram);
void gates_world(uint8_t *out,int zone);
extern unsigned depthStats_world[6];
typedef struct { unsigned mask,sky,color[5],fog,fade[5],valid; int16_t projection[10]; } Rings_world;
extern Rings_world rings_world;
extern const uint8_t *levelRam_world;
extern unsigned telemetry_world[28];
extern unsigned padLayer_world;
