/* Centre crossings in the supplied 25 Hz film. The reflected teleprompter
 * continues scrolling even when the performer is holding his breath. */
static const struct {unsigned frame;const char *line;} cues313p[]={
    {662,"A HEART THATS FULL UP LIKE A LANDFILL"},
    {911,"A JOB THAT SLOWLY KILLS YOU"},
    {1074,"BRUISES THAT WONT HEAL"},
    {1320,"YOU LOOK SO TIRED UNHAPPY"},
    {1465,"BRING DOWN THE GOVERNMENT"},
    {1631,"THEY DONT"},
    {1700,"THEY DONT SPEAK FOR US"},
    {1935,"ILL TAKE A QUIET LIFE"},
    {2084,"A HANDSHAKE OF CARBON MONOXIDE"},
    {2239,"NO ALARMS AND NO SURPRISES"},
    {2394,"NO ALARMS AND NO SURPRISES"},
    {2545,"NO ALARMS AND NO SURPRISES"},
    {2694,"SILENT"},
    {2854,"SILENT"},
    {3018,"THIS IS MY FINAL FIT"},
    {3170,"MY FINAL BELLYACHE WITH"},
    {3334,"NO ALARMS AND NO SURPRISES"},
    {3484,"NO ALARMS AND NO SURPRISES"},
    {3636,"NO ALARMS AND NO SURPRISES"},
    {3860,"PLEASE"},
    {4398,"SUCH A PRETTY HOUSE"},
    {4552,"SUCH A PRETTY GARDEN"},
    {4612,"AND"},
    {4700,"NO ALARMS AND NO SURPRISES"},
    {4852,"NO ALARMS AND NO SURPRISES"},
    {5005,"NO ALARMS AND NO SURPRISES PLEASE"}
};
static void reflection_film(Film_film *f){
#ifdef FILM_LENS_soundtrack
    Drop313x drops[3];
    int countDrops=droplets313x(f,drops);
#endif
    for(unsigned row=0;row<sizeof cues313p/sizeof *cues313p;row++){
        float y=240+2.04f*(cues313p[row].frame-f->time*25);
        if(y<=0 || y>=480)continue;
        const char *line=cues313p[row].line;
        int count=0;
        while(line[count])count++;
        float strength=(.112f-.035f*f->light)*ease_film(y/44)*ease_film((480-y)/44);
        for(int i=0;i<count;i++){
            if(line[i]==' ')continue;
            unsigned cell=line[i]-'A';
            float offset=(count*.5f-i)*13.6f;
            Point_film q[4];
            for(int j=0;j<4;j++){
                float dx=offset-(j&1)*13.6f;
                float bend=1-.0000016f*dx*dx;
                float py=y+(y-240)*.0000012f*dx*dx+(j>>1)*19-9.5f;
                q[j]=pixel_film(f,320+dx*bend*f->aspect,py,.052f,0xe7efff,strength);
                q[j].u=(16.5f+16*(cell%13)+15*(j&1))/256;
                q[j].v=(.5f+16*(cell/13)+14*(j>>1))/256;
            }
#ifdef FILM_LENS_soundtrack
            if(countDrops && lensLetter_soundtrack(f,q,drops,countDrops))continue;
#endif
            emit_film(f,q[0],q[1],q[2]);emit_film(f,q[2],q[1],q[3]);
        }
    }
}
