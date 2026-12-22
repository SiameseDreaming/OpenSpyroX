#include "pair.h"
static unsigned average_mode(void){
    return report_scene.elapsed?(unsigned)((uint64_t)report_scene.total*10000/report_scene.elapsed):0;
}
static void start_mode(enum Mode_mode mode){
    benchmarkMode=mode;
    auto_scene=profile_profile=game_world=enabled_motion=1;
    boot_level_live=10;
    request_camera=0;
    spin_profile=spin_mode(mode);
    uncappedBenchmark=raw_mode(mode);
}
// Called at the last parked frame after write_scene closed the paced CSV.
// Finish consuming this yield normally. The worker restores guest RAM just
// before the next game update, at the same boundary used to take the copy.
static void handoff_phase(void){
    if(!advance_mode(benchmarkMode,report_scene.done,report_scene.saved,pending_phase) ||
       !checkpoint_phase || failure_world || x_burst_stop_reason || telemetry_world[19]){
        release_phase();
        return;
    }
    paced_mode=(Summary_mode){average_mode(),report_scene.elapsed/1000,report_scene.miss,
                          report_scene.count,telemetry_world[8],telemetry_world[19]};
    benchmarkMode=Second_mode;
    pending_phase=1;
    spin_profile=angle_profile=0;
    uncappedBenchmark=1;
    memset(&run_scene,0,sizeof run_scene);
    memset(&report_scene,0,sizeof report_scene);
    memset(hist_profile,0,sizeof hist_profile);
    prev_profile=slowUs_scene=nativeOnly_scene=0;
    // Lifetime diagnostic counters use a new baseline at the first warmup park.
    terrainFrames_world=halfFrames_world=maskCount_uncapped=skyDraws_uncapped=0;
    telemetry_world[5]=telemetry_world[8]=telemetry_world[11]=telemetry_world[21]=0;
}
