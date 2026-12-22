/* Start on the producer's first primed queue. No DMA callbacks during
 * launcher/menu idle. Never reinitialise a live HAL or reuse a DMA slot. */
static unsigned started_travel,lastProgress_travel,lastCount_travel,stalls_travel,resumes_travel,failed_travel;
static void service_travel(void){
    unsigned now=GetTickCount();
    if(!started_travel){
        if(queued_live(&ring_live)<TARGET_live)return;
        started_travel=1;
        out_live.start=out_live.previous=lastProgress_travel=now;
        __atomic_store_n(&out_live.live,1,__ATOMIC_RELEASE);
        XAudioPlay();
        return;
    }
    if(!__atomic_load_n(&out_live.live,__ATOMIC_ACQUIRE))return;
    unsigned count=__atomic_load_n(&out_live.count,__ATOMIC_ACQUIRE);
    if(count!=lastCount_travel){
        lastCount_travel=count;
        lastProgress_travel=now;
        if(stalls_travel>resumes_travel)resumes_travel=stalls_travel;
        failed_travel=0;
    }else if(now-lastProgress_travel>=250 && queued_live(&ring_live)>=TARGET_live && !failed_travel){
        if(stalls_travel!=resumes_travel || stalls_travel>=3){
            failed_travel=1;
            return;
        }
        lastProgress_travel=now;
        ++stalls_travel;
        XAudioPause();
        XAudioPlay();
    }
}
