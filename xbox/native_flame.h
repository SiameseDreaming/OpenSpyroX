#pragma once
#include <stdint.h>

/* The unused high CLUT bit distinguishes our immutable 4-bit ribbon from
 * resident textures. Keep the original additive blend mode, remap U to
 * 0..31 and never spill a texture into an occupied level VRAM page. */
enum { FLAME_PAGE_live=0x2d, FLAME_CLUT_live=0xc03b };
typedef struct {
    uint16_t rows[128][8];
    uint16_t palette[16];
} Flame_live;
#ifdef X_live_SHARED_FLAME
extern Flame_live ribbon_live;
#else
/* Standalone host raster and atlas fixtures have no pack loader. */
static Flame_live ribbon_live;
#endif
static inline int flame_key_live(unsigned page,unsigned clut){
    return page==FLAME_PAGE_live && clut==FLAME_CLUT_live;
}
static inline uint16_t flame_pixel_live(unsigned u,unsigned v){
    if(u>=32 || v>=128)return 0;
    unsigned packed=ribbon_live.rows[v][u>>2];
    return ribbon_live.palette[(packed>>((u&3)*4))&15];
}
