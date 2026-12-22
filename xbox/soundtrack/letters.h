/* Subdivide only glyphs touching a live droplet. Displace UVs inside the
 * glyph cell, preserving its outside contour and the font atlas margins. */
#ifdef CHECK_POSE_film
static unsigned bent_soundtrack;
#endif
static int lensLetter_soundtrack(Film_film *f,Point_film *q,Drop313x *drops,int n){
    for(int d=0;d<n;d++){
        Drop313x p=drops[d];
        float cx=(p.x-320)/f->aspect, cy=p.y;
        if(cx<320*q[1].x/f->aspect-p.r || cx>320*q[0].x/f->aspect+p.r ||
           fabsf(cy-240*(1-q[0].y)-9.5f)>11+1.25f*p.r)continue;
        Point_film prev[5]={{0}};
        for(int j=0;j<=4;j++){
            Point_film row[5];
            for(int i=0;i<=4;i++){
                float u=i*.25f,v=j*.25f;
                Point_film a=q[0];
                a.x+=u*(q[1].x-q[0].x);
                a.y+=u*(q[1].y-q[0].y)+v*(q[2].y-q[0].y);
                float dx=320*a.x/f->aspect-cx,dy=240*(1-a.y)-cy;
                float k=.48f*ease_film(1-(dx*dx+.64f*dy*dy)/(p.r*p.r));
                a.u+=(q[1].u-q[0].u)*unit_film(u+k*dx/13.6f);
                a.v+=(q[2].v-q[0].v)*unit_film(v-k*dy/19);
#ifdef CHECK_POSE_film
                if(k>0 && i>0 && i<4 && j>0 && j<4)bent_soundtrack++;
#endif
                row[i]=a;
                if(i && j){
                    emit_film(f,prev[i-1],prev[i],row[i-1]);
                    emit_film(f,row[i-1],prev[i],row[i]);
                }
            }
            for(int i=0;i<5;i++)prev[i]=row[i];
        }
        return 1;
    }
    return 0;
}
