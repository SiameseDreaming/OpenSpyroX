static unsigned load_tour(unsigned stage,unsigned level){
    suite_tour.stage=stage;
    suite_tour.entered=suite_tour.wait=suite_tour.tick=0;
    put_live(0x80075814u,0);
    digital_live(0);
    return level;
}
static unsigned before_tour(void){
    drive_live=spectator_live=0;
    if(finished_launch || suite_tour.error || tour_live.error || act_live.error)return 0;
    if(firstWarp_render){
        firstWarp_render=0;
        if(title_word(0x800757d8u)!=0){suite_tour.error=30;return 0;}
        return load_tour(SCAN_tour,level_tour(0));
    }
    if(suite_tour.stage==ACTION_tour){
        if(!act_live.done)return original_before_tour();
        return load_tour(SCAN_tour,level_tour(0));
    }
    if(suite_tour.stage==PAIR_tour)return before_route();
    if(suite_tour.stage==STRESS_tour){
        if(suite_tour.lab_done){
            benchmarkRoute.selected=1;
            return load_tour(PAIR_tour,10);
        }
        return 0;
    }
    prepare_tour();
    if(title_word(0x800757d8u) || (int32_t)title_word(0x80075864u)>=0){
        if(suite_tour.entered || ++suite_tour.wait>1800)suite_tour.error=23;
        return 0;
    }
    unsigned level=level_tour(suite_tour.slot);
    if(title_word(0x8007596cu)!=level || title_word(0x80075714u)){
        suite_tour.error=24;return 0;
    }
    if(!suite_tour.entered){
        memcpy(suite_tour.xyz,xbox_memory_guest_checked(0x80076df8u,12),12);
        memcpy(suite_tour.angles,xbox_memory_guest_checked(0x80076e1cu,6),6);
        suite_tour.entered=1;
    }
    if(suite_tour.tick==DURATION_launch){
        if(sweep_launch && suite_tour.slot+1==LEVELS_tour){finished_launch=1;return 0;}
        if(++suite_tour.slot==LEVELS_tour)return load_tour(STRESS_tour,10);
        return load_tour(SCAN_tour,level_tour(suite_tour.slot));
    }
    if(suite_tour.issued<DURATION_launch && suite_tour.issued%PASS_tour==0)put_live(0x80075ac0u,0x51c00000u+level);
    digital_live(0);
    put_live(0x800756ccu,2);
    put_live(0x80075814u,!sweep_launch);
    put_live(0x80075918u,0);
    if(level%10==5)put_live(0x80075840u,3600);
    spectator_live=1;
    camera_tour();
    suite_tour.pose=0; /* Require the guest camera hook too. */
    return 0;
}
unsigned bench_before_live(void){
    return suite_tour.stage?before_tour():original_before_tour();
}
