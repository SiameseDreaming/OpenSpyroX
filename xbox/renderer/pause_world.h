#pragma once
// Keep the submitted view independent of the two staging pages. Menu-only
// batches may invalidate interpolation history before the clean pass arrives.
static struct {
    unsigned level;
    Camera_model camera;
    Surface_world surface;
} presented_pause;
unsigned pauseReplay_pause;
static void rememberWorld_pause(unsigned level,const Camera_model *camera,const Surface_world *surface){
    presented_pause.level=level;
    presented_pause.camera=*camera;
    presented_pause.surface=*surface;
}
static const Camera_model *pauseWorld_pause(unsigned level,const Camera_model *camera,const Surface_world **surface){
    pauseReplay_pause=0;
    if(!level || presented_pause.level!=level)return camera;
    const Camera_model *last=&presented_pause.camera;
    // Compare the actual quantized world view. A moving camera needs its
    // current projection so the freshly emitted actors remain aligned.
    if(memcmp(camera->eye,last->eye,sizeof last->eye) ||
       memcmp(camera->right,last->right,sizeof last->right) ||
       memcmp(camera->down,last->down,sizeof last->down) ||
       memcmp(camera->forward,last->forward,sizeof last->forward))return camera;
    pauseReplay_pause=1;
    *surface=&presented_pause.surface;
    return last;
}
