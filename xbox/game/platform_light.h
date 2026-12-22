#pragma once
/* NV2A doubles the texture product after interpolating the full RGB range. */
static inline float x_live_channel(float normalized){
    return normalized*(255.f/256.f);
}
