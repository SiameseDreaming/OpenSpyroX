#include "../renderer/play.h"
#include "../renderer/scene.h"
unsigned live_world,enabled_world,frozen_world,modelPackets_world,withDepth_world,terrainFrames_world,halfFrames_world;
Camera_motion camera_world;
static Camera_motion pendingCamera_world;
static unsigned pending_world,worldSkipped_world,skySkipped_world,game_world;
static unsigned displays_world,logError_world;
static int failure_world;
static unsigned loaded_match;
extern unsigned capture_match,submitted_match,levelDraw_match,triangles_match;
#include "../renderer/cinema.h"
static unsigned request_render,requests_render,worldPtr_render,worldTiles_render;
extern unsigned cinemaDraws_render[4];
#include "../travel/route.h"
static unsigned special_travel(void){
    unsigned state=title_word(0x800757d8);
    if(state!=1 && state!=9 && state!=12 && state!=15)return 0;
    return key_travel(state,title_word(0x800777e8),title_word(0x80075704),title_word(0x800757ac));
}
static unsigned skyList_travel,skyCount_travel,skyLevel_travel;
static unsigned currentKey_render(void){
    if(game_world){
        unsigned special=special_travel();
        if(special)return special;
    }
    if(game_world){
        unsigned key=bundleKey_render(title_word(0x800757d8),title_word(0x80078d78),title_word(0x8007566c));
        if(key || title_word(0x800757d8)==13 || title_word(0x800757d8)==14)return key;
    }
    return title_word(0x8007596c);
}
static int matchesLoadedScene(void){
    if(loaded_match>=512)
        return loaded_match==currentKey_render() && skyList_travel==title_word(0x80078a44) &&
               skyCount_travel==title_word(0x80078a40) && skyLevel_travel==title_word(0x8007596c);
    if(loaded_match>=256)
        return loaded_match==currentKey_render() && worldPtr_render==title_word(0x800785a8) &&
               worldTiles_render==title_word(0x800785c4);
    return loaded_match && loaded_match==currentKey_render() &&
        (!sweep_launch || (suite_tour.entered && loaded_match==level_tour(suite_tour.slot)));
}
unsigned cleanFrame_pause;
static unsigned pendingClean_pause;
static int resident_world(void){
    unsigned state=title_word(0x800757d8);
    if(game_world && special_travel()>=512)
        return !title_word(0x80075714) && title_word(0x80078a40)>0 && title_word(0x80078a40)<=256;
    if(game_world && (state==13 || state==14 || state==15))
        return currentKey_render()>=256 && !title_word(0x80075714) &&
            title_word(0x800785ac)>0 && title_word(0x800785ac)<=255;
    if(cleanMenu_pause(state,title_word(0x800758b8)))state=0;
    return world_world(title_word(0x8007596c),state,title_word(0x800777e8),
                    title_word(0x80075714),title_word(0x800785ac));
}
// Native terrain and actors share the wide viewport on the capture draw.
// Legacy VRAM captures still need NativeMenuBackdrop's matrix compression.
int nativeBackdrop_pause(void){
    return enabled_world && cleanMenu_pause(title_word(0x800757d8),title_word(0x800758b8)) &&
           matchesLoadedScene() && resident_world();
}
// Runs exclusively on the game worker. Retain actor/portal visibility gates.
#include "sky.inc"
int bypass_world(unsigned sky){
    if(game_world && special_travel()>=512)return 0;
    if(game_world && !sky && title_word(0x800757d8)>=13){
        requests_render++;
        request_render=currentKey_render();
    }
    if(!enabled_world || !matchesLoadedScene())return 0;
    if(!resident_world())return 0;
    if(sky){
        if(!pending_world)return 0;
        skySkipped_world++;
        return 1;
    }
    memcpy(pendingCamera_world.rot,memory.ram+0x76de4,sizeof pendingCamera_world.rot);
    memcpy(pendingCamera_world.eye,memory.ram+0x76df8,sizeof pendingCamera_world.eye);
    pendingCamera_world.level=loaded_match;
    gates_world(memory.ram+0x771c8,(int)title_word(0x80076e24));
    worldSkipped_world++;
    pendingClean_pause=cleanMenu_pause(title_word(0x800757d8),title_word(0x800758b8));
    pending_world=1;
    return 1;
}
// The guest may start the next draw before the UI consumes this camera.
static Rings_world pendingRings_pause;
static void freezeCamera_world(void){
    frozen_world=pending_world;
    cleanFrame_pause=pending_world && pendingClean_pause;
    if(pending_world){
        camera_world=pendingCamera_world;
        if(pendingRings_pause.mask)rings_world=pendingRings_pause;
        else rings_world.mask=0;
    }else rings_world.mask=0;
    pending_world=0;
}
// The UI owns allocation, frame counters and file I/O while the worker is parked.
unsigned telemetry_world[28],padLayer_world;
Rings_world rings_world;
const uint8_t *levelRam_world;
void reset_world(void){
    close_pause();bank_pause^=1;pickup_pause[bank_pause].n=pickup_pause[bank_pause].used=0;pickup_pause[bank_pause].level=title_word(0x8007596c);
    beginShadows_pause(title_word(0x8007596c));
    shadowCount_world=dotCount_pause=ng_world=padLayer_world=0;
    pendingRings_pause=(Rings_world){0};
    snapshot_world(NULL);
    pending_world=0;
}
int portal_world(unsigned slot,unsigned color,unsigned mode,const unsigned *matrix){
    unsigned off=slot-0x80078640u;
    extern unsigned portalLevel_pause;
    if(!loaded_match || loaded_match!=portalLevel_pause || !pending_world || off>=20 || (off&3))return 0;
    unsigned i=off/4,p=title_word(slot);
    if(p-0x80000000u>0x200000-128 || (p&3))return 0;
    unsigned n=title_word(p+4);
    if(n<3 || n>8)return 0;
    pendingRings_pause.mask|=1u<<i;
    if(mode==1)pendingRings_pause.color[i]=color;
    else {
        memcpy(pendingRings_pause.projection,matrix,sizeof pendingRings_pause.projection);
        pendingRings_pause.valid=1;
        pendingRings_pause.sky|=1u<<i;
        if(mode==2){
            pendingRings_pause.fog|=1u<<i;
            pendingRings_pause.fade[i]=title_word(0x8007575c);
            pendingRings_pause.color[i]=title_word(0x800757d4);
        }
    }
    telemetry_world[4]++;
    return 1;
}
void bins_world(void){
    extern unsigned lift_sky(const Camera_motion *,int,int,int);
    groundLift_sky=0;
    if(pending_world && shadowCount_world)
        groundLift_sky=lift_sky(&pendingCamera_world,title_word(0x8007aa20),
                             title_word(0x8007aa24),title_word(0x8007aa28));
    unsigned off=title_word(0x80075820)-0x80000000u;
    snapshot_world(pending_world && !(off&3) && off<=0x200000-16384 ?
                (const uint32_t *)(memory.ram+off):NULL);
    if(pending_world)precision_live.ready=1;
}
unsigned depthStats_world[6];
// The UI publishes a ticket while the worker is parked. Only the worker
// consumes it. No framebuffer or GPU state is accessed on the worker.
extern unsigned savedPauseLevel_pause(void);
extern void enterSavedPause_pause(void);
static unsigned ticket_pause,enteredPause_pause;
static void publishPause_pause(void){
    ticket_pause=savedPauseLevel_pause();
}
int useSavedPause_pause(void){
    unsigned level=ticket_pause;
    ticket_pause=0;
    if(!level || level!=loaded_match || title_word(0x800757d8u)!=2 ||
       !nativeBackdrop_pause())return 0;
    enteredPause_pause=1;
    return 1;
}
#include "../renderer/sequence.inc"
#include "scenes.inc"
static void park_world(void){

    if(enteredPause_pause){enterSavedPause_pause();enteredPause_pause=0;}
    if(ticket_pause && ticket_pause!=savedPauseLevel_pause())ticket_pause=0;
    levelRam_world=memory.ram;
    static unsigned start,lastDisplays,lastMid,lastEnd,lastWorld,lastSky,lastModel,lastZ,lastDraw,lastHalf,count;
    static unsigned state,sub,failedLevel;
    unsigned key_render=currentKey_render(),seen_render=request_render;
    request_render=0;
    if(failure_world && (failedLevel!=key_render || failure_world==-11 ||
         (key_render>=512 && skyList_travel!=title_word(0x80078a44))))failure_world=0;
    if(diagnostics_session && (used_session || cinema_render || (!sweep_launch && title_word(0x800757d8)!=0)))sceneLog_render();
    if(sweep_launch && (!suite_tour.entered || title_word(0x8007596c)!=level_tour(suite_tour.slot)))return;
    if(title_word(0x800757d8u)==2 || !resident_world()){
        // The next regular gameplay sample writes cumulative menu counters.
        start=0;return;
    }
    if(!matchesLoadedScene()){
        if(frozen_world)return; // drain a final page before replacing its level
        enabled_world=0;
        loaded_match=0;
    }
    unsigned now=title_word(0x800757d8);
    unsigned phase=now==12?title_word(0x800777e8):now==8?title_word(0x80077058):now==11?title_word(0x80078d00):0;
    if(!enabled_world && !failure_world && (key_render>=256 ? game_world && seen_render==key_render :
       (now==0 || now==8 || now==11 || now==12))){
        skyList_travel=title_word(0x80078a44);
        skyCount_travel=title_word(0x80078a40);
        skyLevel_travel=title_word(0x8007596c);
        int result=prepareGame_world(memory.ram);
        if(result>0 && key_render>=512)prepared_travel[key_render==524]++;
        if(result>0){loaded_match=key_render;worldPtr_render=title_word(0x800785a8);worldTiles_render=title_word(0x800785c4);enabled_world=1;}
        else {failure_world=result;failedLevel=key_render;}
    }
    if(sweep_launch){
        if(failure_world)suite_tour.error=100-failure_world;
        return;
    }
    if(!diagnostics_session || auto_scene || cinema_render)return;
    if(!start){
        state=now;sub=phase;
        lastDisplays=displays_world;lastMid=motion_stats_motion.midpoints;lastEnd=motion_stats_motion.ends;
        lastWorld=worldSkipped_world;lastSky=skySkipped_world;
        lastModel=modelPackets_world;lastZ=withDepth_world;
        lastDraw=terrainFrames_world;lastHalf=halfFrames_world;
        start=GetTickCount();count=0;
    }
    if(++count<121 && now==state && phase==sub)return;
    unsigned ms=GetTickCount()-start;
    MM_STATISTICS mem={0};mem.Length=sizeof mem;
    MmQueryStatistics(&mem);
    FILE *f=fopen("D:\\Gameplay.csv","a");
    if(f){
        int wrote=fprintf(f,"alpha,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
            enabled_world,ms,motion_stats_motion.midpoints-lastMid,motion_stats_motion.ends-lastEnd,
            worldSkipped_world-lastWorld,skySkipped_world-lastSky,modelPackets_world-lastModel,
            withDepth_world-lastZ,terrainFrames_world-lastDraw,halfFrames_world-lastHalf,
            mem.AvailablePages*4,pb_get_vbl_counter(),failure_world,displays_world-lastDisplays,state,sub,
            depthStats_world[0],depthStats_world[1],depthStats_world[2],depthStats_world[3],
            depthStats_world[4],depthStats_world[5],
            telemetry_world[0],telemetry_world[1],telemetry_world[2],telemetry_world[3],telemetry_world[4],telemetry_world[5],telemetry_world[6],telemetry_world[7],telemetry_world[8],telemetry_world[9],telemetry_world[10],telemetry_world[11],telemetry_world[12],telemetry_world[13],telemetry_world[14],telemetry_world[15],telemetry_world[16],telemetry_world[17],telemetry_world[18],telemetry_world[19],telemetry_world[20],telemetry_world[21],telemetry_world[22],telemetry_world[23],telemetry_world[24],telemetry_world[25],telemetry_world[26],telemetry_world[27]);
        logError_world=fclose(f)!=0 || wrote<0;
        if(!saveModels_pause())logError_world=1;
    }
    else logError_world=1;
    start=0;
}
