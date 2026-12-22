#pragma once
#include <string.h>
#include "../../build/upstream/include/gamestate.h"
#include "../../build/upstream/include/pad_buttons.h"
#include "inputs.inc"
static const unsigned reference_replay[]={
#include "../artisans/reference.inc"
};
enum { count_replay=sizeof reference_replay/sizeof *reference_replay, beforeRescue=45 };
_Static_assert(sizeof index_replay==count_replay,"missing TAS input");
static unsigned enabled_replay,playing_replay,frame_replay,tick_replay,wait_replay;
static unsigned matched_replay,error_replay,done_replay,actual_replay,expected_replay;
static unsigned row_replay[12],rawTicks_replay,oneTick_replay;

/* Poll count is platform dependent. Keep physical input neutral and apply
 * the two calibrated substeps together before the matching simulation step. */
void poll_replay(unsigned char *pad,unsigned latch){
    static const unsigned char neutral[]={0,0x73,255,255,128,128,128,128};
    (void)latch;
    if(enabled_replay)memcpy(pad,neutral,sizeof neutral);
}
static void update_replay(unsigned (*word)(unsigned),void (*digital)(unsigned),
                      void (*writePad)(const unsigned *)){
    if(error_replay || done_replay)return;
    ++tick_replay;
    unsigned s=word(0x800757d8),l=word(0x8007596c),d=word(0x80075750);
    if(!playing_replay){
        if(tick_replay>6000){error_replay=1;return;}
        if(s!=GS_GAMEPLAY){
            digital(s==GS_TITLE && tick_replay%22==0?(word(0x80078d78)?PAD_CROSS:PAD_START):0);
            return;
        }
        playing_replay=1;
    }
    if(l!=10 || d>1){error_replay=2;return;}
    if(s==GS_DRAGON_RESCUE){
        if(matched_replay!=beforeRescue || d!=1){error_replay=3;return;}
        if(++wait_replay>1500)error_replay=4;
        return;
    }
    if(s!=GS_GAMEPLAY){error_replay=8;return;}
    if(matched_replay>=beforeRescue && (!wait_replay || d!=1)){error_replay=5;return;}
    frame_replay=matched_replay<2?0:matched_replay<beforeRescue?2*(matched_replay-1):434+2*(matched_replay-beforeRescue);
    rawTicks_replay=word(0x80075760);
    oneTick_replay+=rawTicks_replay==1;
    /* main.c clamps 0,1,2 to the same two-substep simulation. Encode that
     * class using the original trace's convention. Never modify the clock. */
    unsigned ticks=rawTicks_replay>2?rawTicks_replay:matched_replay<2?0:2;
    writePad(pads_replay[index_replay[matched_replay]]);
    unsigned row[]={frame_replay,s,l,word(0x80078a58),word(0x80078a5c),word(0x80078a60),
        word(0x80078ad0),d,word(0x80075860),word(0x80075810),word(0x80077380)&65535,ticks};
    memcpy(row_replay,row,sizeof row);
    actual_replay=2166136261u;
    for(unsigned i=0;i<12;i++)actual_replay=(actual_replay^row[i])*16777619u;
    expected_replay=reference_replay[matched_replay];
    if(rawTicks_replay>2){error_replay=12;return;}
    if(actual_replay!=expected_replay){error_replay=9;return;}
    if(++matched_replay==count_replay)done_replay=1;
}
