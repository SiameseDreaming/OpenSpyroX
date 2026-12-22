/* Delayed light response uses source time, including on a skipped display frame. */
static float pupil313x(int id){
    float l=0;
    for(int i=3;i<=15;i+=2){
        const unsigned char *p=lamps313w[id>i?id-i:0];
        l+=p[29]+p[56]+p[62];
    }
    return .94f+.105f*unit_film(l/(7*490.f));
}
static void motion313x(Film_film *f,int id,float mix,float jaw){
    f->iris*=pupil313x(id);
    float t=f->time;
    float swallow=pulse_film(t,117.57f,118.04f,118.56f)
                +.8f*pulse_film(t,161.1f,161.54f,162.22f)
                +.6f*pulse_film(t,181.8f,182.18f,182.7f);
    f->throat=swallow+.32f*jaw;
    if(t<116 || t>180)return;
    /* The flexible tips follow a filtered history of head motion. */
    float lag=0;
    for(int j=0;j<6;j++){
        int k=id-j;
        lag+=(motion_film[k-7][5]-motion_film[k][5])*(1-mix)
             +(motion_film[k-6][5]-motion_film[k+1][5])*mix;
    }
    f->drag=lag/(300+fabsf(lag));
}
static void float313x(Film_film *f,unsigned k,float *x,float *y){
    if(f->time<116 || f->time>180)return;
    int crest=k>=209 && k<=213;
    if(!crest && k!=7 && k!=8 && k!=98 && k!=99)return;
    float weight=crest?(k==210 || k==213?1.f:.35f):(k==8 || k==99?1.f:.34f);
    float wet=ease_film(((crest?35:293)-f->water)/66);
    float t=f->time;
    *y-=weight*wet*(5+2*sinf(1.8f*t)+7*f->drag);
    *x+=weight*wet*(crest?1:(*x>0?1:-1))*(2.6f*sinf(1.17f*t)+4*f->drag);
}
