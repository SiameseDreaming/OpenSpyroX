#pragma once
#include <stdint.h>
enum { FIRE_precision=1, SPARX_precision=2, SHADOW_precision=4 };
typedef struct {float x,y,z,invRadius2,r,g,b;} Light_precision;
typedef struct {
    Light_precision lamp[2];
    unsigned mask,lit[2],shadows;
} Lighting_precision;
/* Transform once per source using the same (-Y,-Z,X) camera convention
 * and four-world-unit depth as the interpolated terrain. */
static inline void source_precision(Lighting_precision *s,unsigned index,const int16_t rot[9],
        const int32_t eye[3],const int32_t pos[3],unsigned health){
    float a=(float)eye[1]-pos[1],b=(float)eye[2]-pos[2],c=(float)pos[0]-eye[0];
    float xyz[3];
    for(unsigned i=0;i<3;i++)
        xyz[i]=(rot[3*i]*a+rot[3*i+1]*b+rot[3*i+2]*c)*(1.f/16384.f);
    float radius=index?464.f:752.f;
    if(xyz[2]<-radius || xyz[2]>65534.f+radius)return;
    static const float tint[][3]={{.42f,.145f,.028f},{.035f,.20f,.066f},
                                   {.046f,.11f,.25f},{.24f,.167f,.038f}};
    if(index && (!health || health>3))return;
    const float *rgb=tint[index?health:0];
    s->lamp[index]=(Light_precision){xyz[0],xyz[1],xyz[2],1.f/(radius*radius),rgb[0],rgb[1],rgb[2]};
    s->mask|=1u<<index;
}
/* Only opaque terrain. Screen positions are in the game's original
 * viewport, before widescreen padding. Never guess a missing depth. */
static inline void light_precision(Lighting_precision *s,unsigned xy,unsigned z,float *color){
    if(!z || z>=65535)return;
    float x=((int16_t)xy-256)*(z*(1.f/341.f));
    float y=((int16_t)(xy>>16)-120)*(z*(1.6f/341.f));
    for(unsigned i=0;i<2;i++)if(s->mask&(1u<<i)){
        const Light_precision *l=s->lamp+i;
        float dz=z-l->z;
        if(dz*dz*l->invRadius2>=1.f)continue;
        float dx=x-l->x,dy=y-l->y;
        float w=1.f-(dx*dx+dy*dy+dz*dz)*l->invRadius2;
        if(w<=0)continue;
        w*=w;
        color[0]+=(1.f-color[0])*w*l->r;
        color[1]+=(1.f-color[1])*w*l->g;
        color[2]+=(1.f-color[2])*w*l->b;
        ++s->lit[i];
    }
}
/* Shadow triangles share a centre, fading to black at the rim under
 * subtractive blending. Broaden the fade without changing the OT. */
static inline unsigned rim_precision(unsigned centre,unsigned edge,unsigned spread){
    int x=(int16_t)edge,y=(int16_t)(edge>>16);
    int dx=x-(int16_t)centre,dy=y-(int16_t)(centre>>16);
    if(dx>128 || dx< -128 || dy>128 || dy< -128)return edge;
    x+=(dx*(int)spread+(dx<0?-128:128))/256;
    y+=(dy*(int)spread+(dy<0?-128:128))/256;
    return (uint16_t)x|((unsigned)(uint16_t)y<<16);
}
