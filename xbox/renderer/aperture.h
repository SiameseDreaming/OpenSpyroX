#pragma once
// portal_sky.c builds directed half-planes around the projected ring.
// Retain subpixels and intersect in homogeneous space before dividing by Z.
typedef struct {float x,y,z,c[3];} PortalPoint_pause;
typedef struct {float x,y,z,w;} Plane_pause;
enum { MaxPolygon_pause=32 };
typedef struct {
    PortalPoint_pause ring[MaxPolygon_pause];
    Plane_pause edges[MaxPolygon_pause];
    unsigned n;
    float dx,dy,z0,bounds[4];
} Opening_pause;
static const Plane_pause screen_pause[]={{0,0,1,-Near_terrain},{1,0,0,0},{-1,0,640,0},{0,1,0,0},{0,-1,480,0}};
static PortalPoint_pause projectPortal_pause(float m[5][4],const float *p,unsigned col){
    return (PortalPoint_pause){dot_world(m[0],p)+m[0][3],dot_world(m[1],p)+m[1][3],
        dot_world(m[2],p)+m[2][3],{(col&255)/255.f,((col>>8)&255)/255.f,((col>>16)&255)/255.f}};
}
static unsigned cut_pause(PortalPoint_pause *v,unsigned n,const Plane_pause *planes,unsigned count){
    PortalPoint_pause tmp[MaxPolygon_pause];
    for(unsigned k=0;k<count && n>=3;k++){
        Plane_pause p=planes[k];
        float d[MaxPolygon_pause];unsigned out=0;
        for(unsigned i=0;i<n;i++){
            d[i]=v[i].x*p.x+v[i].y*p.y+v[i].z*p.z+p.w;
            out+=d[i]<0;
        }
        if(!out)continue;
        if(out==n)return 0;
        unsigned used=0;
        for(unsigned i=0,j=n-1;i<n;j=i++){
            if((d[i]<0 && d[j]>0)||(d[j]<0 && d[i]>0)){
                if(used==MaxPolygon_pause)return 0;
                float t=d[j]/(d[j]-d[i]);
                PortalPoint_pause a=v[j],b=v[i],*r=tmp+used++;
                r->x=a.x+t*(b.x-a.x);r->y=a.y+t*(b.y-a.y);r->z=a.z+t*(b.z-a.z);
                for(int c=0;c<3;c++)r->c[c]=a.c[c]+t*(b.c[c]-a.c[c]);
            }
            if(d[i]>=0){
                if(used==MaxPolygon_pause)return 0;
                tmp[used++]=v[i];
            }
        }
        n=used;memcpy(v,tmp,n*sizeof *v);
    }
    return n>=3?n:0;
}
// The rim is quantised to 16-unit terrain cells, the portal is not.
// Put the sky behind one cell along the authored plane normal. Preserve
// the exact projected outline, including when looking from the back.
static void behindRim_pause(Opening_pause *o,const Gate_uncapped *g,const Camera_model *cam){
    float distance=0,cell=0;
    for(unsigned k=0;k<3;k++){
        distance+=(cam->eye[k]-g->p[0][k])*g->normal[k];
        cell+=16.f*__builtin_fabsf(g->normal[k]);
    }
    distance=__builtin_fabsf(distance);
    if(cell==0 || distance<1.f)return;
    // Z-buffer depth is affine in reciprocal distance.
    float scale=distance/(distance+cell);
    o->dx*=scale;o->dy*=scale;
    o->z0+=(16777215.f-o->z0)*(1.f-scale);
}
static int opening_pause(Opening_pause *o,const Gate_uncapped *g,float m[5][4]){
    if(g->n<3 || g->n>8)return 0;
    PortalPoint_pause *a=o->ring;
    for(unsigned i=0;i<g->n;i++)a[i]=projectPortal_pause(m,g->p[i],g->color);
    unsigned n=o->n=cut_pause(a,g->n,screen_pause,5);
    if(!n)return 0;
    float cx=0,cy=0;
    o->bounds[0]=640;o->bounds[2]=480;o->bounds[1]=o->bounds[3]=0;
    for(unsigned i=0;i<n;i++){
        float r=1.f/a[i].z;
        cx+=(a[i].x*=r);cy+=(a[i].y*=r);
        a[i].z=16777215.f*(1.f-Near_terrain*r);
        for(int j=0;j<2;j++){
            float f=j?a[i].y:a[i].x;
            if(f<o->bounds[j*2])o->bounds[j*2]=f;
            if(f>o->bounds[j*2+1])o->bounds[j*2+1]=f;
        }
    }
    // Use the widest triangle to avoid unstable depth at grazing angles.
    float best=.01f;
    for(unsigned i=0,j=n-1;i<n;j=i++){
        float x=a[j].y-a[i].y,y=a[i].x-a[j].x,z=-x*a[i].x-y*a[i].y;
        float sign=x*cx+y*cy+z*n<0?-1.f:1.f;
        o->edges[i]=(Plane_pause){sign*x,sign*y,sign*z,0};
        float u=a[i].x-a[0].x,v=a[i].y-a[0].y,s=a[j].x-a[0].x,t=a[j].y-a[0].y;
        float det=u*t-v*s;
        if(__builtin_fabsf(det)<=best)continue;
        best=__builtin_fabsf(det);
        float h=a[i].z-a[0].z,k=a[j].z-a[0].z;
        o->dx=(h*t-k*v)/det;o->dy=(u*k-s*h)/det;
        o->z0=a[0].z-o->dx*a[0].x-o->dy*a[0].y;
    }
    return best>.01f;
}
