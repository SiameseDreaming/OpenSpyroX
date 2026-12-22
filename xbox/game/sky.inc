/* Called at the original sky emission site. The pitch-adjusted view may
 * point into a temporary guest stack frame. Copy before it expires. */
static unsigned attempted_travel[2],accepted_travel[2],prepared_travel[2],fallback_travel[2];
typedef struct {
    unsigned disabled, mismatch, unavailable, busy, address, rotation;
} SkyReject_alpha;
static SkyReject_alpha rejects_alpha[2];
int sky_travel(unsigned matrix,unsigned fogged){
    if(!game_world)return 0;
    unsigned key=currentKey_render();
    if(key<512)return 0;
    unsigned kind=key==524;
    request_render=key;
    attempted_travel[kind]++;
    SkyReject_alpha *r=&rejects_alpha[kind];
    if(!enabled_world)r->disabled++;
    else if(!matchesLoadedScene())r->mismatch++;
    else if(!resident_world())r->unavailable++;
    else if(pending_world)r->busy++;
    else if(!xbox_memory_guest_valid(matrix,sizeof pendingCamera_world.rot))r->address++;
    else {
        Camera_motion pose={0};
        memcpy(pose.rot,xbox_memory_guest_checked(matrix,sizeof pose.rot),sizeof pose.rot);
        if(valid_motion(&pose)){
            pose.level=key;
            if(fogged){
                pose.page=title_word(0x800757d4);
                unsigned fade=title_word(0x8007575c);
                pose.scroll=fade<4096?fade:4096;
            }
            pendingCamera_world=pose;
            pendingClean_pause=0;
            pending_world=1;
            skySkipped_world++;
            accepted_travel[kind]++;
            return 1;
        }
        r->rotation++;
    }
    fallback_travel[kind]++;
    return 0;
}
