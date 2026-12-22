/* Use the playback clock for every effect so seeking and replay are deterministic. */
static float strain_film(float t){
    return (.18f+.82f*ease_film((t-129)/44))*ease_film((t-119)/6)*(1-ease_film((t-174)/2));
}
static Point_film refract_film(Film_film *f,Point_film q){
    /* A convex front pane magnifies the centre. Apply the same mapping
     * to every shared corner, independently of the water level. */
    float x=q.x/f->aspect;
    float lens=.089f-.125f*x*x-.055f*q.y*q.y;
    q.x*=1+lens;
    q.y*=1+.36f*lens*(1-ease_film((fabsf(q.y)-.45f)/.26f));
    float depth=240*(1-q.y)-f->water;
    if(depth<=0)return q;
    float w=ease_film(depth/26),t=f->time;
    float a=sinf(q.y*13+2*t+q.x*4),b=sinf(q.x*18-q.y*8-1.45f*t);
    /* Leave the clipped seam still. Use identical displacement on shared corners. */
    q.x+=w*f->aspect*(4.1f*a+1.6f*b)/320;
    q.y+=w*1.9f*b/240;
    float ridge=unit_film((a+b)*.5f);
    float light=w*(.31f*ridge*ridge*ridge+.048f*a);
    q.r*=1+.45f*light;q.g*=1+light;q.b*=1+.85f*light;
    return q;
}
/* Narrow crescent highlights leave the glass interior transparent without
 * changing NV2A blending or depth state. */
static void glint_film(Film_film *f,float x,float y,float radius,float stretch,float z,float l){
    static const float curve[][2]={{-1,0},{-.84f,-.56f},{-.42f,-.91f},{.18f,-.98f},{.76f,-.65f}};
    for(int sign=-1;sign<=1;sign+=2){
        Point_film last={0},inner={0};
        for(int i=0;i<5;i++){
            float dx=curve[i][0]*radius*sign*f->aspect,dy=curve[i][1]*radius*sign*stretch;
            float intensity=l*(sign==1?.55f:.23f)*(i==0 || i==4?.32f:1);
            Point_film a=pixel_film(f,x+dx,y+dy,z,0xb8efff,intensity);
            Point_film b=pixel_film(f,x+.68f*dx,y+.68f*dy,z,0xeaffff,intensity);
            if(i){emit_film(f,last,a,b);emit_film(f,last,b,inner);}
            last=a;inner=b;
        }
    }
}
static void angles_film(Film_film *f,float yawTrack,float pitchTrack,float rollTrack,float breath){
    float yaw=(yawTrack-.5f)*.44f,pitch=(.58f-pitchTrack)*.22f+breath*.28f+.12f;
    float roll=(rollTrack-.5f)*.55f;
    f->cyaw=cosf(yaw);f->syaw=sinf(yaw);f->cp=cosf(pitch);f->sp=sinf(pitch);
    f->cr=cosf(roll);f->sr=sinf(roll);
}
static Point_film release_film(Film_film *f,float start,int side){
    /* All bursts precede the head lift. Sample the nearest recorded pose once
     * per bubble at its release time, independent of display rate. */
    unsigned id=(unsigned)(start*25+.5f);
    Film_film origin=*f;
    angles_film(&origin,motion_film[id][4]/255.f,motion_film[id][5]/255.f,motion_film[id][3]/255.f,0);
    const short *v=model_film[side?153:154];
    origin.time=start;
    return refract_film(&origin,project_film(&origin,v[0],v[1],v[2],0,0));
}
#include "../surface/surface.h"
static int drop313s(int i,float t,float water,float aspect,float *ox,float *oy,float *radius,float *phase){
    float y=24+i*79%400;
    float age=t-175.48f-(y-148)/340.f;
    if(age<=0)return 0;
    float merge=ease_film((age-1.4f)/1.15f);
    float run=age*(1+i%5)*1.35f+merge*4*(age-2.55f)*(age-2.55f);
    y+=run;
    float size=(2+i%4)*ease_film((water-y-6)/28)*(1-ease_film((age-2-i%3)/4));
    float x=320+aspect*((i%2?1:-1)*(136+i*47%134)+2*sinf(age+i));

    *ox=x;*oy=y;*radius=size;*phase=merge;
    return size>.3f && y<490;
}
static void glass_film(Film_film *f){
    mist_film(f);
    float t=f->time;
    for(int side=-1;side<=1;side+=2){
        for(int strip=0;strip<2;strip++){
            Point_film last={0},inner={0};
            for(int j=0;j<=24;j++){
                float y=j*20,h=(y-211)/240;
                float x=320+side*(285-38*h*h+5*sinf(.25f*t)-10*strip)*f->aspect;
                float shine=.5f+.5f*sinf(4*h-.43f*t+side);
                float l=(.09f+.17f*shine*shine)*ease_film((t-7)/16)*(1-.75f*h*h);
                Point_film a=pixel_film(f,x,y,.09f,0xfff6db,l);
                Point_film b=pixel_film(f,x-side*f->aspect*(strip?1.8f:5),y,.09f,0xb5e7ff,.16f*l);
                if(j){tri_film(f,last,a,b);tri_film(f,last,b,inner);}
                last=a;inner=b;
            }
        }
    }
    if(f->water>=515 && (t<174 || t>186))return;
    meniscus_film(f);
    /* Small air releases accelerate upward and drift towards the temples. */
    static const float bursts[]={126.6f,144.1f,158.7f,166.2f,170.5f,173.6f};
    for(int i=0;i<6;i++)for(int j=0;j<3;j++){
        float age=t-bursts[i]-.14f*j;
        if(age<=0 || age>2.4f)continue;
        int side=(i+j/2)&1;
        Point_film nose=release_film(f,bursts[i]+.14f*j,side);
        float x=320*(1+nose.x)+f->aspect*((side?1:-1)*35*age+6*sinf(7*age+j));
        float y=240*(1-nose.y)-age*(87+33*age+12*j);
        float r=(6.2f-j)*ease_film(age*7)*ease_film((y-f->water-6)/14);
        if(y> -6 && r>.3f)glint_film(f,x,y,r,1,.07f,.92f);
        /* A smaller trailing bubble separates as the air rises. */
        float split=ease_film((age-.12f)/.38f);
        float trail=y+split*(12+13*age);
        float small=r*.48f*split*ease_film((trail-4)/20)*ease_film((trail-f->water-5)/12);
        if(j==0 && small>.45f)glint_film(f,x+f->aspect*split*8*sinf(6*age),trail,small,1.14f,.069f,.84f);
    }
    if(t>174.5f)for(int i=0;i<24;i++){
        float x,y,size,merge;
        if(drop313s(i,t,f->water,f->aspect,&x,&y,&size,&merge)){
            if(i%3==0){
                float small=size*.6f*(1-merge);
                if(small>.3f)glint_film(f,x+4*(1-merge)*f->aspect,y-13*(1-merge),small,1.2f,.06f,.49f);
                size*=1+.16f*merge;
            }
            glint_film(f,x,y,size,1.25f+.009f*(y-(24+i*79%400)),.06f,.55f);
        }
    }
}
