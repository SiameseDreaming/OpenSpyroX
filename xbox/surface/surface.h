/* A connected highlight rolls along the clipping plane. Its upper edge stays
 * within the four-pixel lip clearance checked by the pose sweep. */
static void meniscus_film(Film_film *f){
    if(f->water< -5 || f->water>485)return;
    Point_film last={0},inside={0};
    for(int i=0;i<=40;i++){
        float x=i*16,h=(x-320)/320,t=f->time;
        float wave=.84f*sinf(8*h+2*t)+.46f*sinf(13*h-3*t);
        float y=f->water+wave-.7f-1.4f*h*h*h*h;
        Point_film a=pixel_film(f,x,y,.08f,0x8de9ed,.38f+.09f*wave);
        Point_film b=pixel_film(f,x,f->water+2.6f+wave*.45f,.08f,0x286779,.24f);
        if(i){emit_film(f,last,a,b);emit_film(f,last,b,inside);}
        last=a;inside=b;
    }
}
#include "reflection.h"
static void mist_film(Film_film *f){
    float t=f->time;
    float moisture=pulse_film(t,176.4f,177.7f,181)+pulse_film(t,178.6f,181,193);
    if(moisture<=0)return;
    /* Fine beads near the bottom of the glass, away from the face. */
    for(int i=0;i<76;i++){
        float x=320+f->aspect*(i%2?1:-1)*(97+i*37%142);
        float y=325+i*59%149;
        float r=moisture*(1+i%3)*.55f*ease_film((f->water-y)/12);
        if(r>.1f){
            Point_film a=pixel_film(f,x-r,y,.055f,0xb8deec,.075f);
            Point_film b=pixel_film(f,x+r,y,.055f,0xb8deec,.13f);
            Point_film c=pixel_film(f,x,y-2*r,.055f,0xb8deec,.39f);
            emit_film(f,a,b,c);
        }
    }
}
