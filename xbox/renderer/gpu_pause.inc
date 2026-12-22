// Called at the pre-HUD boundary with the actor vertex program and viewport
// still bound. Keep the source and destination distinct until the draw ends.
static X_gpu_GpuVertex *pauseQuad_pause;
unsigned referencePause_pause;
static void linearPause_pause(const void *pixels,unsigned pitch,unsigned format){
    uint32_t *p=beginDirectSubmission();
    p=pb_push2(p,NV20_TCL_PRIMITIVE_3D_TX_OFFSET(0),
        (uint32_t)(uintptr_t)pixels&0x03ffffffu,0x0001002au|(format<<8));
    p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_NPOT_PITCH(0),pitch<<16);
    p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_NPOT_SIZE(0),(640u<<16)|480u);
    p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_WRAP(0),0x00030303u);
    p=pb_push1(p,NV20_TCL_PRIMITIVE_3D_TX_FILTER(0),0x01014000u);
    pb_end(p);
}
static int gpuPause_pause(void){
    if(referencePause_pause || pb_back_buffer_width()!=640 ||
       pb_back_buffer_height()!=480 || pb_back_buffer_pitch()!=2560)return 0;
    DWORD *src=pb_back_buffer(),*dst=pb_extra_buffer(0);
    if(!src || !dst || src==dst)return 0;
    if(!pauseQuad_pause){
        pauseQuad_pause=MmAllocateContiguousMemoryEx(6*sizeof(*pauseQuad_pause),0,X_gpu_MAX_PHYS,0,
                                                   PAGE_READWRITE|PAGE_WRITECOMBINE);
        if(!pauseQuad_pause)return 0;
        static const unsigned corner[]={0,1,2,1,2,3};
        for(unsigned i=0;i<6;i++){
            unsigned j=corner[i];
            pauseQuad_pause[i]=(X_gpu_GpuVertex){{j&1?1.f:-1.f,j&2?-1.f:1.f},
                {.5f,.375f,.125f},{j&1?640.f:0.f,j&2?480.f:0.f,0.f}};
        }
        __asm__ volatile("sfence":::"memory");
    }
    flush_words_live();
    pb_target_extra_buffer(0);
    uint32_t *p=beginDirectSubmission();
    p=pb_push1(p,NV097_SET_CONTROL0,0x00100001);
    p=pb_push1(p,NV097_SET_DEPTH_TEST_ENABLE,0);
    p=pb_push1(p,NV097_SET_DEPTH_MASK,0);
    p=pb_push1(p,NV097_SET_STENCIL_TEST_ENABLE,0);
    p=pb_push1(p,NV097_SET_BLEND_ENABLE,0);
    pb_end(p);
    linearPause_pause(src,2560,NV097_SET_TEXTURE_FORMAT_COLOR_LU_IMAGE_X8R8G8B8);
    texture_stage(1);set_cutout(0);upload_pixel_shader(2);
    // Dot texture RGB with the game's luminance weights in diffuse RGB.
    // The menu's existing strip modulation supplies the green tint later.
    p=beginDirectSubmission();
    p=pb_push1(p,NV097_SET_COMBINER_COLOR_ICW,
        MASK(NV097_SET_COMBINER_COLOR_ICW_A_SOURCE,8)|
        MASK(NV097_SET_COMBINER_COLOR_ICW_B_SOURCE,4));
    p=pb_push1(p,NV097_SET_COMBINER_COLOR_OCW,
        MASK(NV097_SET_COMBINER_COLOR_OCW_AB_DST,4)|NV097_SET_COMBINER_COLOR_OCW_AB_DOT_ENABLE);
    pb_end(p);
    X_gpu_GpuVertex *saved=active_vertices;
    active_vertices=pauseQuad_pause;
    bound_window=~0u;
    select_window(0);
    draw_local_window(0,6);
    flush_words_live();
    pb_target_back_buffer();
    p=beginDirectSubmission();
    p=pb_push1(p,NV097_SET_CONTROL0,0x00100001);
    p=pb_push1(p,NV097_SET_DEPTH_TEST_ENABLE,1);
    p=pb_push1(p,NV097_SET_DEPTH_MASK,0);
    p=pb_push1(p,NV097_SET_STENCIL_TEST_ENABLE,0);
    pb_end(p);
    active_vertices=saved;
    bound_window=~0u;
    select_window(0);
    setup_texture_live();
    texture_stage(0);upload_pixel_shader(0);
    flush_words_live();
    readyGray_pause=2;
    pauses_pause[0]++;
    return 1;
}
