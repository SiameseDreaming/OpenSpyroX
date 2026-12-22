/* One parked shadow origin per native page. Keep the same pairing and
 * camera cuts as the terrain. Never take motion from the hero's body. */
static struct {
    int previous[3];
    float shift[3];
    unsigned level, paired;
    Camera_model half;
    X_gpu_GpuVertex triangle[3];
    unsigned valid;
} hero_campaign;
static void beginHero_campaign(void){
    hero_campaign.valid=hero_campaign.paired=0;
    if(!frozen_world || !levelRam_world || cleanFrame_pause || mid_motion.previous.state){
        hero_campaign.level=0;
        return;
    }
    int now[3];
    memcpy(now,levelRam_world+0x7aa20,sizeof now); /* g_anSpyroShadowPos */
    hero_campaign.paired=mid_motion.build && prior_world.level==camera_world.level &&
                   camera_world.level && hero_campaign.level==camera_world.level;
    for(unsigned k=0;k<3;k++){
        float d=(float)hero_campaign.previous[k]-(float)now[k];
        if(__builtin_fabsf(d)>1024.f)hero_campaign.paired=0;
        hero_campaign.shift[k]=d*.5f;
        hero_campaign.previous[k]=now[k];
    }
    hero_campaign.level=camera_world.level;
}
/* Reconstruct the original unbiased footprint before conform_pause replaces
 * endpoint depth. Sample the ground again at the interpolated footprint. */
static void prepareHero_campaign(unsigned id,const X_gpu_GpuVertex *v,const X_live_Viewport *view){
    hero_campaign.valid=0;
    if(!hero_campaign.paired || !cache_terrain || !view->width || !view->height)return;
    Camera_model *end=&floorCamera_pause,*half=&hero_campaign.half;
    if(!end->fx){
        poseGame_world(end,&camera_world,view->sx,view->sy);
    }
    poseGame_world(half,&prior_world,view->sx,view->sy);
    for(unsigned k=0;k<3;k++){
        half->eye[k]=(half->eye[k]+end->eye[k])*.5f;
        half->right[k]=(half->right[k]+end->right[k])*.5f;
        half->down[k]=(half->down[k]+end->down[k])*.5f;
        half->forward[k]=(half->forward[k]+end->forward[k])*.5f;
    }
    static unsigned last;
    const uint16_t *depth=capturedZ_world[id];
    for(unsigned j=0;j<3;j++){
        float z=4.f*(depth[j]+depth[3]);
        if(z<=Near_terrain || z>32000)return;
        float x=v[j].position[0]*320.f/end->fx,y=-v[j].position[1]*240.f/end->fy;
        float p[3],dz;
        for(unsigned k=0;k<3;k++)
            p[k]=end->eye[k]+z*(end->forward[k]+x*end->right[k]+y*end->down[k])+hero_campaign.shift[k];
        unsigned bias=depth[3];
        if(terrainHeight_pause(cache_terrain,p,&last,&dz)){
            p[2]+=dz;
            bias=8; /* same 32 world units as conform_pause */
        }
        float u=0,w=0,d=0;
        for(unsigned k=0;k<3;k++){
            float a=p[k]-half->eye[k];
            u+=a*half->right[k];w+=a*half->down[k];d+=a*half->forward[k];
        }
        if(d<=Near_terrain+4.f*(bias+2))return;
        X_gpu_GpuVertex *out=hero_campaign.triangle+j;
        *out=v[j];
        out->position[0]=u*half->fx/(320.f*d);
        out->position[1]=-w*half->fy/(240.f*d);
        out->uv[2]=projectDepth_sky((unsigned)(d*.25f)-bias);
    }
    hero_campaign.valid=1;
}
static unsigned applyHero_campaign(X_gpu_GpuVertex *v){
    unsigned crossing=0;
    if(hero_campaign.valid)for(unsigned j=0;j<3;j++){
        v[j]=hero_campaign.triangle[j];
        crossing|=outcode_live(v[j].position[0],v[j].position[1]);
    }
    return crossing;
}
