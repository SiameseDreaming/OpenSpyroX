#pragma once
/* Run the same checked projectors on the 3D overlay states. In particular,
 * title and FMV-free cinematics can be rendered with level zero. */
static inline int title_scene_native(unsigned mode,unsigned step){
    return mode==3 || (!mode && step-2u<=2u);
}
// Opening, standard ending and Loot use the same scripted actor pipeline.
static inline int scripted_render(unsigned id){return id>=1 && id<=3;}
static inline int native_scene_native(unsigned state){
    return state<=4 || state==8 || state==11 || state==9 || (state>=13 && state<=15);
}
static inline int native_level_native(unsigned state,unsigned level){
    return level!=0 || (state>=13 && state<=15);
}
/* Interpolate the approach, dialogue, boarding and landing. The
 * streaming wait has no continuous world camera. */
static inline int balloon_live(unsigned state,unsigned demo,unsigned sub){
    return state==12 && !demo && sub<=7;
}
