#include "platform_swap.h"
/* Called just before GamestateUpdate. The main loop clamps a single tick
 * to two motion substeps. Carry held state without another press edge,
 * callback, clock tick, or poll. Leave the recorded demo ring untouched. */
static uint32_t x_live_word(uint32_t a){
    uint32_t v;
    memcpy(&v,xbox_memory_guest_checked(a,4),4);
    return v;
}
void x_live_prepare_input(void){
    if(!title_pad.active || x_live_word(0x800757d8u)!=0 ||
       x_live_word(0x80075714u)!=0 || x_live_word(0x80075760u)!=1 ||
       x_live_word(0x80077384u)!=2 || !title_pad.connected)return;
    uint32_t slot[6];
    uint8_t *ring=xbox_memory_guest_checked(0x800773bcu,48);
    memcpy(slot,ring,sizeof slot);
    if(slot[0]!=2)return;
    slot[2]=slot[3]=0;
    memcpy(ring+sizeof slot,slot,sizeof slot);
    ++x_live_swap.carries;
    x_live_swap.motion_buttons=slot[1]&65535u;
}

/* Called only after the real Continue handler has accepted its input.
 * Preserve movement, other edges, analog values and all demo input. */
void resume_pad_live(void){
    if(!title_pad.active || x_live_word(0x80075714u) || x_live_word(0x800757d8u) ||
       !(x_live_word(0x80077378u)&PAD_CROSS))return;
    ++title_pad.resume_count;
    title_pad.resume_cross=!!(title_pad.buttons&PAD_CROSS);
    title_pad.buttons&=~PAD_CROSS;
    uint32_t pad[3],ring[24];
    uint8_t *live=xbox_memory_guest_checked(0x80077378u,sizeof pad);
    uint8_t *history=xbox_memory_guest_checked(0x800773bcu,sizeof ring);
    memcpy(pad,live,sizeof pad);
    memcpy(ring,history,sizeof ring);
    for(unsigned i=0;i<3;i++){
        pad[i]&=~PAD_CROSS;
        for(unsigned slot=0;slot<4;slot++)ring[slot*6+1+i]&=~PAD_CROSS;
    }
    memcpy(live,pad,sizeof pad);
    memcpy(history,ring,sizeof ring);
}
