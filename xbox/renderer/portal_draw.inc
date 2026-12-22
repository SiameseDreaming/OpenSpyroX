#ifndef alloc_profile
#define alloc_profile malloc
#endif
// Immutable direction/color arrays. The per-frame pages contain only rings
// and the three columns of the destination rotation.
static Sky_uncapped skies_uncapped[5];
unsigned spinHits_profile[2],hash_render[5],badMesh_render,fogDraws_render,unsafe_render;
static void validate_render(unsigned id,const Sky_uncapped *a){
    hash_render[id]=fingerprint_render(a);
    for(unsigned k=0;k<a->n;k+=3){
        const SkyVertex_uncapped *v=a->v+a->idx[k];
        for(unsigned j=0;j<3;j++){
            const SkyVertex_uncapped *w=a->v+a->idx[k+(j+1)%3];
            float d[3];
            for(int i=0;i<3;i++)d[i]=w->p[i]-v->p[i];
            float rr=dot_world(w->p,w->p);
            if(rr<64000.f*64000.f || rr>67000.f*67000.f || dot_world(d,d)>40000.f*40000.f)
                badMesh_render|=1u<<id;
            v=w;
        }
    }
}
unsigned cacheBytes_uncapped,maskCount_uncapped,skyClips_uncapped,skyDraws_uncapped;
unsigned portalLevel_pause;
static int loadSkies_uncapped(const uint8_t *ram){
    unsigned count=*span_terrain(ram,0x800758bc,1);
    if(!count || count>5)return 0;
    for(unsigned i=0;i<count;i++){
        Sky_uncapped *s=skies_uncapped+i;
        if(!decode_uncapped(s,ram,i))goto fail;
        unsigned bytes=s->unique*sizeof *s->v+s->n*sizeof *s->idx;
        s->v=alloc_profile(bytes);
        if(s->v)s->idx=(uint16_t*)(s->v+s->unique);
        if(!s->v || !decode_uncapped(s,ram,i))goto fail;
        validate_render(i,s);
        cacheBytes_uncapped+=(bytes+4095)&~4095u;
    }
    __asm__ volatile("sfence":::"memory");
    return 1;
fail:
    for(unsigned i=0;i<5;i++){
        if(skies_uncapped[i].v)free(skies_uncapped[i].v);
        skies_uncapped[i]=(Sky_uncapped){0};
    }
    cacheBytes_uncapped=0;
    return 0;
}
static void constants_uncapped(float m[5][4]){
    float c[6][4]={0};
    for(int row=0;row<4;row++)for(int k=0;k<4;k++)c[row][k]=m[row][k]/4096.f;
    c[4][3]=1;c[5][0]=1;
    uint32_t *p=beginDirectSubmission();
    p=pb_push1(p,NV097_SET_TRANSFORM_CONSTANT_LOAD,96);
    pb_push(p++,NV097_SET_TRANSFORM_CONSTANT,24);
    memcpy(p,c,sizeof c);p+=24;
    pb_end(p);
}
static void submitScratch_uncapped(void){
    if(!extra_camera)return;
    __asm__ volatile("sfence":::"memory");
    bind_terrain(base_camera);
    queue_model(0,extra_camera);drain_model();flush_words_live();
    base_camera+=extra_camera;extra_camera=0;
}
#include "aperture.h"
// The NV2A receives screen-space triangles. Their depth follows the opening
// plane, not the destination sky radius. No stencil or portal-specific offsets.
static int polygon_pause(const Opening_pause *o,PortalPoint_pause *p,unsigned n,int sky){
    if(n<3)return 1;
    Vertex_terrain v[MaxPolygon_pause];
    for(unsigned i=0;i<n;i++){
        float r=sky?1.f/p[i].z:1.f,x=p[i].x*r,y=p[i].y*r;
        float depth=o->dx*x+o->dy*y+o->z0;
        if(depth<0)depth=0;
        if(depth>16777215.f)depth=16777215.f;
        v[i]=(Vertex_terrain){{x,y,depth,p[i].c[0],p[i].c[1],p[i].c[2],0,0}};
    }
    unsigned count=3*(n-2);
    if(base_camera+extra_camera+count>capacity_world)submitScratch_uncapped();
    if(!room_sky(count))return 0;
    Vertex_terrain *dst=(Vertex_terrain*)(nativeV_world+base_camera+extra_camera);
    for(unsigned i=2;i<n;i++){
        *dst++=v[0];*dst++=v[i-1];*dst++=v[i];
    }
    extra_camera+=count;
    return 1;
}
static void portals_uncapped(const Camera_model *cam,const Surface_world *s){
    if(!s || blocked_sky)return;
    float world[5][4],sky[5][4];
    projection_model(cam,0,world);skyMatrix_uncapped(sky,s,cam);
    base_camera+=extra_camera;extra_camera=0;
    int started=0;
    for(unsigned id=0;id<5;id++){
        const Gate_uncapped *g=s->gate+id;
        Opening_pause o;
        if(!opening_pause(&o,g,world))continue;
        behindRim_pause(&o,g,cam);
        if(!started){
            texture_stage(0);upload_pixel_shader(0);flush_words_live();
            uint32_t *p=beginDirectSubmission();
            p=pb_push1(p,NV097_SET_DEPTH_TEST_ENABLE,1);
            p=pb_push1(p,NV097_SET_DEPTH_FUNC,NV097_SET_DEPTH_FUNC_V_LEQUAL);
            p=pb_push1(p,NV097_SET_DEPTH_MASK,1);
            pb_end(p);
            float screen[5][4]={{1,0,0,0},{0,1,0,0},{0,0,0,1},{0,0,1,0}};
            constants_uncapped(screen);started=1;
        }
        const Sky_uncapped *a=skies_uncapped+id;
        int textured=g->sky && a->v && a->addr==g->sky;
        if(g->sky && !textured){telemetry_world[8]++;telemetry_world[12]++;}
        // Background colour fills gaps between sky sectors. Only the final
        // geometry writes depth, avoiding two coincident depth surfaces.
        if(textured)pb_end(pb_push1(beginDirectSubmission(),NV097_SET_DEPTH_MASK,0));
        int ok=polygon_pause(&o,o.ring,o.n,0);
        submitScratch_uncapped();
        if(textured)pb_end(pb_push1(beginDirectSubmission(),NV097_SET_DEPTH_MASK,1));
        if(!ok)goto overflow;
        maskCount_uncapped++;
        if(!textured)continue;
        // Indices are local to this destination. Share transformed colours
        // and silhouette classifications only within this camera draw.
        static PortalPoint_pause points[128];
        uint16_t keys[128]={0};
        static unsigned codes[128];
        unsigned total=0;
        if(g->fade)fogDraws_render++;
        for(unsigned b=0;b<a->blocks;b++){
            const Block_uncapped *block=a->block+b;
            if(!classify_uncapped(block,sky,o.bounds))continue;
            for(unsigned j=block->first;j<block->first+block->n;j+=3){
                PortalPoint_pause tri[MaxPolygon_pause];
                unsigned shared=~0u,any=0;
                for(unsigned k=0;k<3;k++){
                    unsigned key=a->idx[j+k],slot=key&127;
                    if(keys[slot]!=key+1){
                        const SkyVertex_uncapped *v=a->v+key;
                        unsigned rgb=g->fade?fog_render(v->rgb,g->color,g->fade):v->rgb;
                        PortalPoint_pause pt=projectPortal_pause(sky,v->p,rgb);
                        unsigned mask=pt.z<Near_terrain;
                        for(unsigned edge=0;edge<o.n;edge++){
                            Plane_pause h=o.edges[edge];
                            if(pt.x*h.x+pt.y*h.y+pt.z*h.z<0)mask|=2u<<edge;
                        }
                        keys[slot]=key+1;points[slot]=pt;codes[slot]=mask;
                    }
                    tri[k]=points[slot];shared&=codes[slot];any|=codes[slot];
                }
                if(shared)continue;
                unsigned n=(any&1)?cut_pause(tri,3,screen_pause,1):3;
                if(n && any)n=cut_pause(tri,n,o.edges,o.n);
                if(!n)continue;
                if(n!=3)skyClips_uncapped++;
                if(!polygon_pause(&o,tri,n,1))goto overflow;
                total+=3*(n-2);
            }
        }
        submitScratch_uncapped();
        // With terrain still to come, cover sky-sector gaps in depth too.
        // Do this after the sky to avoid a coplanar sky/backing comparison.
        if(portalFirst_pause){
            pb_end(pb_push1(beginDirectSubmission(),NV097_SET_COLOR_MASK,0));
            ok=polygon_pause(&o,o.ring,o.n,0);
            submitScratch_uncapped();
            pb_end(pb_push1(beginDirectSubmission(),NV097_SET_COLOR_MASK,0x00010101u));
            if(!ok)goto overflow;
        }
        if(total>telemetry_world[17])telemetry_world[17]=total;
        telemetry_world[5]+=total/3;skyDraws_uncapped++;
    }
    return;
overflow:
    telemetry_world[8]++;telemetry_world[15]++;
}
