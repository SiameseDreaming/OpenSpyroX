#pragma once
// IDs follow cutscene_id.h. The title overlay hands mode 3 to StoryIntro,
// which draws a card instead of the title's world.
static unsigned bundleKey_render(unsigned state,unsigned mode,unsigned id){
    if(state==13 && mode<3)return 256;
    return state==14 && id<4 ? 256+id : 0;
}
static const char *sceneName_render(unsigned state,unsigned sub,unsigned id){
    if(state==13)return sub==3?"story_card":"title";
    if(state==14){
        static const char *names[]={"title_backdrop","opening","ending","loot_ending"};
        return id<4?names[id]:"unknown_cutscene";
    }
    if(state==12 && sub==4)return "level_card";
    if(state==1)return "level_load";
    if(state==10)return "menu_transition";
    if(state==15)return "credits";
    return state==0?"gameplay":"other";
}
