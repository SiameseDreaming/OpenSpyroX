#pragma once
#include "gte_gte.h"
typedef struct { uint32_t calls[5],cycles[5]; } X_raster_Profile;
extern X_raster_Profile x_raster_live;
extern volatile uint32_t x_raster_fast;
extern uint32_t x_raster_samples;
