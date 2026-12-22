#pragma once
/* Keep the PS1 drawing area and VRAM intact. Expand the horizontal bounds
 * only in the presentation pass, equally for lines, polygons and culling.
 * The display stretches 640x480 to 16:9. 684 is the nearest even width
 * to 512 * 4/3. This also keeps x=256 in the centre of the screen. */
#ifdef X_live_LIVE_VIEW
extern unsigned present_wide_live,requested_live;
/* Once per cooperative handoff. NativeMenuBackdrop has already mapped the
 * full view into the capture's 512 columns. Menu quads on the next handoff
 * use wide coordinates again, even if the same CPU page is still parked. */
static inline unsigned select_view_live(unsigned wide,unsigned *last,unsigned snapshots,unsigned packets,unsigned nativeScene){
    unsigned captured=wide && packets && snapshots!=*last;
    *last=snapshots;
    // Native entry draws still project world geometry. Only legacy captures are pre-scaled.
    present_wide_live=wide && (!captured || nativeScene);
    return captured;
}
static inline int margin_live(unsigned width){return width==512 && present_wide_live?86:0;}
#else
static inline int margin_live(unsigned width){(void)width;return 0;}
#endif
