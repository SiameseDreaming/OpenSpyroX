#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "timing_gpu_profile.h"
typedef uint8_t Uint8;
#define OUTPUT_live_TEST
#define SDLCALL
#define PAGE_READWRITE 1
#define PAGE_WRITECOMBINE 2
static unsigned tick,paused,submitted,alloc_error;
static int fail;
static void (*irq_live)(void*,void*);
static Uint8 dma_live[3*4096];
static void *MmAllocateContiguousMemoryEx(unsigned n,unsigned low,unsigned high,unsigned align,unsigned flags){
    assert(n==sizeof dma_live && !low && high<0x4000000 && !align && flags==3);
    return alloc_error?NULL:dma_live;
}
static void XAudioInit(int bits,int channels,void (*cb)(void*,void*),void *arg){
    assert(bits==16 && channels==2 && !arg);irq_live=cb;
}
static void XAudioProvideSamples(Uint8 *p,unsigned n,int final){
    assert(p==dma_live+4096*(submitted%3) && n==4096 && !final);++submitted;
}
static void XAudioPlay(void){assert(submitted==3);paused=0;}
static void XAudioPause(void){paused=1;}
static unsigned GetTickCount(void){return tick;}
static FILE *openlog(const char *path,const char *mode){
    assert(strstr(path,"OpenSpyro_AUDIO") && !strcmp(mode,"wb"));
    return tmpfile();
}
uint32_t x_live_empty_skips,x_live_cd_cycles,x_live_cd_frames,x_live_cd_calls,x_live_cd_error;
#include "platform_frame.h"
#define fopen openlog
unsigned asset_stats_live[9],stream_stats_live[9],prefetch_stats_live[6];
#include "platform_probe.inc"
#undef fopen
int x_live_game_mix(short *pcm){
    if(fail)return -1;
    for(unsigned i=0;i<735;i++){pcm[i*2]=1200;pcm[i*2+1]=-600;}
    return 1;
}
int main(void){
    static Ring_live pcm;
    unsigned seed=12345;
    pcm.head=pcm.tail=0xfffff000u;
    for(unsigned j=0;j<400;j++){
        short input[1470],last[2]={pcm.last[0],pcm.last[1]};
        for(unsigned k=0;k<1470;k++){seed=seed*1664525u+1013904223u;input[k]=(short)(seed>>16);}
        unsigned start=pcm.head;
        assert(push_live(&pcm,input));
        for(unsigned k=0;k<800;k++)for(unsigned c=0;c<2;c++){
            unsigned ix=k*147/160;
            int phase=(int)(k*147%160),prev=ix?input[(ix-1)*2+c]:last[c];
            assert(pcm.data[(start+k)&(CAP_live-1)][c]==(prev*(160-phase)+input[ix*2+c]*phase)/160);
        }
        pcm.tail=pcm.head;
    }
    puts("PASS 320000 exact stereo samples, signed rounding, ring wrap and block boundaries");
    static Ring_live wrap;
    short signal[1470];
    for(unsigned i=0;i<1470;i++)signal[i]=11;
    wrap.head=wrap.tail=CAP_live-31;
    memset(wrap.data,1,sizeof wrap.data);
    assert(silent_live(&wrap,signal) && queued_live(&wrap)==800 && wrap.last[1]==11);
    for(unsigned i=0;i<800;i++)assert(!wrap.data[(wrap.tail+i)%CAP_live][0] && !wrap.data[(wrap.tail+i)%CAP_live][1]);
    wrap.head=wrap.tail+CAP_live;
    assert(!silent_live(&wrap,signal));
    alloc_error=1;open_live();assert(!device_live && audio_live.device_error && !submitted);
    alloc_error=audio_live.device_error=0;
    trial_live=SILENT_live;open_live();pump_live();assert(!audio_live.blocks);
    close_frame_live(100,UINT32_MAX-3,1,0,1,0);
    enabled_live=1;
    pump_live();assert(cost_live.muted==9 && cost_live.blocks==8 && queued_live(&ring_live)==6400);
    resumed_live=125;
    pending_frame_live.worker=170-resumed_live;
    pending_frame_live.stream=2;
    close_frame_live(200,4,2,0,33,1);
    assert(frame_count_live==1 && frames_live[0].blocks==8 && frames_live[0].mix==cost_live.mix);
    assert(frames_live[0].submit==8 && frames_live[0].elapsed==100 && !pending_frame_live.blocks);
    FILE *frame_file=tmpfile();
    assert(frame_file && write_frames_live(frame_file));
    rewind(frame_file);
    char line[512];
    assert(fgets(line,sizeof line,frame_file) && strstr(line,"submit_in_capture_cycles"));
    assert(fgets(line,sizeof line,frame_file) && strstr(line,"2,0,33,100,45,0,0,8,2,0,0,0,0,8,")==line);
    assert(!fgets(line,sizeof line,frame_file));
    fclose(frame_file);
    for(unsigned i=0;i<1300;i++)close_frame_live(201+i,5,i,8,34,1);
    assert(frame_count_live==1301 && frames_live[100].frame==1299 && frames_live[101].frame==100);
    puts("PASS frame timing CSV, audio blocks, rollover, reset and capacity");
    assert(ring_live.last[0]==1200 && ring_live.last[1]==-600 && !ring_live.data[10][0]);
    short boot[2048];
    for(unsigned i=0;i<6;i++)consume_live(&ring_live,(Uint8 *)boot,1024);
    assert(!ring_live.underruns && queued_live(&ring_live)==256);
    puts("PASS first pump covers six callbacks during the measured 117 ms boot gap");
    memset(&ring_live,0,sizeof ring_live);trial_live=BASE_live;
    puts("PASS silent output preserves mix cadence, interpolation history and ring bounds");
    short samples[2048];
    /* 10 seconds at 20-30 game updates per second, independent device clock. */
    unsigned next=0;
    for(tick=1;tick<=10000;tick++){
        if(tick>=next){pump_live();next=tick+33+(tick%18);}
        if(tick*48/1024!=(tick-1)*48/1024){
            unsigned i=out_live.next;
            irq_live(NULL,NULL);
            memcpy(samples,out_live.slot[i],sizeof samples);
            assert(completed_live==(out_live.count>3?(out_live.count-3)*1024:0));
            assert(samples[2046]==1200 && samples[2047]==-600);
        }
        assert(queued_live(&ring_live)<TARGET_live+800);
    }
    assert(!ring_live.underruns && ring_live.callbacks==468);
    assert(out_live.count==468 && out_live.worst==22 && !out_live.late && submitted==471);
    unsigned prev_id=pump_id_live;
    audio_context_live(8,64,216000);
    assert((context_live>>14)==216000 && (context_live&63)==8 && ((context_live>>6)&255)==64);
    audio_context_live(0,50,6480);
    tick=prev_live+150;
    for(unsigned i=0;i<8;i++)play_live(NULL,(Uint8*)samples,sizeof samples);
    assert(ring_live.underruns==1 && samples[0]==0);
    pump_live();play_live(NULL,(Uint8*)samples,sizeof samples);assert(samples[0]==1200);
    assert(events_live[0].pump==prev_id && peak_gap_live==150 && slow_live==1);
    Refill_live last=refills_live[(logged_live-1)%128];
    assert(last.id==prev_id+1 && last.before<1024 && last.after>=TARGET_live);
    assert(phases_live[0].underruns==1 && phases_live[0].waiting && phases_live[16].calls==468);
    assert(events_live[0].context==((6480u<<14)|(50u<<6)));
    audio_context_live(14,11,6481);
    for(unsigned i=0;i<8;i++)play_live(NULL,(Uint8*)samples,sizeof samples);
    assert(phases_live[14].underruns==1 && phases_live[14].missing+phases_live[0].missing==ring_live.missing);
    pump_live();play_live(NULL,(Uint8*)samples,sizeof samples);
    for(unsigned i=0;i<130;i++){tick+=100;pump_live();}
    assert(logged_live>=130 && refills_live[(logged_live-1)%128].id==pump_id_live);
    audio_context_live(1,30,6500);
    unsigned lost=ring_live.missing;
    for(unsigned gap=101;gap<=118;gap+=17){
        pump_live();
        assert(queued_live(&ring_live)>=6400 && queued_live(&ring_live)<7200);
        tick+=gap;
        for(unsigned i=0;i<(gap*48+1023)/1024;i++)play_live(NULL,(Uint8*)samples,sizeof samples);
        assert(ring_live.missing==lost && samples[0]==1200);
    }
    pump_live();
    unsigned head=ring_live.head,tail=ring_live.tail;
    audio_context_live(0,30,6501);
    pump_live();
    assert(head==ring_live.head && tail==ring_live.tail);
    for(unsigned i=0;i<3;i++)play_live(NULL,(Uint8*)samples,sizeof samples);
    pump_live();
    assert(queued_live(&ring_live)>=TARGET_live && queued_live(&ring_live)<TARGET_live+800);
    puts("PASS loading stalls of 101 and 118 ms, continuous playback and normal gameplay target");
    play_live(NULL,(Uint8*)samples,sizeof samples);
    fail=1;pump_live();assert(audio_live.invalid);
    x_live_terminal=1;report_live();assert(paused && x_live_exported && x_live_terminal);
    unsigned before_stop=submitted;
    irq_live(NULL,NULL);assert(submitted==before_stop);
    puts("PASS DMA rotation, priming, completed PCM clock, allocation failure and stop");
    puts("PASS 10 simulated seconds, 468 callbacks, bounded buffering, stall recovery, failed mix and stop export");
}
