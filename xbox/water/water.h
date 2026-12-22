/* Timings from the 25 Hz reference, heights in the film's 480-line viewport.
 * The actor dips through a slowly rising surface and lifts his head on exit.
 * Match the lip, nose and eye crossings on the stationary dragon rig. */
static float water313n(float t){
    static const struct {float second,y;} cues[]={
        {73,515},{79,478},{90,473},{104,469},{115,449},{116.6f,444},
        {117.2f,430},{118.32f,354},{119.6f,265},{121,215},
        {124,94},{126,28},{128,-50},
        {173.6f,-50},{174.5f,0},{175,47},{175.48f,148},{175.76f,224},
        {176,325},{176.24f,405},{176.48f,439},{177,458},{178,472},
        {180.6f,485},{182,515}
    };
    const unsigned count=sizeof cues/sizeof *cues;
    if(t<=cues[0].second)return cues[0].y;
    for(unsigned i=1;i<count;i++){
        if(t<=cues[i].second){
            float frac=(t-cues[i-1].second)/(cues[i].second-cues[i-1].second);
            /* Monotone cubic interpolation keeps velocity continuous at each cue. */
            float dt=cues[i].second-cues[i-1].second;
            float delta=cues[i].y-cues[i-1].y;
            float before=i>1?dt*(cues[i-1].y-cues[i-2].y)/(cues[i-1].second-cues[i-2].second):0;
            float after=i+1<count?dt*(cues[i+1].y-cues[i].y)/(cues[i+1].second-cues[i].second):0;
            float left=before*delta>0?2*before*delta/(before+delta):0;
            float right=after*delta>0?2*after*delta/(after+delta):0;
            return cues[i-1].y+ease_film(frac)*delta+frac*(1-frac)*((1-frac)*left-frac*right);
        }
    }
    return 515;
}

static float jaw313m(float t,float vocal){
    if(t<117.4f || t>=181.7f)return vocal;
    if(t<117.68f)return vocal*(1-ease_film((t-117.4f)/.28f));
    if(t<=176.24f)return 0;
    /* The first intake settles back to closed lips before the big gasp. */
    float intake=.53f*ease_film((t-176.24f)/.88f)*(1-ease_film((t-177.42f)/.78f));
    float gasp=.88f*ease_film((t-178.4f)/.85f);
    float resume=ease_film((t-180.48f)/1.22f);
    return intake+gasp*(1-resume)+vocal*resume;
}
