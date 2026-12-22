#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#define CD_FILM_disc
#define HOST_soundtrack
#include "disc.h"
typedef int SDL_GameController;
typedef int SDL_Thread;
enum { SDL_CONTROLLER_BUTTON_START=1,SDL_CONTROLLER_BUTTON_B=2 };
static unsigned ticks,scenario,frames,flags,closed,joined,elapsed;
static unsigned GetTickCount(void){return ticks;}
static uint64_t xbox_timing_read_tsc(void){return ticks*733000ull;}
#include "../soundtrack/audio.h"
static struct {unsigned live;} out_live;
static unsigned stop_disc,status_disc;
static unsigned state_disc(void){return status_disc;}
static void notify_disc(unsigned s){status_disc=s;}
static int reader_disc(void *p){return 0;}
static SDL_Thread *SDL_CreateThread(int (*fn)(void*),const char *name,void *arg){
    static SDL_Thread t;
    notify_disc(scenario==1?OPEN_disc:scenario==2?EMPTY_disc:scenario==3?WRONG_disc:READY_disc);
    return &t;
}
static void SDL_WaitThread(SDL_Thread *p,void *r){assert(stop_disc && !song_film.active);joined++;}
static void pb_wait_for_vbl(void){
    ticks+=17;
    if(scenario==1 && !song_film.active && !frames){
        if(ticks>900)notify_disc(READY_disc);
        else if(ticks>600)notify_disc(READ_disc);
        else if(ticks>400)notify_disc(MOVING_disc);
    }
    if(song_film.active){
        elapsed+=17;
        unsigned char silence[4096];
        if(scenario!=7 && elapsed*48>song_film.tail*1024){
            song_film.head++;
            filmBlock_soundtrack(silence,21);
        }
        if(scenario==6 && frames>20)notify_disc(REMOVED_disc);
    }
    assert(ticks<230000);
}
#define SDL_PumpEvents() ((void)0)
#define SDL_GameControllerUpdate() ((void)0)
#define pb_busy() 0
#define pb_reset() ((void)0)
#define pb_target_back_buffer() ((void)0)
#define pb_fill(...) ((void)0)
#define pb_erase_text_screen() ((void)0)
#define pb_draw_text_screen() ((void)0)
#define pb_finished() 0
static void pb_print(const char *fmt,...){
    va_list a;va_start(a,fmt);
    const char *text=va_arg(a,const char*);
    if(strstr(text,"TRAY OPEN"))flags|=1;
    if(strstr(text,"TRAY CLOSED   NO DISC"))flags|=2;
    if(strstr(text,"READING DISC"))flags|=4;
    if(strstr(text,"WRONG DISC"))flags|=8;
    if(strstr(text,"AUDIO UNAVAILABLE"))flags|=16;
    va_end(a);
}
static int SDL_GameControllerGetAttached(int *p){return scenario!=5 || frames<20;}
static int SDL_GameControllerGetButton(int *p,int key){
    if(scenario==7 && flags==16)return key==2;
    if(scenario==2 || scenario==3 || scenario==8)return ticks>500 && key==2;
    return (scenario==4 || scenario==9) && frames>=20 && key==(scenario==4?1:2);
}
#include "play.inc"
unsigned length_film(void){return 5678;}
void *openFilm_film(void){return &ticks;}
int capture_soundtrack(void *b,void *t){return t==b;}
void closeFilm_film(void *b){assert(!song_film.active && titleLevel_soundtrack==1);closed++;}
void dim_soundtrack(void *b,float f){assert(f>=0 && f<=1 && !song_film.active);}
void fadeFilm_soundtrack(void *b,float t,float f){assert(!song_film.active && t==lastFrame_fade);}
void drawFilm_film(void *b,float t){assert(song_film.active && t>=0 && t<5678);frames++;}
int main(void){
    titleImage_soundtrack=&ticks;
    for(scenario=0;scenario<10;scenario++){
        ticks=frames=flags=closed=joined=elapsed=0;
        out_live.live=scenario!=8;
        uint32_t park=0;uint64_t boundary=0;int pad=1;
        watch_soundtrack(&pad,&park,&boundary);
        assert(park==ticks && boundary==xbox_timing_read_tsc() && closed==1 && joined==out_live.live);
        if(scenario<=1)assert(lastFrame_fade>5677 && flags==(scenario?5:0));
        else if(scenario==2 || scenario==3 || scenario==8)
            assert(!frames && flags==(scenario==2?2:scenario==3?8:16));
        else assert(frames>=20 && ticks<3000);
    }
    puts("PASS preinserted CD, tray changes, wrong/empty disc, Start/B, disconnect, removal, stalled/missing audio and return fade");
}
