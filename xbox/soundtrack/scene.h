#include <math.h>
#include "../host-build/face.inc"
#include "../host-build/mesh.inc"
#include "../host-build/motion.inc"
enum { MAX_film=6144, FRAMES_film=sizeof motion_film/sizeof motion_film[0] };
_Static_assert(sizeof face_film/sizeof *face_film==FRAMES_film,"face track length");
typedef struct {float x,y,z,r,g,b,u,v;} Point_film;
typedef struct {
    Point_film *out;
    unsigned count;
    float cx,cy,scale,aspect,cyaw,syaw,cp,sp,cr,sr,light,cool,water,time,iris,look,chest,key,throat,drag,breathing,focus,sheen;
} Film_film;
static float unit_film(float x){return x<0?0:x>1?1:x;}
static float ease_film(float x){
    x=unit_film(x);return x*x*(3-2*x);
}
static Point_film pixel_film(Film_film *f,float x,float y,float depth,unsigned rgb,float intensity){
    float cool=f->cool;
    float l=f->light*intensity/255.f;
    float r=(rgb>>16)*(1.18f-.42f*cool);
    float g=(rgb>>8&255)*(.87f+.18f*cool);
    float b=(rgb&255)*(.64f+.52f*cool);
    return (Point_film){x/320-1,1-y/240,depth,l*r,l*g,l*b,.5f/256,.5f/256};
}
static Point_film project_film(Film_film *f,float x,float y,float z,unsigned color,float light){
    float a=x*f->cyaw+z*f->syaw,b=z*f->cyaw-x*f->syaw;
    float h=y*f->cp-b*f->sp,d=y*f->sp+b*f->cp;
    /* Fixed camera offset, applied after the local neck rotation. */
    h+=166;d+=36;
    float scale=f->scale*650/(650-d);
    return pixel_film(f,f->cx+(a*f->cr-h*f->sr)*scale*f->aspect,
        f->cy+(a*f->sr+h*f->cr)*scale,.5f-d*.00075f*650/(650-d),color,light);
}
#ifdef CHECK_POSE_film
static void check_pose(unsigned id,int first,Point_film q);
#endif
static float filmLevel_soundtrack=1;
static void emit_film(Film_film *f,Point_film a,Point_film b,Point_film c){
    if(f->count>MAX_film-3)return;
    /* Fade additive lamps too. Finish black before the final callback. */
    if(f->time>221 || filmLevel_soundtrack<1){
        float opacity=filmLevel_soundtrack*ease_film((226.8f-f->time)/5.8f);
        a.r*=opacity;a.g*=opacity;a.b*=opacity;
        b.r*=opacity;b.g*=opacity;b.b*=opacity;
        c.r*=opacity;c.g*=opacity;c.b*=opacity;
    }
    f->out[f->count++]=a;f->out[f->count++]=b;f->out[f->count++]=c;
}
/* Clip in projected space so the tint boundary stays level across large faces. */
static Point_film submerged_film(Film_film *f,Point_film q){
    float light=f->light;
    /* Refract the wet half AFTER clipping. Shift its edge separately from
     * the dry silhouette, without pulling a submerged vertex above the line. */
    if(q.z<.9f && q.z>.10f){
        float depth=240*(1-q.y)-f->water;
        float band=1-ease_film(depth/54);
        /* Thin moving highlights on the wet side of the clipped mesh. */
        float phase=14*q.y+8*q.x/f->aspect+1.8f*f->time;
        float ridge=unit_film(1-3*fabsf(sinf(phase)+.48f*sinf(17*q.x/f->aspect-1.4f*f->time)));
        float glow=(1-band)*ridge*ridge;
        q.g*=1+.19f*glow;q.b*=1+.23f*glow;q.r*=1+.08f*glow;
        float x=q.x/f->aspect;
        q.x+=band*(.055f*q.x+.022f*f->aspect*sinf(f->time*2.1f+x*5));
        q.y+=band*depth*.26f/240;
    }
    q.r*=.47f;q.g=q.g*.87f+light*.085f;q.b=q.b*.96f+light*.16f;
    return q;
}
static void tri_film(Film_film *f,Point_film a,Point_film b,Point_film c){
    Point_film v[3]={a,b,c},top[4],bottom[4];
    float line=1-f->water/240;
    int nt=0,nb=0;
    for(int i=0;i<3;i++){
        Point_film p=v[i],q=v[(i+1)%3];
        if(p.y>=line)top[nt++]=p;
        else bottom[nb++]=submerged_film(f,p);
        if((p.y>=line)!=(q.y>=line)){
            float k=(line-p.y)/(q.y-p.y);
            Point_film cut={p.x+k*(q.x-p.x),line,p.z+k*(q.z-p.z),
                p.r+k*(q.r-p.r),p.g+k*(q.g-p.g),p.b+k*(q.b-p.b),p.u+k*(q.u-p.u),p.v+k*(q.v-p.v)};
            top[nt++]=cut;
            bottom[nb++]=submerged_film(f,cut);
        }
    }
    for(int i=2;i<nt;i++)emit_film(f,top[0],top[i-1],top[i]);
    for(int i=2;i<nb;i++)emit_film(f,bottom[0],bottom[i-1],bottom[i]);
}
static void rect_film(Film_film *f,float x,float y,float w,float h,float z,unsigned color,float l,float end){
    Point_film a=pixel_film(f,x,y,z,color,.5f*l),b=pixel_film(f,x+w,y,z,color,.5f*l);
    Point_film c=pixel_film(f,x,y+h,z,color,.5f*end),d=pixel_film(f,x+w,y+h,z,color,.5f*end);
    tri_film(f,a,b,c);tri_film(f,c,b,d);
}
#include "../performance/performance.h"
#include "reflections.h"
#include "../acting/acting.h"
#include "../acting/optical.h"
#include "letters.h"
#define FILM_LENS_soundtrack
#include "../glass/glass.h"
#undef FILM_LENS_soundtrack
#include "../glass/detail.h"
#include "effects.h"
/* Local vertex groups and attachment offsets from RasterizeSpyroModel,
 * idle pose 0. Work relative to the neck so the camera can stay fixed. */
static Point_film corner_film(Film_film *body,Film_film *head,const unsigned char *c,float jaw,float width,const float *face){
    unsigned k=c[0];
    const short *v=model_film[k];
    float x=v[0],y=v[1],z=v[2];
    int skull=k>=100 && k<222;
    int side=x>0;
    float shut=face[6+side];
    /* Only the underwater squint exceeds the normal inter-lid difference.
     * Lift the cheek and lower rim as the upper lid comes down. */
    float squint=side?ease_film((face[7]-face[6]-.16f)/.32f):0;
    float313x(head,k,&x,&y);
    if(skull){
        if(k==113 || k==116 || k==133 || k==134 || k==111 || k==131){
            float tension=strain_film(head->time);
            x*=1+.048f*tension+.024f*tension*tension;
            y-=tension*(4.4f+.65f*sinf(5*head->time));
        }
        if(k==153 || k==154)x*=1+.085f*inhale_film(head->time)+.032f*head->breathing;
        if(k==120 || k==121)y+=.85f*pulse_film(head->time,161,173,175.7f)*sinf(head->time*33);
        const signed char *blink=blink_film[k];
        x+=shut*blink[0];y+=shut*blink[1];z+=shut*blink[2];
        if(k==108 || k==158 || k==125)y-=squint*7;
        if(k==109 || k==117)y-=squint*4;
        /* Inner brow vertices bridge the forehead. Blend both sides there. */
        if((k>=159 && k<=168) || k==221 || k==100 || k==105 || k==219 || k==220){
            float inner=unit_film(1-fabsf(v[0])/70.f);
            float right=unit_film(.5f+v[0]/44.f);
            float lift=face[0]+right*(face[1]-face[0]);
            float tilt=face[2]+right*(face[3]-face[2]);
            y+=(1-shut)*(-18*lift+15*tilt*(inner-.38f));
        }
        /* Keep shared vertices together. Fade lip separation to zero at
         * closure so landmark noise cannot pry the mouth open. */
        float speech=ease_film(jaw*4);
        float corner=face[10+side];
        float spread=(width-.5f)*2*speech;
        /* Round the front rim for narrow vowels and pull the corners up
         * and back for wide ones. The nose bridge remains anchored. */
        if(k==142 || k==157 || k==141 || k==156){
            float front=(k==142 || k==157)?1.f:.45f;
            x*=1+.26f*spread;
            z-=front*9*spread;
            y+=speech*(6*face[8]+5*corner-5)-5*spread;
        }
        if(k==118 || k==119 || k==122 || k==123)y+=speech*8*corner-4*spread;
        if(k==120 || k==121)y+=speech*7*face[9];
        if(k==124)y+=speech*5*face[13];
        if(k==113 || k==116 || k==133 || k==134)y+=4*face[12]-4*spread+3*jaw;
        x+=jaw*v[3];y+=jaw*v[4];z+=jaw*v[5];
        if(k>=118 && k<=124){
            x*=1+.26f*spread;
            /* Keep the moving jaw visible under the long snout. */
            z+=jaw*(1-jaw)*42-6*spread;
            y+=jaw*(1-jaw)*20;
        }
    }else{
        if(k==83 || k==89){
            y-=body->throat*(k==83?6:4);
            z+=body->throat*(k==83?4:2);
        }
        if(k==83 || k==89)y-=5*pulse_film(body->time,117.65f,118.02f,118.58f);
        if(k>=82 && k<=91){x*=1+.025f*body->breathing+.038f*inhale_film(body->time);y-=body->chest*6;z+=body->chest*4;}
        if(k>=222){x+=4;y+=226;z-=200;}
        y-=72;z-=90;
    }
    unsigned rgb=(c[3]<<16)|(c[4]<<8)|c[5];
    Film_film *view=skull?head:body;
    Point_film q=project_film(view,x,y,z,rgb,1.f);
    q.u=(c[1]+.5f)/256;q.v=(c[2]+.5f)/256;
    if(c[1]/32==3 && c[2]/32==6){
        /* Mirrored U axis. Counter-rotate the gaze as the skull turns,
         * retaining a small fraction of the captured eye motion. */
        float sign=side?1.f:-1.f;
        float u=96.f+64.f*side-(v[0]-38.f*sign)*.53f;
        q.u=(u+face[4]*.48f-head->syaw*13.f)/256;
        q.v=(160.7f+(v[1]+178.f)*.405f-face[5]*.40f
             -12.f*(head->sp-.12f))/256;
        /* Sample the iris at the moved lid position so the lid covers it
         * instead of squeezing the whole pupil into the smaller opening. */
        q.v+=squint*(y-v[1]-9.f)*.405f/256;
        if(head->iris>0){
            float centre=(96+64*side)/256.f;
            q.u=centre+(q.u-centre)*head->iris+(head->look+sign*head->focus)/256;
            q.v=160.f/256+(q.v-160.f/256)*head->iris;
        }
        /* At full closure sample the original purple margin to hide the last sclera sliver. */
        q.v+=(130.f/256-q.v)*ease_film((shut-.76f)/.16f);
    }
    return q;
}
/* The original crest is a flat sheet. Join its exposed edges with
 * tapered strips projected in head space before glass and water clipping. */
static void crest_soundtrack(Film_film *f){
    static const unsigned char path[]={209,210,170,211,213,212,169};
    static const float halfWidth[]={2,1,3,4,1,3,2};
    Point_film prev[2]={{0}};
    for(unsigned i=0;i<sizeof path;i++){
        const short *v=model_film[path[i]];
        float x=v[0],y=v[1];
        float313x(f,path[i],&x,&y);
        Point_film edge[2];
        for(int j=0;j<2;j++){
            Point_film p=project_film(f,x+(j?1:-1)*halfWidth[i],y,v[2],0xffffff,j?.73f:.94f);
            p.u=(238.5f+3*j)/256;p.v=(i==1 || i==4?59.5f:37.5f)/256;
            edge[j]=light313w(f,refract_film(f,p));
        }
        if(i){
            tri_film(f,prev[0],prev[1],edge[0]);
            tri_film(f,edge[0],prev[1],edge[1]);
        }
        prev[0]=edge[0];prev[1]=edge[1];
    }
}
#include "../water/water.h"
static unsigned glassStart313p,eyeStart313x;
static unsigned scene_film(Point_film *out,float frame,int wide){
    if(!(frame>=0 && frame<FRAMES_film))return 0;
    int id=(int)frame,next=id+1<FRAMES_film?id+1:id;
    float p[11];
    for(int i=0;i<11;i++){
        float a=motion_film[id][i],b=motion_film[next][i];
        p[i]=(a+(b-a)*(frame-id))/255;
    }
    float t=frame/25,breath=ease_film((t-175.9f)*2)*(1-ease_film((t-181)*.65f));
    float face[14];
    for(int j=0;j<14;j++){
        float a=face_film[id][j],b=face_film[next][j];
        face[j]=(a+(b-a)*(frame-id))/127.f;
    }
    float tension=strain_film(t);
    for(int side=0;side<2;side++){
        face[side]-=.22f*tension;
        face[2+side]+=.36f*tension;
    }
    face[6]+=(1-face[6])*breath;
    face[7]+=(1-face[7])*breath;
    /* Keep the eyelid and head lift independent of the mouth. */
    float jaw=jaw313m(t,p[6]);
    float hold=ease_film((t-117.4f)/.28f)*(1-ease_film((t-180.48f)/1.22f));
    p[7]+=hold*(.5f-p[7]);
    for(int j=8;j<14;j++)face[j]*=1-hold;
    /* Fade the mouth channels only. The final /s/ starts at 208.72s
     * and the last nonzero vocal sample is 209.04s at 25 Hz. */
    float voice=ease_film((frame-639.f)/3.f)*(1-ease_film((frame-5218.f)/9.f));
    jaw*=voice;
    p[7]=.5f+(p[7]-.5f)*voice;
    for(int j=8;j<14;j++)face[j]*=voice;
#ifdef CHECK_POSE_film
    if(frame<=639 || frame>=5227){
        assert(jaw==0 && p[7]==.5f);
        for(int j=8;j<14;j++)assert(face[j]==0);
    }
    if(frame>=642 && frame<=5218 && (t<117.4f || t>=181.7f))assert(jaw==p[6]);
#endif
    float water=water313n(t);
    water+=wake313w(frame,water);
    Film_film view={out,0,320,248,
        1.25f,wide?.75f:1,0,0,0,0,0,0,ease_film(t/18)*ease_film((227.1f-t)/15)*(.32f+.75f*sqrtf(p[10])),
        ease_film((t-48)/35)*(1-ease_film((t-178)/21)),water,t,1,0,0,0,0,0,0,0,0};
    optics_film(&view,id,next,frame-id);
    angles_film(&view,p[4],p[5],p[3],breath);
    performance313s(&view,face);
    expression313w(&view,face);
    view.key=(lamps313w[id][62]-lamps313w[id][56])*.0012f;
    motion313x(&view,id,frame-id,jaw);
    response_soundtrack(&view,id,frame-id,face);
    effort_soundtrack(&view,face);
    Film_film body=view;
    body.cyaw=1;body.syaw=0;
    body.cp=cosf(.21f);body.sp=sinf(.21f);
    body.cr=1;body.sr=0;
    Film_film *f=&view;
    rect_film(f,0,0,640,480,.97f,0x173747,.86f,.22f);
    rect_film(f,0,f->water,640,540,.95f,0x15596b,.83f,.13f);
    Point_film beads[6]={{0}},eyes[12][3];
    unsigned eyeCount=0;
    Drop313x drops[3];
    int dropCount=droplets313x(f,drops);
    for(unsigned i=0;i<sizeof corners_film/sizeof *corners_film;i+=3){
        Point_film q[3];
        for(int j=0;j<3;j++){
            q[j]=corner_film(&body,f,corners_film[i+j],jaw,p[7],face);
#ifdef CHECK_POSE_film
            if(corners_film[i+j][1]/32==3 && corners_film[i+j][2]/32==6){
                float centre=model_film[corners_film[i+j][0]][0]>0?160.f:96.f;
                assert(fabsf(q[j].u*256-centre)<31.5f);
                assert(q[j].v*256>=128.5f && q[j].v*256<=191.5f);
            }
            unsigned id_film=corners_film[i+j][0];
            if(t>=75 && t<=182 && jaw>0 && ((id_film>=118 && id_film<=124) || id_film==147))
                assert(240*(1-q[j].y)+4<water);
            Point_film local=q[j];local.x=(local.x+1-f->cx/320)/f->scale;local.y=(local.y-1+f->cy/240)/f->scale;check_pose(id_film,frame==0,local);
#endif
            q[j]=light313w(f,refract_film(f,q[j]));
#ifdef CHECK_POSE_film
            if(t>=75 && t<=182 && jaw>0 && ((id_film>=118 && id_film<=124) || id_film==147))
                assert(240*(1-q[j].y)+4<water);
#endif
            unsigned key=corners_film[i+j][0];
            if(key>=100 && key<222)shine_soundtrack(f,&q[j]);
            if(key==145 || key==149)beads[key==145?4:5]=q[j];
            if(key==177 || key==185 || key==167 || key==159)
                beads[key==177?0:key==185?1:key==167?2:3]=q[j];
        }
        tri_film(f,q[0],q[1],q[2]);
        for(int d=0;d<dropCount;d++)lens313x(f,q,drops[d]);
        if(corners_film[i][1]/32==3 && corners_film[i][2]/32==6 && eyeCount<12){
            for(int j=0;j<3;j++)
                eyes[eyeCount][j]=240*(1-q[j].y)>water?submerged_film(f,q[j]):q[j];
            eyeCount++;
        }
    }
    crest_soundtrack(f);
    for(int i=0;i<4;i++){
        float x=320*(1+beads[i].x),y=240*(1-beads[i].y);
        float radius=3.4f*ease_film((y-water-6)/20)*pulse_film(t,125+3*i,155+i,174.8f);
        if(radius>.25f)glint_film(f,x,y,radius,1,.065f,.68f);
    }
    /* Residual beads follow the projected horn, brow and snout vertices. */
    if(t>174.5f)for(int i=0;i<6;i++){
        float y=240*(1-beads[i].y);
        float r=(i<2?2.7f:1.95f)*ease_film((water-y-4)/35)*ease_film((193-i-t)/7);
        if(r>.32f)glint_film(f,320*(1+beads[i].x),y,r,1.35f,beads[i].z-.003f,.97f);
    }
    for(int d=0;d<dropCount;d++)
        glint_film(f,drops[d].x,drops[d].y,drops[d].r,1.25f,.056f,.74f);
    air_soundtrack(f);
    glass_film(f);
    condensation313w(f);
    glassStart313p=f->count;
    Film_film lettering=*f;
    lettering.light*=.80f;
    reflection_film(&lettering);
    fog_soundtrack(&lettering);
    trails_soundtrack(&lettering);
    suspended_soundtrack(&lettering);
    scatter_soundtrack(&lettering,id);
    reflections313w(&lettering,id);
    eyeStart313x=lettering.count;
    for(unsigned j=0;j<eyeCount;j++){
        int side=eyes[j][0].u>.5f;
        cornea313x(&lettering,eyes[j],side,face[6+side],id);
    }
    f->count=lettering.count;
    return f->count;
}
