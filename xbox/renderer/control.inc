extern int prepare_terrain(const uint8_t *);
extern void terrain_terrain(const float *,float,float,float,float);
static int request_camera,active_camera,frames_camera;
static float eye_camera[3],yaw_camera=1.570796f,pitch_camera=-.19f;

static float axis_camera(SDL_GameController *pad,SDL_GameControllerAxis a){
    int v=pad?SDL_GameControllerGetAxis(pad,a):0;
    return v>6000||v< -6000?v/32768.f:0.f;
}
extern unsigned showSky_layer,skyColor_camera,drawn_camera,chunks_camera,linear_camera,cull_camera;
#include "poses.h"
extern unsigned terrainGroups_model,fog_model;
extern int activeZone_mesh;
extern unsigned zones_mesh,removed_mesh,near_mesh,runs_mesh,reverse_mesh;
enum { Idle_mesh, Preview_mesh, Warm_mesh, Measure_mesh, Compare_mesh };
static unsigned state_mesh,slot_mesh,frames_mesh,submitted_mesh,started_mesh,elapsed_mesh,free_mesh;
static unsigned fps_mesh,mean_mesh,changed_mesh,rows_mesh,failed_mesh;
static float savedEye_mesh[3],savedYaw_mesh,savedPitch_mesh;
static unsigned savedZones_mesh;
static unsigned samples_mesh[80*60];
static unsigned compare_mesh(int compare){
    const volatile uint32_t *pixels=(const volatile uint32_t*)pb_back_buffer();
    unsigned pitch=pb_back_buffer_pitch()/4,n=0,changed=0;
    for(unsigned y=4;y<480;y+=8)for(unsigned x=4;x<640;x+=8){
        unsigned rgb=pixels[y*pitch+x]&0xffffff;
        if(compare)changed+=samples_mesh[n]!=rgb;
        else samples_mesh[n]=rgb;
        n++;
    }
    return changed;
}
static void log_mesh(void){
    FILE *f=fopen("D:\\Viewer.csv","a");
    if(!f){failed_mesh++;return;}
    int ok=fprintf(f,"alpha,%u,%u,%d,%d,%d,%d,%d,%u,%u,%u,%d,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u\n",
        slot_mesh/2,zones_mesh,(int)eye_camera[0],(int)eye_camera[1],(int)eye_camera[2],
        poses_mesh[slot_mesh/2][3],poses_mesh[slot_mesh/2][4],linear_camera,cull_camera,showSky_layer,
        activeZone_mesh,chunks_camera,removed_mesh,near_mesh,drawn_camera,runs_mesh,elapsed_mesh,
        fps_mesh,mean_mesh,free_mesh,changed_mesh,terrainGroups_model,fog_model)>0;
    if(fclose(f)||!ok)failed_mesh++;
    else rows_mesh++;
}
static void pose_mesh(void){
    const int *p=poses_mesh[slot_mesh/2];
    for(unsigned i=0;i<3;i++)eye_camera[i]=p[i];
    yaw_camera=p[3]*.001f;pitch_camera=p[4]*.001f;
    zones_mesh=slot_mesh%2;
    state_mesh=Preview_mesh;
}
static void frame_camera(SDL_GameController *pad){
    static unsigned old;
    unsigned buttons=pad?(SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_Y) |
        SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_B)*2 |
        SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_A)*4 |
        SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_DPAD_UP)*8 |
        SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_DPAD_DOWN)*16 |
        SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_DPAD_RIGHT)*32):0;
    unsigned edge=buttons&~old;
    old=buttons;
    // Each entry follows a GPU idle observation in main. Only the 120
    // offscreen frames count. Preview, warmup, readback and CSV are excluded.
    if(state_mesh==Measure_mesh && frames_mesh==120){
        elapsed_mesh=GetTickCount()-started_mesh;
        fps_mesh=elapsed_mesh?1200000u/elapsed_mesh:0;
        mean_mesh=submitted_mesh/120;
        compare_mesh(0);
        reverse_mesh=1;
        state_mesh=Compare_mesh;
    }else if(state_mesh==Compare_mesh){
        changed_mesh=compare_mesh(1);
        reverse_mesh=0;
        log_mesh();
        if(++slot_mesh<2*PoseCount_mesh)pose_mesh();
        else {
            memcpy(eye_camera,savedEye_mesh,sizeof eye_camera);
            yaw_camera=savedYaw_mesh;pitch_camera=savedPitch_mesh;zones_mesh=savedZones_mesh;
            state_mesh=Idle_mesh;
        }
    }else if(state_mesh==Idle_mesh && active_camera>0){
        if(edge&32)fog_model^=1;
        if(edge&8)showSky_layer^=1;
        if(edge&16)zones_mesh^=1;
        if(edge&2)cull_camera^=1;
        if(edge&4)linear_camera^=1;
        if(edge&1){
            memcpy(savedEye_mesh,eye_camera,sizeof eye_camera);
            savedYaw_mesh=yaw_camera;savedPitch_mesh=pitch_camera;savedZones_mesh=zones_mesh;
            slot_mesh=rows_mesh=failed_mesh=0;
            pose_mesh();
        }
    }
    float c=SDL_cosf(yaw_camera),s=SDL_sinf(yaw_camera);
    if(state_mesh==Idle_mesh){
        float forward=-axis_camera(pad,SDL_CONTROLLER_AXIS_LEFTY)*150;
        float side=axis_camera(pad,SDL_CONTROLLER_AXIS_LEFTX)*150;
        yaw_camera-=axis_camera(pad,SDL_CONTROLLER_AXIS_RIGHTX)*.035f;
        pitch_camera-=axis_camera(pad,SDL_CONTROLLER_AXIS_RIGHTY)*.025f;
        if(pitch_camera>1.49f)pitch_camera=1.49f;
        if(pitch_camera< -1.49f)pitch_camera=-1.49f;
        c=SDL_cosf(yaw_camera);s=SDL_sinf(yaw_camera);
        eye_camera[0]+=forward*c+side*s;
        eye_camera[1]+=forward*s-side*c;
        eye_camera[2]+=120*(axis_camera(pad,SDL_CONTROLLER_AXIS_TRIGGERRIGHT)-axis_camera(pad,SDL_CONTROLLER_AXIS_TRIGGERLEFT));
    }
    if(state_mesh==Idle_mesh||state_mesh==Preview_mesh){
        MM_STATISTICS mem={0};
        mem.Length=sizeof mem;
        if(!MmQueryStatistics(&mem))free_mesh=mem.AvailablePages*4;
    }
    if(state_mesh==Measure_mesh && !frames_mesh)started_mesh=GetTickCount();
    uint64_t begin=xbox_timing_read_tsc();
    pb_reset();pb_target_back_buffer();
    pb_fill(0,0,640,480,active_camera>0 && showSky_layer?skyColor_camera:0xff101624);
    pb_erase_depth_stencil_buffer(0,0,640,480);
    if(active_camera>0)terrain_terrain(eye_camera,c,s,SDL_cosf(pitch_camera),SDL_sinf(pitch_camera));
    if(state_mesh==Warm_mesh){
        frames_mesh=submitted_mesh=0;

        state_mesh=Measure_mesh;
        return;
    }
    if(state_mesh==Measure_mesh){
        submitted_mesh+=(uint32_t)(xbox_timing_read_tsc()-begin)/733;
        frames_mesh++;
        return;
    }
    if(state_mesh==Compare_mesh)return;
    if(active_camera<0||!pad||!SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_X)){
        pb_erase_text_screen();
        if(active_camera<0)pb_print("\n\n    NATIVE LOAD ERROR %d\n",active_camera);
        else {
            pb_print("\n\n    ALPHA NATIVE ARTISANS   %u KB FREE\n",free_mesh);
            pb_print("    %u CHUNKS   %u TERRAIN TRIS SUBMITTED\n",chunks_camera,drawn_camera);
            pb_print("    A FILTER %s   B CULL %s\n",linear_camera?"LINEAR":"POINT",cull_camera?"ON":"OFF");
            pb_print("    UP SKY %s   DOWN ZONE %d %s\n",showSky_layer?"ON":"OFF",activeZone_mesh,zones_mesh?"ON":"OFF");
            pb_print("    RIGHT FOG %s   %u DRAW GROUPS\n",fog_model?"ON":"OFF",terrainGroups_model);
            if(state_mesh==Preview_mesh)pb_print("    AUTO %u / %u   CSV %u\n",slot_mesh+1,2*PoseCount_mesh,rows_mesh);
            else pb_print("    Y AUTO 16 VIEWS   HOLD X HIDE TEXT\n");
            if(rows_mesh||failed_mesh)pb_print("    LAST %u.%u FPS  %u US  SAVED %u ERR %u\n",fps_mesh/10,fps_mesh%10,mean_mesh,rows_mesh,failed_mesh);
        }
        pb_print("    START + BACK REBOOT\n");
        pb_draw_text_screen();
    }
    while(pb_finished()){}
    if(state_mesh==Preview_mesh)state_mesh=Warm_mesh;
}
