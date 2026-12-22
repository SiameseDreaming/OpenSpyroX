static Water_pause water_pause;
unsigned animated_pause[3];
// Atlas slots above the untextured tile are unused. Keep authored frames
// resident there and change the terrain UVs instead of overwriting live tiles.
typedef struct {unsigned key[8],valid;} Resident_pause;
static Resident_pause frames_pause[128];
static unsigned next_pause,limit_pause;
unsigned reuse_pause[4];
static uint8_t busy_pause[128];
static void markAtlas_pause(void){
    for(unsigned q=0;q<water_pause.count;q++)
        busy_pause[slotUV_pause(water_pause.tiles[q].id)]=1;
}
static unsigned victim_pause(unsigned id,unsigned wide){
    unsigned first=cache_terrain->tiles+1;
    unsigned count=wide || first>=limit_pause?1:limit_pause-first;
    for(unsigned j=0;j<count;j++){
        unsigned slot=wide || first>=limit_pause?id:first+(reuse_pause[3]+j)%count;
        if(busy_pause[slot])continue;
        unsigned q=0;
        for(;q<water_pause.count;q++){
            unsigned other=water_pause.tiles[q].id;
            if(other!=id && slotUV_pause(other)==slot)break;
        }
        if(q==water_pause.count){reuse_pause[3]+=j+1;return slot;}
    }
    return 128;
}
static void beginAtlas_pause(void){
    memset(busy_pause,0,sizeof busy_pause);
    memset(frames_pause,0,sizeof frames_pause);
    memset(offsetUV_pause,0,sizeof offsetUV_pause);
    next_pause=cache_terrain->tiles+1;
    limit_pause=cache_terrain->large?112:128;
    for(unsigned i=0;i<water_pause.count;i++){
        Tile_pause *t=water_pause.tiles+i;
        if(!t->id && cache_terrain->large)continue;
        frames_pause[t->id].valid=1;
        memcpy(frames_pause[t->id].key,t->words+2,32);
    }
}
static void refresh_pause(const uint8_t *ram){
    unsigned mask=dirty_pause(&water_pause,ram),wrote=0;
    while(mask){
        unsigned i=__builtin_ctz(mask);mask&=mask-1;
        Tile_pause *t=water_pause.tiles+i;
        const uint32_t *record=span_terrain(ram,water_pause.base+168*t->id,42);
        unsigned wide=!t->id && cache_terrain->large;
        unsigned dst=t->id;
        if(!wide){
            for(dst=0;dst<next_pause && dst<limit_pause;dst++)
                if(frames_pause[dst].valid && !memcmp(frames_pause[dst].key,record+2,32))break;
        }
        if(!wide && dst<next_pause && dst<limit_pause)reuse_pause[0]++;
        else{
            if(!wide && next_pause<limit_pause)dst=next_pause++;
            else {
                dst=victim_pause(t->id,wide);
                if(dst==128){
                    // A fence retires every slot sampled since the last wait.
                    if(!x_live_idle()){animated_pause[2]++;break;}
                    memset(busy_pause,0,sizeof busy_pause);
                    reuse_pause[2]++;
                    dst=victim_pause(t->id,wide);
                    if(dst==128){animated_pause[2]++;continue;}
                }
            }
            tile_pause(nativeT_world,record,dst,cache_terrain->large,compact_world);
            wrote=1;reuse_pause[1]++;
            if(!wide){memcpy(frames_pause[dst].key,record+2,32);frames_pause[dst].valid=1;}
        }
        offsetUV_pause[t->id]=(int)dst-(int)t->id;
        memcpy(t->words,record,168);
        animated_pause[0]+=t->kind&1;animated_pause[1]+=t->kind>>1;
    }
    if(wrote)__asm__ volatile("sfence":::"memory");
}
