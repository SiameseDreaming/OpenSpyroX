// Test only. Enter the title's own idle fade, then select the new-game
// story route before it starts streaming. No save slot is selected.
static unsigned filmDone_render,filmStep_render,titleTicks_render;
static unsigned bridgeDraws_render,bridgeWait_render,bridgeLast_render;
static int bridge_render(unsigned state,unsigned level,int stream,unsigned submitted,unsigned draws,unsigned tris){
    if(++bridgeWait_render>2400)return -1;
    if(state || level!=10 || stream>=0 || submitted!=10 || !tris || draws==bridgeLast_render)return 0;
    bridgeLast_render=draws;
    return ++bridgeDraws_render>=12;
}
static void store_render(unsigned address,unsigned value){
    memcpy(memory.ram+(address-0x80000000u),&value,4);
}
void advance_render(void){
    if(!cinema_render || title_word(0x800757d8)!=13)return;
    unsigned mode=title_word(0x80078d78);
    if(!mode && title_word(0x80078d88)==3 && ++titleTicks_render==90)
        store_render(0x80078d80,990);
    if(mode==3 && !title_word(0x80078d7c) && !filmStep_render){
        store_render(0x80078d94,0);
        filmStep_render=1;
    }
}
// Mirror the ending triggers from the Gnasty Gnorc and Gnasty's Loot
// overlays. Cutscene_Update loads the new bundle on frame zero.
int nextFilm_render(void){
    if(!cinema_render)return 0;
    unsigned id=title_word(0x8007566c);
    if(!id)return 0;
    unsigned path=title_word(0x80075680);
    if(id!=filmStep_render || id>3 || (path&3) || path-0x80000000u>0x200000u-24)
        filmDone_render=2;
    else if(id==3 && combined_render){
        // DispatchSpecialCutscene's opening branch reloads actor tables
        // and starts a fresh Artisans game. Do not execute credits or save.
        filmStep_render=4;
        store_render(0x8007566c,1);
        return 0;
    }else if(id==3)filmDone_render=1;
    else{
        store_render(0x8007566c,++filmStep_render);
        store_render(0x8007579c,1);
        store_render(0x8007570c,0);
        store_render(0x80075814,0);
        store_render(path,0);
        return 1;
    }
    // Leave the guest parked before credits or progression changes.
    xbox_coop_coop_yield(&xbox_coop_scheduler);
    return 1;
}
