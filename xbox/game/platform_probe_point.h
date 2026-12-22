#pragma once
#include "platform_decode.h"
/* Diagnostic only. Test one interior point against projected triangles.
 * Shared edges do not count. Return barycentric weights for optional UV probes. */
static inline int point_live(const X_capture_Vertex *v,float x,float y,float *w){
    float ax=v[0].position[0]-x,ay=v[0].position[1]-y;
    float bx=v[1].position[0]-x,by=v[1].position[1]-y;
    float cx=v[2].position[0]-x,cy=v[2].position[1]-y;
    float a=ax*by-ay*bx,b=bx*cy-by*cx,c=cx*ay-cy*ax;
    if(!((a>0 && b>0 && c>0) || (a<0 && b<0 && c<0)))return 0;
    if(w){
        float inv=1.f/(a+b+c);
        w[0]=b*inv;w[1]=c*inv;w[2]=a*inv;
    }
    return 1;
}
static inline int covers_live(const X_capture_Vertex *v,float x,float y){
    return point_live(v,x,y,0);
}
