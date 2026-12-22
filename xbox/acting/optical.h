/* Intersect a mesh triangle with a convex patch. Coordinates are either
 * glass pixels or eye texels. Keep depth, colour and UVs at each cut. */
typedef struct {Point_film p; float x,y;} Cut313x;
static Cut313x crossing313x(Cut313x a,Cut313x b,float t){
#define LERP313X(field) (a.field+t*(b.field-a.field))
    Cut313x c={{LERP313X(p.x),LERP313X(p.y),LERP313X(p.z),
        LERP313X(p.r),LERP313X(p.g),LERP313X(p.b),LERP313X(p.u),LERP313X(p.v)},
        LERP313X(x),LERP313X(y)};
#undef LERP313X
    return c;
}
static int clip313x(Cut313x *poly,int planes){
    static const float edge[8][2]={{1,0},{-1,0},{0,1},{0,-1},
        {.7071f,.7071f},{-.7071f,.7071f},{.7071f,-.7071f},{-.7071f,-.7071f}};
    Cut313x scratch[12],*src=poly,*dst=scratch;
    int n=3;
    for(int i=0;i<planes;i++){
        int count=0;
        Cut313x a=src[n-1];
        float u=1-a.x*edge[i][0]-a.y*edge[i][1];
        for(int j=0;j<n;j++){
            Cut313x b=src[j];
            float v=1-b.x*edge[i][0]-b.y*edge[i][1];
            if((u<0)!=(v<0))dst[count++]=crossing313x(a,b,u/(u-v));
            if(v>=0)dst[count++]=b;
            a=b;u=v;
        }
        if(count<3)return 0;
        Cut313x *tmp=src;src=dst;dst=tmp;
        n=count;
    }
    return n; /* Both shapes use even plane counts, so src is poly. */
}
typedef struct {float x,y,r;} Drop313x;
static int droplets313x(Film_film *f,Drop313x *out){
    int n=0;
    for(int i=0;i<3;i++){
        float age=f->time-175.35f-i*.34f;
        if(age<=0 || age>=13)continue;
        float slide=ease_film((age-1)/11);
        float y=87+i*81+slide*(98+21*i);
        float r=(5.6f-i*.7f)*ease_film((f->water-y-10)/38)*ease_film(age*1.7f)
                *ease_film((13-age)/4);
        if(r<.65f)continue;
        float dx=(i==0?90:i==1?-111:62)+3*sinf(i+slide*6);
        out[n++]=(Drop313x){320+dx*f->aspect,y,r};
    }
    return n;
}
static void lens313x(Film_film *f,Point_film *q,Drop313x d){
    Cut313x v[12];
    /* A compressed sample area expands into the curved footprint. */
    for(int j=0;j<3;j++){
        v[j].p=q[j];
        v[j].x=(320*(1+q[j].x)-d.x)*1.42f/(d.r*f->aspect);
        v[j].y=(240*(1-q[j].y)-d.y)*1.14f/d.r;
    }
    int n=clip313x(v,8);
    for(int j=0;j<n;j++){
        Point_film *p=&v[j].p;
        p->x=(d.x-320+v[j].x*d.r*f->aspect)/320;
        p->y=1-(d.y+v[j].y*d.r*1.25f)/240;
        p->z=.093f+.005f*p->z;
        p->g*=1.06f;p->b*=1.12f;
    }
    for(int j=2;j<n;j++)emit_film(f,v[0].p,v[j-1].p,v[j].p);
}
/* Project the two small lamp images onto the eye's own UV surface.
 * Clipping follows the blink and depth rejects hidden fragments. */
static void cornea313x(Film_film *f,Point_film *q,int side,float shut,int id){
    if(shut>=.72f)return;
    for(int lamp=0;lamp<2;lamp++){
        const unsigned char *rgb=lamps313w[id]+(lamp?30:3);
        if(!(rgb[0]|rgb[1]|rgb[2]))continue;
        Cut313x v[12];
        for(int j=0;j<3;j++){
            float x=q[j].u*256-(side?162:94)-(lamp?-1.8f:2.5f);
            float y=q[j].v*256-159+(lamp?1.8f:0);
            v[j]=(Cut313x){q[j],x/(lamp?1.8f:1.25f),(y+x*(lamp?-.17f:.58f))/.44f};
        }
        int n=clip313x(v,4);
        for(int j=0;j<n;j++){
            Point_film *p=&v[j].p;
            float gain=.58f*ease_film((.72f-shut)/.42f)*(1-.52f*v[j].x*v[j].x)/255;
            p->r=gain*rgb[0];p->g=gain*rgb[1];p->b=gain*rgb[2];
            p->u=p->v=.5f/256;
            p->z-=.0003f;
        }
        for(int j=2;j<n;j++)emit_film(f,v[0].p,v[j-1].p,v[j].p);
    }
}
