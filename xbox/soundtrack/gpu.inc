#include "scene.h"
_Static_assert(sizeof(Point_film)==sizeof(X_gpu_GpuVertex),"attribute stride");
static const uint16_t skin_film[256*256]={
#include "../host-build/atlas.inc"
};
unsigned length_film(void){return FRAMES_film;}
void *openFilm_film(void){
    if(!initialized)return NULL;
    Point_film *mem=MmAllocateContiguousMemoryEx(MAX_film*sizeof(Point_film)+sizeof skin_film,0,X_gpu_MAX_PHYS,0,
                                       PAGE_READWRITE|PAGE_WRITECOMBINE);
    if(mem)memcpy(mem+MAX_film,skin_film,sizeof skin_film);
    return mem;
}
void closeFilm_film(void *buffer){
    while(pb_busy()){}
    MmFreeContiguousMemory(buffer);
}
/* The intro uses the same vertex program and bindings as the film. */
static void render_soundtrack(void *buffer,float frame,void *title,int copy){
    while(pb_busy()){}
    unsigned n;
    if(title){
        static const unsigned corner[]={0,1,2,1,2,3};
        Point_film *quad=buffer;
        for(unsigned i=0;i<6;i++){
            unsigned j=corner[i];
            quad[i]=(Point_film){j&1?1.f:-1.f,j&2?-1.f:1.f,.5f,frame,frame,frame,
                              j&1?640.f:0.f,j&2?480.f:0.f};
        }
        n=glassStart313p=6;
    }else n=scene_film(buffer,frame,requested_live);
    __asm__ __volatile__("sfence" ::: "memory");
    pb_reset();
    if(copy)pb_target_extra_buffer(0);else pb_target_back_buffer();
    if(!title)
        pb_erase_depth_stencil_buffer(0,0,pb_back_buffer_width(),pb_back_buffer_height());
    upload_vertex_shader(1);
    if(title){
        linearPause_pause(title,2560,NV097_SET_TEXTURE_FORMAT_COLOR_LU_IMAGE_X8R8G8B8);
        texture_stage(1);set_cutout(0);upload_pixel_shader(2);flush_words_live();
    }else{
        /* Use a private swizzled page. Never overwrite the parked title atlas. */
        uint32_t *saved=texture;
        texture=(uint32_t *)((Point_film *)buffer+MAX_film);
        setupAtlas_world(1);
        texture=saved;
        uint32_t *stage=pb_begin();
        unsigned format=(X_live_FORMAT&~0x0ff0ff00u)|
            (NV097_SET_TEXTURE_FORMAT_COLOR_SZ_A1R5G5B5<<8)|(8u<<20)|(8u<<24);
        stage=pb_push1(stage,NV20_TCL_PRIMITIVE_3D_TX_FORMAT(0),format);
        stage=pb_push1(stage,NV20_TCL_PRIMITIVE_3D_TX_NPOT_PITCH(0),512u<<16);
        stage=pb_push1(stage,NV20_TCL_PRIMITIVE_3D_TX_NPOT_SIZE(0),(256u<<16)|256);
        stage=pb_push1(stage,NV20_TCL_PRIMITIVE_3D_TX_FILTER(0),0x04074000u);
        pb_end(stage);
        texture_stage(1);set_cutout(1);upload_pixel_shader(1);flush_words_live();
    }
    uint32_t *p=pb_begin();
    p=pb_push1(p,NV097_SET_CULL_FACE_ENABLE,0);
    p=pb_push1(p,NV097_SET_BLEND_ENABLE,0);
    p=pb_push1(p,NV097_SET_STENCIL_TEST_ENABLE,0);
    /* pb_target_back_buffer selects W buffering. Our shader has constant W. */
    p=pb_push1(p,NV097_SET_CONTROL0,NV097_SET_CONTROL0_TEXTURE_PERSPECTIVE_ENABLE|
               NV097_SET_CONTROL0_STENCIL_WRITE_ENABLE);
    p=pb_push1(p,NV097_SET_DEPTH_TEST_ENABLE,!title);
    p=pb_push1(p,NV097_SET_DEPTH_MASK,1);
    p=pb_push1(p,NV097_SET_DEPTH_FUNC,NV097_SET_DEPTH_FUNC_V_LEQUAL);
    p=pb_push1(p,NV097_SET_TRANSFORM_CONSTANT_LOAD,96);
    float matrix[4][4];
    memcpy(matrix,viewport,sizeof matrix);
    matrix[2][2]=16777215;matrix[3][2]=0;
    pb_push(p++,NV097_SET_TRANSFORM_CONSTANT,16);
    memcpy(p,matrix,sizeof matrix);p+=16;
    pb_push(p++,NV097_SET_VERTEX_DATA_ARRAY_FORMAT,16);
    for(int i=0;i<16;i++)*p++=NV097_SET_VERTEX_DATA_ARRAY_FORMAT_TYPE_F;
    pb_end(p);
    attrib(0,3,buffer);attrib(3,3,(float*)buffer+3);
    attrib(9,2,(float*)buffer+6);
    /* The cache break writes directly at PUT. Publish all three bindings first. */
    flush_words_live();
    vertex_break_live(0);
    draw_local_window(0,glassStart313p);
    if(glassStart313p<n){
        p=beginDirectSubmission();
        p=pb_push1(p,NV097_SET_BLEND_FUNC_SFACTOR,NV097_SET_BLEND_FUNC_SFACTOR_V_ONE);
        p=pb_push1(p,NV097_SET_BLEND_FUNC_DFACTOR,NV097_SET_BLEND_FUNC_DFACTOR_V_ONE);
        p=pb_push1(p,NV097_SET_BLEND_EQUATION,NV097_SET_BLEND_EQUATION_V_FUNC_ADD);
        p=pb_push1(p,NV097_SET_BLEND_ENABLE,1);
        pb_end(p);
        draw_local_window(glassStart313p,n);
        flush_words_live(); /* Publish the lyric draw before restoring blend state. */
        x_blend_blend(0);
    }
    p=beginDirectSubmission();
    p=pb_push1(p,NV097_SET_DEPTH_TEST_ENABLE,0);
    p=pb_push1(p,NV097_SET_DEPTH_MASK,1);
    p=pb_push1(p,NV097_SET_CONTROL0,0x00110001);
    pb_end(p);
    texture_stage(0);set_cutout(0);flush_words_live();
    bound_window=~0u;
    if(copy){
        while(pb_busy()){}
        pb_target_back_buffer();
    }else while(pb_finished()){}
}

int capture_soundtrack(void *buffer,void *title){
    if(!title || !pb_extra_buffer(0) || title==pb_extra_buffer(0) ||
       pb_back_buffer_width()!=640 || pb_back_buffer_height()!=480 ||
       pb_back_buffer_pitch()!=2560)return 0;
    render_soundtrack(buffer,1.f,title,1);
    return 1;
}
void dim_soundtrack(void *buffer,float intensity){
    render_soundtrack(buffer,intensity,pb_extra_buffer(0),0);
}
void fadeFilm_soundtrack(void *buffer,float frame,float level){
    filmLevel_soundtrack=level;
    render_soundtrack(buffer,frame,NULL,0);
}
void drawFilm_film(void *buffer,float frame){
    fadeFilm_soundtrack(buffer,frame,1);
}
