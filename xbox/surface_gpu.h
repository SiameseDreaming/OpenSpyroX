#ifndef OPENSPYROX_XBOX_SURFACE_GPU_H
#define OPENSPYROX_XBOX_SURFACE_GPU_H
#include <stdint.h>
/* Opaque GP0(38h) Gouraud quadrilateral. Two G3 subtriangles per quad. */
uint32_t xbox_surface_quad_count(void);
uint32_t xbox_surface_quad_pixels(void);
uint32_t xbox_surface_quad_degenerate(void);
uint32_t xbox_surface_quad_rgb(uint32_t index);
uint32_t xbox_surface_quad_xy(uint32_t index);
#endif
