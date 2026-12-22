/* Fifth sweep only. Exclude UI time across packet-free waits. A new
 * capture opens a fresh generation, as in the sparse gameplay profiler. */
static uint64_t parked_mixer;
static int active_mixer;
static void arm_mixer(void){
    if(!active_mixer){
        if(!++gen_live)++gen_live;
        mode_live=0;
        charged_live=excluded_mixer=0;
        memset(current_live,0,sizeof current_live);
        active_mixer=1;
    }else excluded_mixer+=xbox_timing_read_tsc()-parked_mixer;
    profile_live=1;
}
static unsigned count_mixer;
static unsigned short us_mixer(uint64_t cycles){
    return cycles>=65535u*733u?65535:(unsigned short)(cycles/733u);
}
static void capture_mixer(const TitleRow *r,unsigned slot,unsigned key){
    if(!active_mixer || count_mixer!=slot*KEYS_tour+key || count_mixer>=LEVELS_tour*KEYS_tour){
        suite_tour.error=27;return;
    }
#define SELF_mixer(name) current_live[H_live_##name].self
    cpu_mixer[count_mixer++]=(Cpu_mixer){title_count,pending_frame_live.worker/733,r->packets,r->vertices,
        us_mixer(SELF_mixer(RenderWorldChunks)),us_mixer(SELF_mixer(EmitActorDrawList)+SELF_mixer(EmitSecondaryActorPrimitives)),
        us_mixer(SELF_mixer(DrawOTag)+SELF_mixer(Shim_DrawOTag)),us_mixer(SELF_mixer(DispatchPackets)),
        us_mixer(SELF_mixer(MixBlock)),us_mixer(SELF_mixer(Psyz_CdPullSamples)),
        us_mixer(SELF_mixer(EmitSkyMesh)+SELF_mixer(DrawPortalsAndSky)),us_mixer(SELF_mixer(RasterizeSpritePrimQueue)),
        us_mixer(SELF_mixer(RasterizeSpyroModel)),pending_frame_live.blocks};
#undef SELF_mixer
}
static int save_mixer(FILE *status){
    FILE *f=fopen("E:\\OpenSpyro_CPU.csv","wb");
    int ok=f && fputs("level,key,yaw,frame,worker_us,packets,vertices,world_us,actors_us,ot_us,dispatch_us,mix_us,cd_us,sky_us,sprites_us,hero_us,blocks\n",f)>=0;
    for(unsigned i=0;ok && i<count_mixer;i++){
        Cpu_mixer *v=cpu_mixer+i;
        unsigned slot=i/KEYS_tour,k=i%KEYS_tour;
        ok=fprintf(f,"%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
            level_tour(slot),k,(anchors_tour[slot].yaw+32*k)&4095,v->frame,v->worker,v->packets,v->vertices,
            v->world,v->actors,v->ot,v->dispatch,v->mix,v->cd,v->sky,v->sprites,v->hero,v->blocks)>=0;
    }
    if(f && fclose(f))ok=0;
    fprintf(status,"cpu_samples=%u saved=%u\n",count_mixer,ok);
    return ok && count_mixer==LEVELS_tour*KEYS_tour;
}
