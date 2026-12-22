#include "floor.h"
static Mesh_terrain *cache_terrain;
static Camera_model floorCamera_pause;
unsigned floorStats_pause[3];
static void conform_pause(unsigned id,X_gpu_GpuVertex *v,const X_live_Viewport *view){
    if(!cache_terrain || !view->width || !view->height)return;
    Camera_model *c=&floorCamera_pause;
    if(!c->fx)poseGame_world(c,&camera_world,view->sx,view->sy);
    static unsigned last;
    uint16_t *depth=capturedZ_world[id];
    for(unsigned j=0;j<3;j++){
        float z=4.f*(depth[j]+depth[3]);
        if(z<=Near_terrain || z>32000)continue;
        float x=v[j].position[0]*320.f/c->fx,y=-v[j].position[1]*240.f/c->fy;
        float p[3],dz;
        for(int k=0;k<3;k++)p[k]=c->eye[k]+z*(c->forward[k]+x*c->right[k]+y*c->down[k]);
        if(!terrainHeight_pause(cache_terrain,p,&last,&dz)){floorStats_pause[2]++;continue;}
        float d=z+dz*c->forward[2];
        if(d<Near_terrain+48)continue;
        v[j].position[0]=(x*z+dz*c->right[2])*c->fx/(320*d);
        v[j].position[1]=-(y*z+dz*c->down[2])*c->fy/(240*d);
        // Retain a small separation from the floor at shallow viewing angles.
        depth[j]=(unsigned)((d-32)*.25f);
        v[j].uv[2]=projectDepth_sky(depth[j]);
        floorStats_pause[isShadow_pause(id)]++;
    }
}
