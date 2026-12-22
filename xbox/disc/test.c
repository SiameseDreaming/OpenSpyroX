/* Exercise the console reader with synthetic TOCs and generated stereo sectors.
 * A deterministic consumer runs whenever the producer fills its queue. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define HOST_soundtrack
#define CD_FILM_disc
#define SDLCALL
typedef unsigned ULONG;
typedef int NTSTATUS;
typedef void *HANDLE;
typedef const char *ANSI_STRING;
typedef int OBJECT_ATTRIBUTES;
typedef struct {int Status;unsigned Information;} IO_STATUS_BLOCK;
#define NT_SUCCESS(x) ((x)>=0)
#define RtlInitAnsiString(a,b) (*(a)=b)
#define InitializeObjectAttributes(a,b,c,d,e) assert(!strcmp(*(b),"\\Device\\Cdrom0"))
#define NtOpenFile(a,b,c,d,e,f) ((void)&attributes,(void)&io,*(a)=&mockDrive,0)
static int mockDrive;
static unsigned ticks,stage,opens,reads,failAt,removed,wrong,swap,first,expected;
static unsigned GetTickCount(void){return ++ticks;}
static unsigned length_film(void){return 5678;}
#include "../soundtrack/audio.h"
static unsigned char toc[804];
static void makeTOC(void){
    unsigned times[]={284,383,268,265,299,262,117,231,285,229,260,325};
    toc[1]=106;toc[2]=1;toc[3]=12;
    unsigned addr=150;
    for(unsigned i=0;i<13;i++){
        unsigned char *p=toc+4+8*i;
        p[1]=16;p[2]=i<12?i+1:170;p[5]=addr/4500;p[6]=addr/75%60;p[7]=addr%75;
        if(i==9)first=addr-150;
        if(i<12)addr+=75*times[i];
    }
}
static int HalReadSMCTrayState(ULONG *state,ULONG *count){
    *state=removed && reads>=removed?16:96;*count=4;return 0;
}
static int NtDeviceIoControlFile(HANDLE h,void *e,void *a,void *b,IO_STATUS_BLOCK *io,
    unsigned code,void *in,unsigned size,unsigned char *out,unsigned bytes){
    assert(h==&mockDrive);
    if(code==0x24000){
        assert(bytes==804);memcpy(out,toc,108);io->Information=108;
        if(wrong)out[3]=2;
        opens++;return 0;
    }
    assert(code==0x2403e && size==16 && bytes==2352);
    uint32_t arg[4];memcpy(arg,in,16);
    assert(arg[0]==(first+reads)*2048 && arg[1]==0 && arg[2]==1 && arg[3]==2);
    if(failAt && reads==failAt){io->Information=123;return 0;}
    for(unsigned i=0;i<588;i++){
        int16_t sample=1000+(reads*588+i)%2000;
        for(unsigned ch=0;ch<2;ch++){
            int16_t x=ch?-sample:sample;
            out[4*i+2*ch+swap]=(uint8_t)x;
            out[4*i+2*ch+1-swap]=(uint16_t)x>>8;
        }
    }
    reads++;io->Information=2352;return 0;
}
static void NtClose(HANDLE h){assert(h==&mockDrive);}
static void SDL_Delay(unsigned ms);
#include "drive.inc"
static void consume(void){
    unsigned char silence[4096];
    int16_t *p=(int16_t*)filmBlock_soundtrack(silence,21);
    assert(p!=(int16_t*)silence);
    for(unsigned i=0;i<1024;i++,expected++){
        if(!expected || expected>=5678*1920)assert(!p[2*i] && !p[2*i+1]);
        else{
            assert(p[2*i]==-p[2*i+1]);
            if(expected>1)assert(p[2*i]>=1000 && p[2*i]<=2999);
        }
    }
}
static void SDL_Delay(unsigned ms){
    assert(++stage<20000);
    if(ms==3)consume();
    if(ms==80){assert(state_disc()==WRONG_disc || state_disc()==ERROR_disc);stop_disc=1;}
}
static void start(void){
    prepare_soundtrack();
    song_film.head=song_film.tail=0;
    reads=stage=expected=stop_disc=0;
    notify_disc(WAIT_disc);reader_disc(NULL);
}
int main(void){
    Track_disc tr;
    makeTOC();
    assert(layout_disc(toc,108,&tr) && tr.first==first && tr.end-first==229*75);
    for(unsigned n=0;n<108;n++)assert(!layout_disc(toc,n,&tr));
    for(int i=0;i<12;i++){
        toc[5+i*8]|=4;assert(!layout_disc(toc,108,&tr));makeTOC();
        toc[11+i*8]=75;assert(!layout_disc(toc,108,&tr));makeTOC();
    }
    assert(tray_disc(16)==OPEN_disc && tray_disc(64)==EMPTY_disc && tray_disc(96)==READ_disc && tray_disc(32)==MOVING_disc);
    wrong=1;start();assert(!reads && state_disc()==WRONG_disc);wrong=0;
    failAt=20;start();assert(state_disc()==ERROR_disc);failAt=0;
    removed=40;start();assert(state_disc()==REMOVED_disc);removed=0;
    puts("PASS tray states, wrong disc, malformed TOC, short reads, removal");
    for(swap=0;swap<=1;swap++){
        start();assert(state_disc()==READY_disc);
        while(song_film.head>song_film.tail)consume();
        assert(reads==5678*3 && expected==(10647+DEVICE_film)*1024u);
        printf("PASS byte order %u, %u sectors, 10901760 stereo frames plus drain\n",swap,reads);
    }
}
