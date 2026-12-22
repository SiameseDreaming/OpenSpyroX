/* Sample two overlapping windows of pitch. A delayed opposite response
 * gives the surface a small wake without integrating display-frame deltas. */
static float wake313w(float frame,float water){
    if(water<=-5 || water>=485)return 0;
    int id=(int)frame;
    if(id<24 || id>=FRAMES_film-1)return 0;
    float delta=0;
    for(int j=0;j<8;j++){
        int k=id-j;
        float a=motion_film[k][5]-motion_film[k-12][5];
        float b=motion_film[k+1][5]-motion_film[k-11][5];
        delta+=a+(b-a)*(frame-id);
    }
    float x=delta/480;
    return 2.3f*x/(1+fabsf(x))*ease_film((water+5)/30)*ease_film((485-water)/30);
}
static void expression313w(Film_film *f,float *face){
    float t=f->time;
    /* Tiny paired corrections. Leave the long held stare and tracked squint intact. */
    float shift=pulse_film(t,31,31.09f,31.56f)-pulse_film(t,64,64.11f,64.74f)
              +pulse_film(t,108,108.1f,108.7f)-pulse_film(t,151,151.12f,151.59f)
              +pulse_film(t,187,187.09f,187.76f);
    f->look+=.56f*shift;
    face[5]+=.66f*shift;
    float blink=pulse_film(t,183.32f,183.42f,183.65f)+pulse_film(t,185.14f,185.22f,185.42f);
    float effort=strain_film(t)*pulse_film(t,130,171,176);
    for(int i=0;i<2;i++){
        face[i+2]+=.18f*effort;
        face[i]-=.09f*effort;
        face[i+6]+=(1-face[i+6])*blink;
    }
    f->chest+=.29f*pulse_film(t,182,185,199)*sinf((t-182)*2.15f);
}
/* A moving side light and two crossing wave fronts. Shade mesh corners only,
 * leaving the glass, lettering and background on their original light track. */
static Point_film light313w(Film_film *f,Point_film q){
    float t=f->time,x=q.x/f->aspect;
    float key=x*f->key;
    float wet=ease_film((240*(1-q.y)-f->water)/36);
    float focus=0;
    if(wet>0){
        float a=sinf(11*x+8*q.y+1.37f*t);
        float b=sinf(6*x-12*q.y-.89f*t);
        float ridge=unit_film(1-fabsf(a+.65f*b)*1.65f);
        focus=wet*(.27f*ridge*ridge-.046f);
    }
    q.r*=1+key+.32f*focus;
    q.g*=1+.75f*key+focus;
    q.b*=1-.45f*key+.78f*focus;
    return q;
}
static void condensation313w(Film_film *f){
    float t=f->time;
    if(t<19 || t>201)return;
    for(int i=0;i<16;i++){
        float start=(t<174?19.f:177.f)+(i*17%31)*(t<174?2.25f:.22f);
        float age=t-start;
        if(age<=0 || age>=17)continue;
        float slide=ease_film((age-6)/10);
        float y=62+i*83%276+slide*(35+i*29%91);
        float r=(1.45f+.48f*(i%4))*ease_film(age/5)*(1-ease_film((age-12)/5))
                *ease_film((f->water-y-5)/25);
        if(r<.45f)continue;
        float x=320+f->aspect*(i%2?1:-1)*(156+i*41%91+2*sinf(slide*5+i));
        glint_film(f,x,y,r,1+.48f*sinf(slide*3.14159f),.057f,.55f);
    }
}
