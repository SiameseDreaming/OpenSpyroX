#pragma once
#include <stdint.h>
/* Only the right half of PS1 VRAM is eligible for persistent reuse. The
 * worker writes stamps. The UI reads them while it owns a parked frame. */
#ifdef X_live_DIRTY_TILES
/* A stamp is a half-open rectangle, including writes on the left
 * that cross x=512. Untracked writes still invalidate both pages. */
enum { WRITE_HISTORY_live=32 };
typedef struct {uint16_t x,y,end,bottom;} Write_live;
typedef struct {
    uint64_t all,last,tile[32][32];
    Write_live recent[WRITE_HISTORY_live];
} Dirty_live;
extern Dirty_live dirty_live;
static inline void stamp_live(uint64_t rev,unsigned x,unsigned y,unsigned w,unsigned h){
    if(rev!=dirty_live.last+1 || x>=1024 || y>=512 || w>1024-x || h>512-y)
        dirty_live.all=rev;
    dirty_live.last=rev;
    if(dirty_live.all==rev)return;
    dirty_live.recent[rev%WRITE_HISTORY_live]=(Write_live){x,y,x+w,y+h};
    if(!w || !h || x+w<=512)return;
    unsigned left=(x<512?512:x)/16-32;
    for(unsigned j=y/16;j<=(y+h-1)/16;j++)
        for(unsigned i=left;i<=(x+w-1)/16-32;i++)dirty_live.tile[j][i]=rev;
}
static inline void invalidate_live(uint64_t rev){
    dirty_live.all=dirty_live.last=rev;
}
/* A 16x16 tile may contain many unrelated strips or palette rows.
 * Only on a coarse conflict, check all writes since this page was drawn.
 * An older page, missing history or global invalidation is a miss. */
static int disjoint_live(uint64_t rev,unsigned x,unsigned y,unsigned x1,unsigned y1){
    uint64_t age=dirty_live.last-rev;
    if(rev<dirty_live.all || age>WRITE_HISTORY_live)return 0;
    for(unsigned i=0;i<(unsigned)age;i++){
        Write_live w=dirty_live.recent[(dirty_live.last-i)%WRITE_HISTORY_live];
        if(w.x<=x1 && w.end>x && w.y<=y1 && w.bottom>y &&
           w.x<w.end && w.y<w.bottom)return 0;
    }
    return 1;
}
static inline int clean_live(uint64_t rev,unsigned x,unsigned y,unsigned x1,unsigned y1){
    if(rev<dirty_live.all || rev>dirty_live.last || x<512 || x1>=1024 || y1>=512 || x>x1 || y>y1)return 0;
    for(unsigned j=y/16;j<=y1/16;j++)
        for(unsigned i=x/16-32;i<=x1/16-32;i++)
            if(dirty_live.tile[j][i]>rev)return disjoint_live(rev,x,y,x1,y1);
    return 1;
}
#else
#define stamp_live(rev,x,y,w,h) ((void)(rev))
#define invalidate_live(rev) ((void)(rev))
#endif
