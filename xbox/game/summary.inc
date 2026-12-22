#include "../soak/stability.inc"
/* Snapshot parked frames only. A failure early in the route must not be
 * hidden by a clean last frame or an overwritten journal entry. */
static unsigned gpuErrors_check;
static void sample_check(void){
    sampleMemory_soak(&campaignState);
    Xbox_gpu_GpuStats g=xbox_gpu_gpu_stats();
    if(g.invalid || g.overflow || g.alloc_fail)gpuErrors_check++;
}
static int summary_check(const Campaign_campaign *p){
    extern unsigned hits_check,respawns_check,gameover_check,ready_check,routeStep_check(void),routeError_check(void);
    if(p->late)return 1;
    FILE *f=fopen("D:\\Checks.txt","wb");
    if(!f)return 0;
    int ok=fprintf(f,"run=%u step=%u route_error=%u hits=%u respawns=%u game_over=%u recovered=%u gpu_errors=%u write_errors=%u\n",
        runId_run,routeStep_check(),routeError_check(),hits_check,respawns_check,gameover_check,ready_check,gpuErrors_check,failures_campaignB)>0;
    extern unsigned repeats_qa,pickup_qa;
    ok=ok && writeMemory_soak(f);
    ok=ok && fprintf(f,"revisits=%u pickup=%u restores=%u previous_mask=%u snapshots=%u slow_disk=%u max_disk_ms=%u refills=%u queue_full=%u disk_failed=%u\n",
        repeats_qa,pickup_qa,restored_qa,prior_qa,disk_qa.written,disk_qa.slow,disk_qa.peak,rescues_qa,disk_qa.full,disk_qa.failed)>0;
    return fclose(f)==0 && ok;
}
static void verdict_check(void){
    extern unsigned repeats_qa,pickup_qa;
    pb_print("    REVISITS %u/17   PICKUP %u   RESTORES %u/2\n",repeats_qa,pickup_qa,restored_qa);
    extern unsigned hits_check,respawns_check,gameover_check,ready_check,routeStep_check(void),routeError_check(void);
    extern unsigned creditMask_travel,travelDraws_travel[2],travelMid_travel[2];
    unsigned audio=started_travel && !stalls_travel && !failed_travel && !audio_live.invalid &&
        !audio_live.device_error && !x_live_cd_error && audio_live.nonzero &&
        __atomic_load_n(&completed_live,__ATOMIC_ACQUIRE);
    unsigned native=creditMask_travel==0xfffff && travelMid_travel[0] && travelMid_travel[1] &&
        travelDraws_travel[0] && travelDraws_travel[1] && !gpuErrors_check;
    pb_print("    INPUT STEP %u ERROR %u   HITS %u   RESPAWNS %u\n",
        routeStep_check(),routeError_check(),hits_check,respawns_check);
    pb_print("    GAME OVER %u   RECOVERY %u   SAVE COMMITS %u\n",gameover_check,ready_check,commits_live);
    pb_print("    NATIVE COVERAGE %s   GPU ERRORS %u   AUDIO %s\n",
        native?"OK":"CHECK",gpuErrors_check,!audio?"FAIL":ring_live.underruns?"REVIEW":"OK");
}
