/* Preserve short A/Start taps until the opening accepts a held Cross.
 * Drop the latch on exit, consuming only buttons still physically down. */
static unsigned in_intro_live,held_skip_live,pending_skip_live;
static void poll_skip_live(unsigned buttons){
    held_skip_live&=buttons;
    if(in_intro_live){
        unsigned skip=buttons&(PAD_START|PAD_CROSS);
        held_skip_live|=skip;
        pending_skip_live|=skip;
    }
}
static unsigned manual_pad_live(unsigned buttons){
    poll_skip_live(buttons);
    return in_intro_live && pending_skip_live?PAD_CROSS:buttons&~held_skip_live;
}
static void manual_frame_live(const TitleRow *r){
    in_intro_live=!r->demo_mode && r->game_state==14 && title_word(0x8007566cu)==1;
    if(!in_intro_live)pending_skip_live=0;
    save_display_live();
}
