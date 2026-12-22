/* Follow the recorded turn by about 80 ms. Compute everything from the
 * audio cursor, so replay and missed display frames need no history. */
static void response_soundtrack(Film_film *f,int id,float mix,float *face){
    float t=f->time;
    float hold=ease_film((t-115)/2)*(1-ease_film((t-181)/3));
    float inhale=.5f+.5f*sinf(1.65f*t);
    /* Relax both upper lids together. Keep the original asymmetry and
     * release the offset for squints, blinks and the recovery breath. */
    float closed=fmaxf(face[6],face[7]);
    float rest=(.20f+.045f*inhale)*(1-ease_film(closed/.62f))*(1-hold);
    face[6]+=rest;
    face[7]+=rest;
    f->breathing=(1-hold)*inhale;
    f->chest+=f->breathing*.18f;
    float dx=0,dy=0;
    for(int k=1;k<=3 && k<=id;k++){
        int h=id-k;
        dx+=(motion_film[h][4]-motion_film[id][4])*(1-mix);
        dy+=(motion_film[h][5]-motion_film[id][5])*(1-mix);
        if(id+1<FRAMES_film){
            dx+=(motion_film[h+1][4]-motion_film[id+1][4])*mix;
            dy+=(motion_film[h+1][5]-motion_film[id+1][5])*mix;
        }
    }
    f->look-=.62f*dx/(90+fabsf(dx));
    face[5]+=.83f*dy/(110+fabsf(dy));
    f->focus=.22f*sinf(.83f*t)+.12f*sinf(1.3f*t);
    f->sheen=.31f+.14f*sinf(.61f*t)+.17f*f->syaw;
}
static float moisture_soundtrack(float t,float y,float water){
    float wet=ease_film((y-water)/34);
    if(t>=173.6f)wet+= (1-wet)*ease_film((196-t)/20);
    return wet;
}
static void shine_soundtrack(Film_film *f,Point_film *q){
    float wet=moisture_soundtrack(f->time,240*(1-q->y),f->water);
    if(!wet)return;
    float x=q->x/f->aspect;
    float l=unit_film(1-3.4f*fabsf(fabsf(x)+.34f*q->y-f->sheen));
    float shine=wet*l*l*l;
    q->r*=1+.24f*shine;
    q->g*=1+.37f*shine;
    q->b*=1+.42f*shine;
}
static void trails_soundtrack(Film_film *f){
    for(int i=0;i<3;i++){
        float age=f->time-175.35f-i*.34f;
        if(age<=1 || age>=16)continue;
        Point_film a={0},b={0};
        for(int j=0;j<=5;j++){
            float slide=ease_film((age-1-(5-j)*.84f)/11);
            float x=320+f->aspect*((i==0?90:i==1?-111:62)+3*sinf(i+slide*6));
            float y=87+i*81+slide*(98+21*i);
            float l=.018f*j*ease_film((16-age)/5)*ease_film((f->water-y)/25);
            Point_film c=pixel_film(f,x-f->aspect,y,.052f,0x9bd5ff,l);
            Point_film d=pixel_film(f,x+f->aspect,y,.052f,0xa8eaff,0);
            if(j){emit_film(f,a,b,c);emit_film(f,c,b,d);}
            a=c;b=d;
        }
    }
}
static void suspended_soundtrack(Film_film *f){
    if(f->water>=480)return;
    float t=f->time;
    for(int i=0;i<28;i++){
        float y=490-fmodf(i*137.f+t*(3+i%6),510);
        float glow=ease_film((y-f->water-5)/22)*ease_film(y/24)*ease_film((480-y)/24);
        if(glow<=0)continue;
        float dx=i*113%504-252+8*sinf(t*.8f+i)+3*f->drag;
        float x=320+f->aspect*dx;
        float l=glow*(.09f+.05f*sinf(i+1.7f*t))*ease_film((fabsf(dx)-45)/90);
        float r=.72f+.28f*(i%3);
        emit_film(f,pixel_film(f,x-r,y,.052f,0x97eaff,l*.3f),
                  pixel_film(f,x+r,y,.052f,0x97eaff,l*.6f),
                  pixel_film(f,x,y-2*r,.052f,0xc0faff,l));
    }
}
static void scatter_soundtrack(Film_film *f,unsigned id){
    if(f->water>220)return;
    for(int i=0;i<12;i++){
        const unsigned short *line=tubes313w[i];
        const unsigned char *rgb=lamps313w[id]+3*i;
        if(!(rgb[0]|rgb[1]|rgb[2]))continue;
        Point_film prev[3];
        for(int j=0;j<=2;j++){
            float x=line[0]+(line[2]-line[0])*.5f*j;
            float y=line[1]+(line[3]-line[1])*.5f*j;
            float r=i<9?8:15;
            float strength=.15f*ease_film((y-f->water)/r);
            Point_film next[3];
            for(int k=0;k<3;k++){
                next[k]=lamp313w(f,x,y+r*(k-1),rgb,k==1?strength:0);
                next[k].r*=.54f;
                if(j && k){
                    emit_film(f,prev[k-1],prev[k],next[k]);
                    emit_film(f,prev[k-1],next[k],next[k-1]);
                }
            }
            for(int k=0;k<3;k++)prev[k]=next[k];
        }
    }
}

/* Fine air beads between the larger releases. Freeze the origin at release
 * so rising particles don't follow subsequent head turns. */
static void air_soundtrack(Film_film *f){
    static const float times[]={137.3f,154.8f,163.1f,168.9f,172.1f};
    for(int i=0;i<5;i++)for(int j=0;j<3;j++){
        float start=times[i]+j*.095f,age=f->time-start;
        if(age<=0 || age>=2)continue;
        int side=(i+j/2)&1;
        Point_film p=release_film(f,start,side);
        float x=320*(1+p.x)+f->aspect*((side?1:-1)*age*(26+7*j)+4*sinf(9*age));
        float y=240*(1-p.y)-age*(67+12*j+48*age);
        float r=(3.1f-.55f*j)*ease_film(age*9)*ease_film((y-f->water-4)/16)*ease_film((2-age)*3);
        if(y>0 && r>.25f)glint_film(f,x,y,r,1.12f,.069f,.85f);
    }
}

/* Two soft breath marks on the pane below the eyes, following the gasps. */
static void fog_soundtrack(Film_film *f){
    float t=f->time;
    for(int i=0;i<2;i++){
        float age=t-(i?180.15f:177.68f);
        if(age<=0 || age>=5)continue;
        float size=ease_film(age/2),gain=pulse_film(age,0,.84f,5)*ease_film((f->water-365)/56);
        if(gain<=0)continue;
        for(int side=-1;side<=1;side+=2){
            float x=320+side*f->aspect*(22+size*19),y=350-27*size;
            Point_film centre=pixel_film(f,x,y,.052f,0xb2d8ed,gain*(i?.16f:.09f));
            Point_film prev={0};
            for(int j=0;j<=12;j++){
                float a=j*6.2831853f/12;
                Point_film p=pixel_film(f,x+cosf(a)*f->aspect*(42+55*size),
                    y+sinf(a)*(24+23*size),.052f,0,0);
                if(j)emit_film(f,centre,prev,p);
                prev=p;
            }
        }
    }
}

static void effort_soundtrack(Film_film *f,float *face){
    float t=f->time;
    float strain=strain_film(t)*(.8f+.2f*sinf(4*t));
    for(int i=0;i<2;i++){
        face[i]-=.075f*strain;
        face[2+i]+=.11f*strain;
        face[6+i]+=(1-face[6+i])*.085f*strain;
    }
    float recovery=pulse_film(t,176.5f,180.6f,190);
    float shake=recovery*(.004f*sinf(29*t)+.002f*sinf(17*t));
    float c=cosf(shake),s=sinf(shake),r=f->cr;
    f->cr=c*r-s*f->sr;f->sr=s*r+c*f->sr;
    f->chest+=recovery*(.55f*inhale_film(t)+.26f*sinf(3.3f*t));
    f->throat+=recovery*.14f*sinf(3.3f*t);
}
