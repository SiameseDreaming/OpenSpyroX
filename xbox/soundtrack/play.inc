static void *titleImage_soundtrack;
extern int capture_soundtrack(void *buffer,void *title);
extern void dim_soundtrack(void *buffer,float intensity);

static float titleLevel_soundtrack, lastFrame_fade;
extern void fadeFilm_soundtrack(void *buffer,float frame,float level);

static float curve_soundtrack(unsigned elapsed,unsigned duration){
    float u=elapsed>=duration?1.f:(float)elapsed/duration;
    return u*u*(3-2*u);
}

/* Keep the title parked until its captured frame is fully visible. */
static void return_fade(void *buffer){
    if(titleLevel_soundtrack<0)return;
    unsigned start=GetTickCount();
    if(lastFrame_fade>=0 && lastFrame_fade<226.8f*25){
        for(;;){
            pb_wait_for_vbl();
            SDL_PumpEvents();
            unsigned ms=GetTickCount()-start;
            fadeFilm_soundtrack(buffer,lastFrame_fade,1-curve_soundtrack(ms,200));
            if(ms>=200)break;
        }
        start=GetTickCount();
    }
    float from=titleLevel_soundtrack;
    unsigned duration=(unsigned)((1-from)*450)+1;
    while(titleLevel_soundtrack<1){
        pb_wait_for_vbl();
        SDL_PumpEvents();
        titleLevel_soundtrack=from+(1-from)*curve_soundtrack(GetTickCount()-start,duration);
        dim_soundtrack(buffer,titleLevel_soundtrack);
    }
}

