/* Both builders store model at +4 and actor at +52. Stay inside the
 * original draw arena. Only the current, bounded actor class is read. */
void draw_actor_pacing(unsigned producer,unsigned entry){
    if(precision_live.motion.disabled_native || precision_live.producer!=producer || producer<2 || producer>3)return;
    unsigned actor=0,model=0;
    if(entry-0x800712f4u<=0xc00u-56u && !((entry-0x800712f4u)%56u)){
        actor=title_word(entry+52);
        model=title_word(entry+4);
    }
    Objects_pacing *o=&precision_live.motion.objects[producer-2];
    actor_pacing(o,&precision_live.motion.model[producer-2],actor,model);
    /* Actor.type at +0x36, gem classes 0x53 through 0x57 in actor_type.h.
     * Classification is diagnostic only. Never read a prior frame's actor. */
    if(o->active && !(actor&3) && actor-0x80000000u<=0x200000u-0x58u)
        o->gem=((title_word(actor+0x34)>>16)-0x53u)<5u;
    if(o->active && producer==3 && !o->gem){
        unsigned tint=title_word(entry+48);
        o->gem=!(tint&0xffffffu) && (tint>>24)-1u<5u;
    }
}

extern unsigned cheat_open_live;
/* Subpages share a draw pool and can reuse the same letter addresses. */
static inline unsigned page_pad(unsigned state){
    if(state==13)return (title_word(0x80078d78u)<<8) | (title_word(0x80078d88u)&255);
    if(state==14)return title_word(0x8007566cu);
    if(state==15)return title_word(0x80075704u);
    if(state==3)return 4+(title_word(0x80075744u)&7u);
    if(state==2)return cheat_open_live?3:title_word(0x800757c8u);
    return 0;
}
void sprite_pass_pacing(int begin){
    if(precision_live.motion.disabled_native)return;
    unsigned state=title_word(0x800757d8u);
    if(begin){
        unsigned live=(world_render(state) || (menu_pad(state) && title_word(0x800758b8u))) &&
                      !title_word(0x80075714u);
        sprite_begin_pacing(live?title_word(0x800757b0u):0,state);
    }else if(precision_live.motion.sprite_lo)sprite_end_pacing(title_word(0x800757b0u));
}
