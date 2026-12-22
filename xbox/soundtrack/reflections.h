#include "../host-build/lamps.inc"
_Static_assert(sizeof lamps313w/sizeof *lamps313w==FRAMES_film,"lamp track length");
/* The lamp colours are already measured in display space. Bypass the
 * character tint and use the white texel of the existing additive pass. */
static Point_film lamp313w(Film_film *f,float x,float y,const unsigned char *rgb,float gain){
    float k=gain/255;
    return (Point_film){(x-320)*f->aspect/320,1-y/240,.052f,
        rgb[0]*k,rgb[1]*k,rgb[2]*k,.5f/256,.5f/256};
}
static void spot313w(Film_film *f,float x,float y,const unsigned char *rgb,float radius,float gain){
    if(!(rgb[0]|rgb[1]|rgb[2]))return;
    Point_film a=lamp313w(f,x,y,rgb,gain);
    Point_film b=lamp313w(f,x-radius,y,rgb,0),c=lamp313w(f,x,y-radius,rgb,0);
    Point_film d=lamp313w(f,x+radius,y,rgb,0),e=lamp313w(f,x,y+radius,rgb,0);
    emit_film(f,a,b,c);emit_film(f,a,c,d);emit_film(f,a,d,e);emit_film(f,a,e,b);
}
static void reflections313w(Film_film *f,unsigned id){
    const unsigned char *row=lamps313w[id];
    for(int i=0;i<12;i++){
        const unsigned short *p=tubes313w[i];
        const unsigned char *rgb=row+3*i;
        if(!(rgb[0]|rgb[1]|rgb[2]))continue;
        float radius=i>=9?5.f:i<2?3.2f:1.85f;
        Point_film a=lamp313w(f,p[0],p[1],rgb,.92f),b=lamp313w(f,p[2],p[3],rgb,.92f);
        for(int s=-1;s<=1;s+=2){
            Point_film c=lamp313w(f,p[0],p[1]+radius*s,rgb,0);
            Point_film d=lamp313w(f,p[2],p[3]+radius*s,rgb,0);
            emit_film(f,a,b,c);emit_film(f,c,b,d);
        }
    }
    for(int i=0;i<6;i++)spot313w(f,dots313w[i][0],dots313w[i][1],row+36+i*3,3,.94f);
    if(row[56]>8){
        static const short edge[][2]={{86,138},{217,174},{191,244},{89,273},{70,211},{86,138}};
        Point_film centre=lamp313w(f,137,206,row+54,.79f);
        for(int i=0;i<5;i++){
            Point_film a=lamp313w(f,edge[i][0],edge[i][1],row+54,.57f);
            Point_film b=lamp313w(f,edge[i+1][0],edge[i+1][1],row+54,.57f);
            Point_film u=a,v=b;
            u.x+=.13f*(a.x-centre.x);u.y+=.13f*(a.y-centre.y);
            v.x+=.13f*(b.x-centre.x);v.y+=.13f*(b.y-centre.y);
            u.r=u.g=u.b=v.r=v.g=v.b=0;
            a.x+=.12f*(centre.x-a.x);a.y+=.12f*(centre.y-a.y);
            b.x+=.12f*(centre.x-b.x);b.y+=.12f*(centre.y-b.y);
            emit_film(f,centre,a,b);
            emit_film(f,a,u,b);emit_film(f,u,v,b);
        }
    }
    /* The right lamp has a fixed rib pattern with three colour probes. */
    if(row[59]+row[62]+row[65]>12){
        Point_film prev[4]={{0}};
        static const float across[]={0,.12f,.88f,1};
        static const float down[]={0,.04f,.25f,.5f,.75f,.96f,1};
        for(int j=0;j<7;j++){
            Point_film edge[4];
            int probe=j<3?0:j==3?1:2;
            for(int i=0;i<4;i++){
                float gain=i==0 || i==3 || j==0 || j==6?0:.92f;
                edge[i]=lamp313w(f,550+86*across[i],72+354*down[j],row+57+probe*3,gain);
                edge[i].u=(100.5f+149*down[j])/256;
                edge[i].v=(68.5f+53*across[i])/256;
                if(j && i){
                    emit_film(f,prev[i-1],prev[i],edge[i-1]);
                    emit_film(f,edge[i-1],prev[i],edge[i]);
                }
            }
            for(int i=0;i<4;i++)prev[i]=edge[i];
        }
    }
    if(row[68]>10 && (id<800 || id>4650))spot313w(f,99,380,row+66,35,1.45f);
    for(int i=0;i<4;i++){
        const unsigned char *p=row+69+5*i;
        spot313w(f,352+p[0],175+p[1],p+2,5,.42f);
        spot313w(f,352+p[0],175+p[1],p+2,2.6f,1.f);
    }
}
