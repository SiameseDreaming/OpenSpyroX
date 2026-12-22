// Called after viewport, opcode, layer, corner and depth validation.
// Use a single local vertex for the two write-only NV2A destinations.
unsigned dualTriangles_dual;
static int dual_dual(const uint32_t *r,X_gpu_GpuVertex *dst,const X_live_Viewport *view,
                   const float *colors,int ox,int oy,unsigned layer){
    unsigned id=r[0];
    if(menu_pad(mid_motion.previous.state) || gemFace_sample[id])return 0;
    const uint16_t *delta=precision_live.packet_z[id],*z=capturedZ_world[id];
    if(layer!=PLAYER_live && (delta[0]==0x8080 || delta[1]==0x8080 || delta[2]==0x8080))return 0;
    unsigned first=mid_motion.vertices,page=target_dual;
    X_gpu_GpuVertex *half=vertex_pages[page]+MID_V_motion+first;
    unsigned l=layer-PRIMARY_live;
    precision_live.submitted[l]+=3;
    precision_live.resolved[l]+=3;
    actorStats_launch[2*(layer==PLAYER_live)]++;
    for(unsigned j=0;j<3;j++){
        Projected_measure pos=positions_measure[faces_measure[id][j]];
        precision_live.moved[l]+=!!((pos.x|pos.y)&255);
        unsigned rgb=r[5]==0x20?r[20]:r[20+2*j];
        X_gpu_GpuVertex v={{(pos.x+ox*256)*(view->sx/256.f)*(2.f/640.f)-1.f,
            1.f-(pos.y+oy*256)*(view->sy/256.f)*(2.f/480.f)},
            {colors[rgb&255],colors[(rgb>>8)&255],colors[(rgb>>16)&255]},
            {0,0,projectDepth_sky(z[j])}};
        dst[j]=v;
        float dx,dy;
        unsigned packed=precision_live.captured[id][j];
        if(layer==PLAYER_live?model_shift_motion(delta[j],&dx,&dy):
           (filmShift_render(id,j,&dx,&dy) || actor_offset_input(delta[j],packed,&dx,&dy))){
            if(layer!=PLAYER_live)motion_stats_motion.wide_actor+=!!(packed&0xc00u);
            v.position[0]+=dx*(view->sx*(2.f/640.f));
            v.position[1]-=dy*(view->sy*(2.f/480.f));
            mid_motion.moved[layer]++;
        }
        half[j]=v;
    }
    mid_motion.vertices+=3;
    X_gpu_Run *run=runs[page]+MID_R_motion+mid_motion.count;
    if(first!=midHudVertex_pause[page] && mid_motion.count && !run[-1].blend &&
       !run[-1].textured && run[-1].end==first)run[-1].end+=3;
    else {*run=(X_gpu_Run){first,first+3,0,0};mid_motion.count++;}
    dualTriangles_dual++;
    return 1;
}
