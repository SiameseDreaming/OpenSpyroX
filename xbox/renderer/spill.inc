// Any clipped triangle needs at most six output vertices. Reuse the tail
// only after all earlier sky and terrain reads have retired.
static int blocked_sky;
static int room_sky(unsigned needed){
    if(blocked_sky)return 0;
    if(base_camera+extra_camera+needed<=capacity_world)return 1;
    if(needed>capacity_world-scratch_world)return 0;
    if(!retire_sky()){
        // The batch was submitted. Never submit it twice or overwrite it.
        blocked_sky=1;
        extra_camera=0;
        telemetry_world[19]++;
        return 0;
    }
    telemetry_world[18]++;
    base_camera=scratch_world;
    extra_camera=0;
    return 1;
}
