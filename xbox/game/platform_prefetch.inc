/* Header validation uses stdio. After attach the pack handles are read-only,
 * always positioned explicitly, with no further stdio reads until close. */
#ifdef XBOX_file_HOST_TEST
#include <pthread.h>
#include <semaphore.h>
#include <errno.h>
#else
#include <windows.h>
#endif
static int read_at_live(FILE *f,unsigned offset,void *dst,unsigned bytes){
#ifdef XBOX_file_HOST_TEST
    return !fseek(f,offset,SEEK_SET) && fread(dst,1,bytes,f)==bytes;
#else
    DWORD got=0;
    return SetFilePointer(f->handle,offset,NULL,FILE_BEGIN)==offset &&
        ReadFile(f->handle,dst,bytes,&got,NULL) && got==bytes;
#endif
}

/* A single request owns the file and inactive slot until the completion
 * signal. The consumer alone touches the active slot, guest and counters. */
enum { BANK_live=16, ENTRIES_live=LAST_live-FIRST_live };
static Audio_live slots_live[2][BANK_live] __attribute__((aligned(4096)));
static Audio_live *bank_live=slots_live[0];
static unsigned bank_start_live,bank_count_live,packed_open_live;
unsigned prefetch_stats_live[6]; /* queued, used, discarded, damaged, sync, unavailable */
static struct {
    unsigned live,pending,disabled,start,count,stop,forecast,rescue;
    Audio_live *dst;
#ifdef XBOX_file_HOST_TEST
    pthread_t thread;
    sem_t request,done;
#else
    HANDLE thread,request,done;
#endif
} io_live;
_Static_assert(sizeof fingerprints_live/sizeof *fingerprints_live ==
               (ENTRIES_live+BANK_live-1)/BANK_live,"PCM index size");
static unsigned load_bank_live(unsigned start,Audio_live *dst){
    if(start>=ENTRIES_live || start%BANK_live)return 0;
    unsigned count=ENTRIES_live-start;
    if(count>BANK_live)count=BANK_live;
    if(!read_at_live(audio_file_live,HEAD_live+start*PCM_live,dst,count*PCM_live))return 0;
    uint32_t h=2166136261u;
    for(unsigned i=0;i<count;i++){
        h=(h^dst[i].lba)*16777619u;
        h=(h^dst[i].source)*16777619u;
        h=(h^dst[i].checksum)*16777619u;
    }
    return h==fingerprints_live[start/BANK_live]?count:0;
}
#ifdef XBOX_file_HOST_TEST
static void wait_bank_live(sem_t *s){
    int result;
    do { result=sem_wait(s); } while(result && errno==EINTR);
    if(result)__builtin_trap();
}
#define WAIT_live(signal) wait_bank_live(&io_live.signal)
#define POST_live(signal) sem_post(&io_live.signal)
static void *read_ahead_live(void *arg){
#else
#define WAIT_live(signal) WaitForSingleObject(io_live.signal,INFINITE)
#define POST_live(signal) SetEvent(io_live.signal)
static DWORD __stdcall read_ahead_live(void *arg){
#endif
    (void)arg;
    for(;;){
        WAIT_live(request);
        if(io_live.stop)return 0;
        io_live.count=load_bank_live(io_live.start,io_live.dst);
        POST_live(done);
    }
}
static int start_banks_live(void){
#ifdef XBOX_file_HOST_TEST
    if(sem_init(&io_live.request,0,0))return 0;
    if(!sem_init(&io_live.done,0,0)){
        if(!pthread_create(&io_live.thread,NULL,read_ahead_live,NULL))return 1;
        sem_destroy(&io_live.done);
    }
    sem_destroy(&io_live.request);
#else
    io_live.request=CreateEvent(NULL,FALSE,FALSE,NULL);
    io_live.done=CreateEvent(NULL,FALSE,FALSE,NULL);
    if(io_live.request && io_live.done){
        io_live.thread=CreateThread(NULL,65536,read_ahead_live,NULL,0,NULL);
        if(io_live.thread)return 1;
    }
    if(io_live.request)CloseHandle(io_live.request);
    if(io_live.done)CloseHandle(io_live.done);
#endif
    return 0;
}
/* Retain four verified track-entry banks, independently of the rotating
 * sequential buffers. A cache hit still needs the normal record checksum,
 * location and history checks before the mixer may consume it. */
static Audio_live starts_live[4][BANK_live];
/* Only the consumer publishes restart entries, after the reader has
 * signalled a verified bank. The active playback bank remains untouched. */
/* Only the consumer samples these intervals during the first four
 * requests at a rescue restart. No timing probes on normal audio hits. */
static unsigned resume_left_live;
unsigned resume_cost_live[6]; /* planned stage, ready mask, copies, copy us, waits, wait us */
static inline uint64_t resume_begin_live(void){
#ifndef XBOX_file_HOST_TEST
    if(resume_left_live)return xbox_timing_read_tsc();
#endif
    return 0;
}
static inline void resume_end_live(unsigned slot,uint64_t begin){
    if(!resume_left_live)return;
    ++resume_cost_live[slot];
#ifndef XBOX_file_HOST_TEST
    resume_cost_live[slot+1]+=(unsigned)((xbox_timing_read_tsc()-begin)/733u);
#else
    (void)begin;
#endif
}
unsigned resume_io_live[4]; /* staged, consumed, failed, demand before staging */
static unsigned rescue_slot_live[4];
static unsigned first_live[4],valid_live[4],replace_live;
static int restart_live(unsigned start){
    for(unsigned i=0;i<4;i++)if(valid_live[i] && first_live[i]==start)return (int)i;
    return -1;
}
static void cache_bank_live(unsigned start,unsigned count,const Audio_live *src,unsigned rescue){
    unsigned i=replace_live++%4;
    first_live[i]=start;valid_live[i]=count;
    rescue_slot_live[i]=rescue;
    memcpy(starts_live[i],src,count*PCM_live);
}
static void close_banks_live(void){
    memset(valid_live,0,sizeof valid_live);
    memset(rescue_slot_live,0,sizeof rescue_slot_live);
    if(io_live.live){
        if(io_live.pending)WAIT_live(done);
        io_live.stop=1;
        POST_live(request);
#ifdef XBOX_file_HOST_TEST
        pthread_join(io_live.thread,NULL);
        sem_destroy(&io_live.done);
        sem_destroy(&io_live.request);
#else
        WAIT_live(thread);
        CloseHandle(io_live.thread);
        CloseHandle(io_live.done);
        CloseHandle(io_live.request);
#endif
    }
    memset(&io_live,0,sizeof io_live);
    bank_count_live=0;
}
static void schedule_live(unsigned next){
    if(io_live.pending || io_live.disabled || next>=ENTRIES_live || restart_live(next)>=0)return;
    if(!io_live.live){
        if(!start_banks_live()){
            io_live.disabled=1;
            ++prefetch_stats_live[5];
            return;
        }
        io_live.live=1;
    }
    io_live.forecast=io_live.rescue=0;
    io_live.start=next;
    io_live.dst=slots_live[bank_live==slots_live[0]];
    io_live.pending=1;
    ++prefetch_stats_live[0];
    POST_live(request);
}
static void queue_bank_live(unsigned lba){
    unsigned next=bank_start_live+bank_count_live;
    if(next/STRIDE_live==(lba-FIRST_live)%8)schedule_live(next);
}
/* Only harvest a stale prediction if the reader is already idle. */
static void retire_live(void){
#ifdef XBOX_file_HOST_TEST
    if(sem_trywait(&io_live.done))return;
#else
    if(WaitForSingleObject(io_live.done,0)!=WAIT_OBJECT_0)return;
#endif
    io_live.pending=0;
    ++prefetch_stats_live[io_live.count?2:3];
}
static unsigned refill_live(unsigned start){
    if(io_live.pending){
        uint64_t stamp=resume_begin_live();
        WAIT_live(done);
        resume_end_live(4,stamp);
        io_live.pending=0;
        if(!io_live.count)++prefetch_stats_live[3];
        else if(io_live.start!=start)++prefetch_stats_live[2];
        else{
            if(io_live.forecast)++disk_live[8];
            if(io_live.rescue)++resume_io_live[3];
            bank_live=io_live.dst;
            ++prefetch_stats_live[1];
            return io_live.count;
        }
    }
    ++prefetch_stats_live[4];
    return load_bank_live(start,bank_live);
}
static unsigned take_bank_live(unsigned start){
    int slot=restart_live(start);
    if(slot>=0){
        /* A pending read owns only the other slot. */
        uint64_t stamp=resume_begin_live();
        memcpy(bank_live,starts_live[slot],valid_live[slot]*PCM_live);
        resume_end_live(2,stamp);
        if(rescue_slot_live[slot]){
            ++resume_io_live[1];
            rescue_slot_live[slot]=0;
        }
        ++storage_live[4];
        return valid_live[slot];
    }
    unsigned count=refill_live(start);
    if(count && (!bank_count_live || start!=bank_start_live+bank_count_live)){
        cache_bank_live(start,count,bank_live,0);
    }
    return count;
}
#undef POST_live
#undef WAIT_live
