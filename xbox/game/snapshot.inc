/* The game worker is parked. Do not stop playback or read DMA samples. */
static void snapshotAudio_audio(void){
    extern unsigned audioConnected_audio;
    FILE *f=fopen("D:\\AudioStart.txt","wb");
    if(!f)return;
    fprintf(f,"run=%u irq_connected=%u device_error=%u enabled=%u started=%u invalid=%u\n",
        runId_run,audioConnected_audio,audio_live.device_error,enabled_live,started_travel,audio_live.invalid);
    fprintf(f,"blocks=%u nonzero=%u queued=%u callbacks=%u completed_pcm=%u stalls=%u resumed=%u stalled=%u\n",
        audio_live.blocks,audio_live.nonzero,queued_live(&ring_live),
        __atomic_load_n(&out_live.count,__ATOMIC_ACQUIRE),__atomic_load_n(&completed_live,__ATOMIC_ACQUIRE),
        stalls_travel,resumes_travel,failed_travel);
    fclose(f);
}
