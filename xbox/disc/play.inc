#include "../soundtrack/play.inc"
extern unsigned length_film(void);
extern void *openFilm_film(void);
extern void closeFilm_film(void *);
extern void drawFilm_film(void *,float);
#ifndef HOST_soundtrack
#include "drive.inc"
#endif

static void prompt_disc(unsigned state){
    static const char *const messages[]={
        "CHECKING TRAY","TRAY OPEN","TRAY CLOSED   NO DISC","TRAY MOVING",
        "TRAY CLOSED   READING DISC","TRAY CLOSED   WRONG DISC",
        "DISC READ FAILED   REINSERT CD","DISC READY","DRIVE UNAVAILABLE","DISC REMOVED",
        "CD PLAYBACK INTERRUPTED","AUDIO UNAVAILABLE"
    };
    while(pb_busy()){}
    pb_reset();pb_target_back_buffer();
    pb_fill(0,0,pb_back_buffer_width(),pb_back_buffer_height(),0xff091526);
    pb_erase_text_screen();
    pb_print("\n\n\n\n\n\n\n\n\n\n        %s\n\n",
             state==READ_disc?"OK COMPUTER":"INSERT THE OK COMPUTER CD");
    pb_print("        %s\n\n        B  RETURN TO TITLE\n",messages[state]);
    pb_draw_text_screen();
    while(pb_finished()){}
}
static int cancel_disc(SDL_GameController *pad){
    pb_wait_for_vbl();
    SDL_PumpEvents();
    SDL_GameControllerUpdate();
    return !SDL_GameControllerGetAttached(pad) ||
           SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_START) ||
           SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_B);
}
static void run_disc(SDL_GameController *pad,void *buffer){
    unsigned shown=~0u,begin=GetTickCount();
    /* Leave the captured title visible during a quick initial probe. */
    while(state_disc()!=READY_disc){
        if(cancel_disc(pad))return;
        unsigned state=state_disc();
        if(state!=shown && state!=READY_disc && GetTickCount()-begin>=200){
            prompt_disc(state);shown=state;
        }
    }
    if(shown==~0u && titleLevel_soundtrack>=0){
        begin=GetTickCount();
        while(titleLevel_soundtrack>0){
            if(cancel_disc(pad))return;
            titleLevel_soundtrack=1-curve_soundtrack(GetTickCount()-begin,700);
            dim_soundtrack(buffer,titleLevel_soundtrack);
        }
    }else if(titleLevel_soundtrack>=0){
        titleLevel_soundtrack=0;
        dim_soundtrack(buffer,0);
    }
    if(state_disc()!=READY_disc)return;
    unsigned last=GetTickCount(),prior=0;
    __atomic_store_n(&song_film.active,1,__ATOMIC_RELEASE);
    while(!cancel_disc(pad) && state_disc()==READY_disc){
        unsigned n,stamp;
        do {
            n=__atomic_load_n(&song_film.tail,__ATOMIC_ACQUIRE);
            stamp=__atomic_load_n(&song_film.stamp,__ATOMIC_RELAXED);
        }while(n!=__atomic_load_n(&song_film.tail,__ATOMIC_ACQUIRE));
        unsigned now=GetTickCount();
        if(prior!=n){prior=n;last=now;}
        if(now-last>750u)break;
        unsigned samples=n>DEVICE_film?(n-DEVICE_film)*BLOCK_film:0;
        if(n>=DEVICE_film){
            unsigned elapsed=now-stamp;
            samples+=elapsed<22?elapsed*48:BLOCK_film;
        }
        if(samples>=length_film()*1920u)break;
        lastFrame_fade=samples/1920.f;
        drawFilm_film(buffer,lastFrame_fade);
    }
    __atomic_store_n(&song_film.active,0,__ATOMIC_RELEASE);
    if(state_disc()==ERROR_disc || (GetTickCount()-last>750u && state_disc()==READY_disc)){
        prompt_disc(state_disc()==ERROR_disc?PLAYERROR_disc:AUDIO_disc);
        while(!cancel_disc(pad)){}
    }
}
static void watch_soundtrack(SDL_GameController *pad,uint32_t *park,uint64_t *boundary){
    uint32_t ms=GetTickCount();
    uint64_t cycles=xbox_timing_read_tsc();
    void *buffer=openFilm_film();
    if(buffer){
        lastFrame_fade=-1;
        titleLevel_soundtrack=titleImage_soundtrack && capture_soundtrack(buffer,titleImage_soundtrack)?1:-1;
        prepare_soundtrack();
        song_film.head=song_film.tail=0;
        stop_disc=0;notify_disc(WAIT_disc);
        SDL_Thread *reader=NULL;
        if(__atomic_load_n(&out_live.live,__ATOMIC_ACQUIRE))
            reader=SDL_CreateThread(reader_disc,"CDDA",NULL);
        if(reader){
            run_disc(pad,buffer);
            __atomic_store_n(&stop_disc,1,__ATOMIC_RELEASE);
            SDL_WaitThread(reader,NULL);
        }else{
            prompt_disc(out_live.live?DEVICE_disc:AUDIO_disc);
            while(!cancel_disc(pad)){}
        }
        if(titleLevel_soundtrack==1)dim_soundtrack(buffer,1);
        return_fade(buffer);
        closeFilm_film(buffer);
    }
    *boundary+=xbox_timing_read_tsc()-cycles;
    *park+=(uint32_t)GetTickCount()-ms;
}
