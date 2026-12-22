#pragma once
#include <stdint.h>
/* A pause may leave a disjoint framebuffer page awaiting a covering clear.
 * Its only external inputs are right-hand texture and palette words. */
typedef struct {
    unsigned n,x0,y0,x1,y1,shadow,replaying;
    unsigned parked,discarded,replayed,misses,backups;
} Snapshot_live;
extern Snapshot_live shot_live;
void flush_page_live(void);
static inline int intersects_live(unsigned x,unsigned y,unsigned w,unsigned h){
    return shot_live.n && w && h && x<=shot_live.x1 && y<=shot_live.y1 &&
           x+w>shot_live.x0 && y+h>shot_live.y0;
}
