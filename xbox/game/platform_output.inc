/* NXDK AC97 reports completion after both outputs release a buffer.
 * One writer at DPC level. No guest access, allocation, mixing or logging
 * inside the callback. Keep storage allocated for the device lifetime. */
#ifndef OUTPUT_live_TEST
#include <hal/audio.h>
#endif
enum { SLOTS_live=3, FRAMES_live=1024, BYTES_live=FRAMES_live*4 };
static uint32_t completed_live;
static struct {
    Uint8 *slot[SLOTS_live];
    unsigned valid[SLOTS_live],next,live,start,previous,count,worst,late;
    unsigned gaps[17],peaks[17],intervals[17];
} out_live;
static void complete_live(void *device,void *unused){
    (void)device;(void)unused;
    if(!__atomic_load_n(&out_live.live,__ATOMIC_ACQUIRE))return;
    unsigned i=out_live.next;
    unsigned now=GetTickCount(),gap=now-out_live.previous;
    out_live.previous=now;
    unsigned ctx=__atomic_load_n(&context_live,__ATOMIC_ACQUIRE);
    unsigned index=ctx && (ctx&63)<16?(ctx&63):16;
    out_live.intervals[index]+=gap;
    if(gap>out_live.peaks[index])out_live.peaks[index]=gap;
    if(gap>out_live.worst)out_live.worst=gap;
    if(gap>=32){++out_live.late;++out_live.gaps[index];}
    __atomic_add_fetch(&out_live.count,1,__ATOMIC_RELEASE);
    /* The just-finished slot may include startup or underrun silence. */
    __atomic_fetch_add(&completed_live,out_live.valid[i],__ATOMIC_RELEASE);
    unsigned before=ring_live.tail;
    Uint8 *submit=out_live.slot[i];
#ifdef CD_FILM_disc
    _Static_assert(BYTES_live==BLOCK_film*4,"cinematic audio block size");
    _Static_assert(SLOTS_live==DEVICE_film,"film DMA depth");
    if(__atomic_load_n(&song_film.active,__ATOMIC_ACQUIRE))submit=filmBlock_soundtrack(submit,gap);
    else
#endif
        play_live(NULL,out_live.slot[i],BYTES_live);
    out_live.valid[i]=ring_live.tail-before;
    out_live.next=(i+1)%SLOTS_live;
    XAudioProvideSamples(submit,BYTES_live,0);
}
static void open_live(void){
    Uint8 *base=MmAllocateContiguousMemoryEx(SLOTS_live*BYTES_live,0,0x03ffafff,0,
                                             PAGE_READWRITE|PAGE_WRITECOMBINE);
    for(unsigned i=0;i<SLOTS_live;i++){
        out_live.slot[i]=base?base+i*BYTES_live:
            MmAllocateContiguousMemoryEx(BYTES_live,0,0x03ffafff,0,PAGE_READWRITE|PAGE_WRITECOMBINE);
        if(!out_live.slot[i]){
            while(i)MmFreeContiguousMemory(out_live.slot[--i]);
            audio_live.device_error=1;
            return;
        }
        memset(out_live.slot[i],0,BYTES_live);
    }
    XAudioInit(16,2,complete_live,NULL);
    extern unsigned audioConnected_audio;
    if(!audioConnected_audio){audio_live.device_error=2;return;}

    for(unsigned i=0;i<SLOTS_live;i++){
        XAudioProvideSamples(out_live.slot[i],BYTES_live,0);
    }
    device_live=1;
}
#include "../travel/audio.inc"
static void stop_output_live(void){
    if(!device_live)return;
    __atomic_store_n(&out_live.live,0,__ATOMIC_RELEASE);
    XAudioPause();
}
static void output_log_live(FILE *f){
    unsigned now=GetTickCount();
    fprintf(f,"started=%u stalls=%u resumed=%u stalled=%u\n",started_travel,stalls_travel,resumes_travel,failed_travel);
    fprintf(f,"output=nxdk slots=%u callback_frames=%u completions=%u output_elapsed_ms=%u last_gap_ms=%u peak_gap_ms=%u gaps_ge_32ms=%u completed_pcm=%u\n",
        SLOTS_live,FRAMES_live,out_live.count,now-out_live.start,now-out_live.previous,
        out_live.worst,out_live.late,__atomic_load_n(&completed_live,__ATOMIC_ACQUIRE));
    for(unsigned i=0;i<17;i++)if(out_live.intervals[i])
        fprintf(f,"output_state=%d interval_ms=%u peak_gap_ms=%u gaps_ge_32ms=%u\n",
            i==16?-1:(int)i,out_live.intervals[i],out_live.peaks[i],out_live.gaps[i]);
}
