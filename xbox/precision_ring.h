#pragma once
/* Store ring samples in projection order. The fill and sky may share the
 * same ring even when the game expands the second clipping pass. */
typedef struct {int16_t x,y; uint16_t depth; int8_t fx,fy;} Edge_sync;
typedef struct {unsigned n; Edge_sync point[32]; float q,x,y,a,b;} Ring_sync;
/* For a flat aperture reciprocal depth varies linearly on screen. Fit all
 * points to avoid switching anchors as the silhouette crosses a pixel. */
static void plane_precision(Ring_sync *r){
    r->q=0;
    if(r->n<3)return;
    double x=0,y=0,q=0,xx=0,yy=0,xy=0,xq=0,yq=0;
    for(unsigned i=0;i<r->n;i++){
        Edge_sync *e=r->point+i;
        if(e->depth<171 || e->x<=-1024 || e->x>=1023 || e->y<=-1024 || e->y>=1023)return;
        x+=e->x+e->fx/16.;y+=e->y+e->fy/16.;q+=1./e->depth;
    }
    x/=r->n;y/=r->n;q/=r->n;
    for(unsigned i=0;i<r->n;i++){
        Edge_sync *e=r->point+i;
        double u=e->x+e->fx/16.-x,v=e->y+e->fy/16.-y,d=1./e->depth-q;
        xx+=u*u;yy+=v*v;xy+=u*v;xq+=u*d;yq+=v*d;
    }
    double det=xx*yy-xy*xy;
    if(det<256 || det<.001*xx*yy)return;
    double a=(xq*yy-yq*xy)/det,b=(yq*xx-xq*xy)/det;
    for(unsigned i=0;i<r->n;i++){
        Edge_sync *e=r->point+i;
        double check=(q+a*(e->x+e->fx/16.-x)+b*(e->y+e->fy/16.-y))*e->depth;
        if(check<.95 || check>1.05)return;
    }
    r->q=q;r->x=x;r->y=y;r->a=a;r->b=b;
}
static inline unsigned interior_precision(const Ring_sync *r,unsigned xy,unsigned fallback){
    if(!r->q)return fallback;
    float q=r->q+r->a*((int16_t)xy-r->x)+r->b*((int16_t)(xy>>16)-r->y);
    return q>=1.f/65534 && q<=1.f/171?(unsigned)(.5f+1.f/q):fallback;
}
static inline void ring_point_sync(Ring_sync *r,unsigned i,unsigned xy,unsigned z,unsigned fx,unsigned fy){
    if(!i){r->n=0;r->q=0;}
    if(i!=r->n || i>=32){r->n=0;return;}
    r->point[r->n++]=(Edge_sync){(int16_t)xy,(int16_t)(xy>>16),
        z && z<65535?z:0,(int)(((fx&65535)+2048)>>12)-8,(int)(((fy&65535)+2048)>>12)-8};
}
/* The game expands each axis by sign(point-centre)*2. A point
 * crossing the centre jumps four pixels. Keep the integer clip key
 * and taper only the rendered displacement over eight pixels. */
static inline int expand_precision(int a,int centre,int actual,int frac){
    if(actual==a)return frac;
    int delta=(a-centre)*16+frac;
    int offset=delta>128?32:delta< -128?-32:delta/4;
    return frac+offset-16*(actual-a);
}
/* Match a clipped corner against the closest projected ring edge.
 * Interior sky vertices keep the original mapping. */
static inline unsigned fit_sync(const Ring_sync *r,unsigned xy,uint16_t *depth){
    if(r->n<3)return 0;
    int x=(int16_t)xy,y=(int16_t)(xy>>16);
    float best=4.01f;
    unsigned q=0;
    for(unsigned i=0,j=r->n-1;i<r->n;j=i++){
        const Edge_sync *a=r->point+j,*b=r->point+i;
        if(!a->depth || !b->depth)continue;
        int dx=b->x-a->x,dy=b->y-a->y,u=x-a->x,v=y-a->y;
        int len=dx*dx+dy*dy;
        if(!len || (u>3 && x-b->x>3) || (u< -3 && x-b->x< -3) ||
            (v>3 && y-b->y>3) || (v< -3 && y-b->y< -3))continue;
        float t=(float)(u*dx+v*dy)/len;
        if(t<0)t=0;
        if(t>1)t=1;
        float ex=u-t*dx,ey=v-t*dy,d=ex*ex+ey*ey;
        if(d>=best)continue;
        best=d;
        /* Remove the perpendicular error introduced by integer clipping.
         * Preserve the tangential position of a sky-edge intersection.
         * Five bits per axis store quarters biased by 16. Zero is missing. */
        float sx=(a->fx+t*(b->fx-a->fx))*.25f-4.f*ex;
        float sy=(a->fy+t*(b->fy-a->fy))*.25f-4.f*ey;
        int fx=(int)(16.5f+sx),fy=(int)(16.5f+sy);
        if(fx<1)fx=1;
        if(fx>31)fx=31;
        if(fy<1)fy=1;
        if(fy>31)fy=31;
        q=(unsigned)(fx+(fy<<5));
        *depth=(uint16_t)(.5f+((float)a->depth*b->depth)/(b->depth+t*(a->depth-b->depth)));
    }
    return q;
}
