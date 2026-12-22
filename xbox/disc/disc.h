/* Red Book CD-DA. Track bounds come from the actual TOC, never fixed LBAs. */
enum { SECTOR_disc=2352, FRAMES_disc=588, OUT_disc=640 };
enum Status_disc { WAIT_disc, OPEN_disc, EMPTY_disc, MOVING_disc, READ_disc, WRONG_disc,
                 ERROR_disc, READY_disc, DEVICE_disc, REMOVED_disc, PLAYERROR_disc, AUDIO_disc };
typedef struct { unsigned first,end; } Track_disc;
static inline int layout_disc(const unsigned char *toc,unsigned bytes,Track_disc *track){
    static const unsigned seconds[]={284,383,268,265,299,262,117,231,285,229,260,325};
    if(bytes<108 || toc[2]!=1 || toc[3]!=12 || (toc[0]*256u+toc[1])<106)return 0;
    unsigned last=0;
    Track_disc candidate={0};
    for(unsigned i=0;i<=12;i++){
        const unsigned char *p=toc+4+8*i;
        if(p[2]!=(i==12?0xaa:i+1) || (i<12 && (p[1]&4)) ||
           p[5]>=100 || p[6]>=60 || p[7]>=75)return 0;
        unsigned frame=(60*p[5]+p[6])*75+p[7];
        if(frame<150 || (i && frame<=last))return 0;
        if(i){
            int error=(int)(frame-last)-(int)seconds[i-1]*75;
            if(error < -375 || error > 375)return 0;
        }
        if(i==9)candidate.first=frame-150;
        if(i==10)candidate.end=frame-150;
        last=frame;
    }
    if(candidate.end-candidate.first<227*75)return 0;
    *track=candidate;
    return 1;
}
static inline enum Status_disc tray_disc(unsigned state){
    switch(state){
    case 0x10:return OPEN_disc;
    case 0x40:return EMPTY_disc;
    case 0x60:return READ_disc;
    default:return MOVING_disc;
    }
}
static inline int sample_disc(const unsigned char *p,int swap){
    return (int16_t)(p[swap]|(p[1-swap]<<8));
}
/* Select the smoother byte order on non-silent music. A byte-swapped
 * signal has large jumps even during a quiet attack. */
static inline int order_disc(const unsigned char *p){
    unsigned energy[2]={0},delta[2]={0};
    for(int s=0;s<2;s++){
        for(int i=4;i<SECTOR_disc;i+=2){
            int a=sample_disc(p+i,s),b=sample_disc(p+i-4,s);
            energy[s]+=abs(a);
            delta[s]+=abs(a-b);
        }
    }
    if(energy[0]<80000 || energy[1]<80000)return -1;
    return (uint64_t)delta[1]*energy[0]<(uint64_t)delta[0]*energy[1];
}
/* 588 stereo pairs -> 640 exactly. Carry the previous pair across
 * sectors. No per-block rounding or drift relative to AC97. */
static inline void convert_disc(const unsigned char *raw,int swap,int prev[2],int16_t *out){
    for(int j=0;j<OUT_disc;j++){
        int pos=j*147,index=pos/160,frac=pos%160;
        for(int ch=0;ch<2;ch++){
            const unsigned char *p=raw+index*4+2*ch;
            int a=index?sample_disc(p-4,swap):prev[ch];
            int b=sample_disc(p,swap);
            *out++=(int16_t)((a*(160-frac)+b*frac)/160);
        }
    }
    for(int ch=0;ch<2;ch++)prev[ch]=sample_disc(raw+SECTOR_disc-4+2*ch,swap);
}
