#include "../host-build/camera.inc"
_Static_assert(sizeof camera313p/sizeof *camera313p==FRAMES_film,"camera track length");
static float pulse_film(float t,float start,float peak,float end){
    return ease_film((t-start)/(peak-start))*(1-ease_film((t-peak)/(end-peak)));
}
static float inhale_film(float t){
    return .5f*pulse_film(t,176.24f,177.26f,178.3f)+pulse_film(t,178.4f,179.6f,182.3f);
}
static void optics_film(Film_film *f,int id,int next,float mix){
    float a[4];
    for(int j=0;j<4;j++)
        a[j]=(camera313p[id][j]*(1-mix)+camera313p[next][j]*mix)/255;
    float t=f->time;
    /* Ease out the framing correction around the calibrated water crossings. */
    float drift=1-pulse_film(t,85,96,130)-pulse_film(t,164,176,188);
    f->cx+=drift*(a[0]-.5f)*38*f->aspect;
    f->cy+=drift*(a[1]-.5f)*15;
    f->scale*=1+drift*(a[2]-.12f)*.08f;
    f->cool=unit_film(.84f*f->cool+.16f*ease_film((a[3]-.12f)/.62f));
    f->light*=.94f+.10f*a[3];
    f->iris=.96f+.105f*a[3];
    /* Paired, brief fixations with long periods of direct gaze. */
    f->look=.48f*pulse_film(t,42,42.16f,43.5f)-.37f*pulse_film(t,81,81.12f,82.5f)
           +.39f*pulse_film(t,139,139.16f,140.3f)-.42f*pulse_film(t,194,194.2f,195.6f);
    f->chest=inhale_film(t)+.14f*sinf(1.65f*t)*(1-ease_film((t-116)/2)+ease_film((t-181)/3));
}

/* Keep secondary motion off the lip channels, including the final rest. */
static void performance313s(Film_film *f,float *face){
    float t=f->time;
    float swallow=pulse_film(t,117.65f,118.02f,118.58f);
    float effort=pulse_film(t,140,172,175.8f);
    float relief=pulse_film(t,179,182.4f,189);
    float rest=ease_film((t-209.1f)/4);
    f->chest+=.32f*swallow+.34f*effort+.36f*relief*cosf((t-182.4f)*2);
    for(int i=0;i<2;i++){
        face[i]+=.12f*relief-.13f*rest;
        face[i+2]*=1-.64f*rest;
        face[i+6]+=(1-face[i+6])*(.19f*rest+.12f*relief);
    }
    float tremor=effort*effort*.009f*sinf(11*t);
    float pitch=tremor+.018f*relief-.035f*rest;
    float c=cosf(pitch),s=sinf(pitch),cp=f->cp;
    f->cp=c*cp-s*f->sp;
    f->sp=s*cp+c*f->sp;
    f->cool*=1-.34f*ease_film((t-176)/8);
    f->light*=1+.07f*relief-.09f*rest;
}
