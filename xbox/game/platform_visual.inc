/* Passive benchmark observations. Index by existing route key, and export
 * only rows acknowledged by tour_sample_live. No guest or GPU writes. */
enum { HUB_KEYS_live=450, HUBS_live=3, PAIRS_live=10, SIGN_CAP_live=16, POINT_CAP_live=512 };
static const unsigned hub_pages_live[HUBS_live]={0,3,6};
static const unsigned pair_keys_live[PAIRS_live]={20,65,110,235,245,291,320,350,362,425};
typedef struct {
    unsigned nearest,far_active,far_queued;
    uint16_t letters;
    uint8_t signs,active,entered,updates,within1,within15,within2,within3,unmatched;
} SignRow_live;
typedef struct {
    unsigned sum;
    uint16_t points,matched,large,peak,zmin,zmax;
} MotionRow_live;
static SignRow_live sign_rows_live[HUBS_live][HUB_KEYS_live];
static MotionRow_live motion_rows_live[DETAIL_PAGES_live][PAIRS_live];
static struct {unsigned address,distance,prior,updated,mask;} signs_live[SIGN_CAP_live];
static struct {unsigned address,xy;uint16_t fx,fy;uint8_t path,used;} previous_xy_live[POINT_CAP_live];
static SignRow_live *hub_row_live;
static MotionRow_live *motion_row_live;
unsigned hub_probe_live,vertex_probe_live;
static unsigned visual_saved_live,sign_count_live,sign_base_live;
static void find_signs_live(unsigned base);

static void visual_begin_live(void){
    hub_probe_live=vertex_probe_live=0;
    if(short_live || tour_live.warm<TOUR_WARM_live || tour_live.issued>=HUB_KEYS_live)return;
    unsigned key=tour_live.issued;
    if(!extra_live()){
        for(unsigned h=0;h<HUBS_live;h++)if(tour_live.index==hub_pages_live[h]){
            hub_row_live=&sign_rows_live[h][key];
            *hub_row_live=(SignRow_live){0};
            unsigned base=title_word(0x80075828u);
            if(!key || base!=sign_base_live)find_signs_live(base);
            hub_row_live->signs=sign_count_live;
            for(unsigned i=0;i<sign_count_live;i++)signs_live[i].updated=0;
            hub_probe_live=1;
            return;
        }
    }else if(tour_live.index<TOUR_PAGES_live+DETAIL_PAGES_live){
        for(unsigned p=0;p<PAIRS_live;p++)if(key-pair_keys_live[p]<2u){
            vertex_probe_live=1+key-pair_keys_live[p];
            motion_row_live=&motion_rows_live[tour_live.index-TOUR_PAGES_live][p];
            if(vertex_probe_live==1){
                *motion_row_live=(MotionRow_live){0};
                memset(previous_xy_live,0,sizeof previous_xy_live);
            }
            return;
        }
    }
}
static int visual_ram_live(unsigned a,unsigned n){
    return !(a&3u) && a>=0x80000000u && a<=0x80200000u-n;
}
/* The actor update list depends on Spyro even in spectator mode. Find
 * loaded sign records once per hub, independently of that list. */
static void find_signs_live(unsigned base){
    sign_count_live=0;sign_base_live=base;
    for(unsigned i=0;i<1024;i++,base+=88){
        if(!visual_ram_live(base,88))break;
        unsigned mode=title_word(base+72)&255;
        if(mode==255)return;
        if(mode>=128 || (title_word(base+52)>>16)!=1)continue;
        if(sign_count_live==SIGN_CAP_live)break;
        signs_live[sign_count_live].address=base;
        signs_live[sign_count_live++].mask=0;
    }
    hub_row_live->unmatched=1;
    sign_count_live=0;
    sign_base_live=0;
}
/* Count actual game updates separately from camera-only predictions. */
void sign_probe_live(unsigned a,unsigned distance){
    if(!hub_probe_live)return;
    for(unsigned i=0;i<sign_count_live;i++)if(signs_live[i].address==a){
        if(signs_live[i].updated){hub_row_live->unmatched=1;return;}
        signs_live[i].updated=1;
        signs_live[i].distance=distance;
        signs_live[i].prior=title_word(a+72)&255;
        ++hub_row_live->updates;
        return;
    }
    hub_row_live->unmatched=1;
}
/* Mirror the 8-bit branch of ArcTan2 using the guest's angle thresholds.
 * No changes to GTE registers, the actor pool or the sign's mode. */
static unsigned facing_live(unsigned dx,unsigned dy,unsigned yaw){
    unsigned x=(int32_t)dx<0?0u-dx:dx,y=(int32_t)dy<0?0u-dy:dy;
    unsigned ma=x>y?x:y,mi=x>y?y:x,angle=0;
    if(ma){
        while(ma>=32768u){ma>>=1;mi>>=1;}
        unsigned ratio=(mi<<16)/ma;
        angle=ratio>>11;
        while(angle<32 && title_word(0x8006ce80u+angle*4)<ratio)++angle;
        if(y>x)angle=64-angle;
        if((int32_t)dx<0)angle=128-angle;
        if((int32_t)dy<0)angle=0u-angle;
    }
    unsigned delta=(yaw-angle)&255;
    if(delta>128)delta=256-delta;
    return delta<=56 || delta>71;
}
static void queued_signs_live(unsigned base,unsigned cap){
    SignRow_live *r=hub_row_live;
    for(unsigned i=0;i<cap;i++){
        unsigned a=title_word(base+4*i);
        if(!a)return;
        if(!visual_ram_live(a,88))continue;
        unsigned type=title_word(a+52)>>16;
        if(type<426 || type>451)continue;
        unsigned state=title_word(a);
        if(!visual_ram_live(state,8))continue;
        unsigned owner=title_word(state);
        for(unsigned k=0;k<r->signs;k++)if(signs_live[k].address==owner){
            ++r->letters;
            if(r->far_queued<signs_live[k].distance)r->far_queued=signs_live[k].distance;
            break;
        }
    }
    r->unmatched=1;
}
static void visual_entities_live(void){
    if(!hub_probe_live)return;
    SignRow_live *r=hub_row_live;
    unsigned cx=title_word(0x80076df8u),cy=title_word(0x80076dfcu);
    for(unsigned i=0;i<r->signs;i++){
        unsigned a=signs_live[i].address;
        if((title_word(a+52)>>16)!=1){r->unmatched=1;return;}
        unsigned dx=cx-title_word(a+12),dy=cy-title_word(a+16);
        unsigned x=(int32_t)dx<0?0u-dx:dx,y=(int32_t)dy<0?0u-dy:dy;
        unsigned distance=x>y?x+(3*y>>3):y+(3*x>>3);
        if(signs_live[i].updated && signs_live[i].distance!=distance)r->unmatched=1;
        signs_live[i].distance=distance;
        if(!i || distance<r->nearest)r->nearest=distance;
        unsigned bits=0;
        if(distance<36864 && facing_live(dx,dy,title_word(a+68)>>16)){
            for(unsigned m=0;m<4;m++){
                unsigned bit=1u<<m;
                unsigned radius=(signs_live[i].mask&bit)?12288u:11264u;
                if(distance<radius*(m==3?6u:2u+m)/2u)bits|=bit;
            }
        }
        signs_live[i].mask=bits;
        r->within1+=bits&1;r->within15+=(bits>>1)&1;
        r->within2+=(bits>>2)&1;r->within3+=bits>>3;
        if((title_word(a+72)&255)!=1)continue;
        ++r->active;
        r->entered+=signs_live[i].updated && !signs_live[i].prior;
        if(distance>r->far_active)r->far_active=distance;
    }
    if(!r->signs)return;
    queued_signs_live(0x8006fcf4u,0x2200/4);
    queued_signs_live(0x80071ef4u,128);
    queued_signs_live(0x800720f4u,256);
}
/* One actual RTPS result per packed terrain batch. The difference between
 * consecutive discarded fractions is the final rounding contribution to
 * apparent motion, in 1/65536 native screen pixel units. */
void projected_point_live(unsigned path,unsigned end,unsigned xy,unsigned z,unsigned fx,unsigned fy){
    if(!vertex_probe_live || !end)return;
    unsigned slot=((end>>2)*2654435761u)>>23;
    MotionRow_live *r=motion_row_live;
    if(vertex_probe_live==1){
        if(previous_xy_live[slot].address){
            if(previous_xy_live[slot].address==end && previous_xy_live[slot].path==path)
                previous_xy_live[slot].used=1;
            return;
        }
        previous_xy_live[slot].address=end;
        previous_xy_live[slot].path=path;
        previous_xy_live[slot].xy=xy;
        previous_xy_live[slot].fx=fx;
        previous_xy_live[slot].fy=fy;
        ++r->points;
        return;
    }
    if(previous_xy_live[slot].address!=end || previous_xy_live[slot].path!=path || previous_xy_live[slot].used)return;
    previous_xy_live[slot].used=1;
    /* Skip discontinuities and large projection changes. */
    unsigned old=previous_xy_live[slot].xy;
    if((xy&65535u)-(old&65535u)+32u>64u || (xy>>16)-(old>>16)+32u>64u)return;
    unsigned x=previous_xy_live[slot].fx,y=previous_xy_live[slot].fy;
    unsigned dx=x>fx?x-fx:fx-x,dy=y>fy?y-fy:fy-y;
    unsigned peak=dx>dy?dx:dy;
    r->sum+=dx+dy;
    r->large+=peak>=32768;
    if(peak>r->peak)r->peak=peak;
    if(!r->matched || z<r->zmin)r->zmin=z;
    if(z>r->zmax)r->zmax=z;
    ++r->matched;
}
#ifndef VISUAL_PATH_live
#define VISUAL_PATH_live "E:\\OpenSpyro_VISUAL.csv"
#endif
static void visual_save_live(void){
    if(!tour_enabled_live)return;
    FILE *f=fopen(VISUAL_PATH_live,"wb");
    if(!f)return;
    int ok=fputs("level,mode,key,frame,signs,active,entered,letters,nearest,far_active,far_queued,updates,within1,within15,within2,within3,unmatched,points,matched,delta_sum,delta_peak,half_pixel,z_min,z_max\n",f)>=0;
    for(unsigned h=0;ok && h<HUBS_live;h++){
        const TourPage_live *p=tour_data_live.page+hub_pages_live[h];
        for(unsigned k=0;ok && k<HUB_KEYS_live && p->first+k<tour_live.samples;k++){
            const SignRow_live *r=&sign_rows_live[h][k];
            ok=fprintf(f,"%u,0,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,%u,0,0,0,0,0,0,0\n",
                p->level,k,route_rows_live[p->first+k].frame,r->signs,r->active,r->entered,r->letters,
                r->nearest,r->far_active,r->far_queued,r->updates,r->within1,r->within15,r->within2,r->within3,r->unmatched)>=0;
        }
    }
    for(unsigned j=0;ok && j<DETAIL_PAGES_live;j++)for(unsigned i=0;ok && i<PAIRS_live;i++){
        unsigned k=pair_keys_live[i]+1,n=j*DETAIL_COUNT_live+k;
        if(n>=detail_count_live)break;
        const MotionRow_live *r=&motion_rows_live[j][i];
        ok=fprintf(f,"%u,%u,%u,%u,0,0,0,0,0,0,0,0,0,0,0,0,0,%u,%u,%u,%u,%u,%u,%u\n",
            tour_data_live.page[(j&1)?12:10].level,j/2,k,detail_rows_live[n].frame,r->points,
            r->matched,r->sum,r->peak,r->large,r->zmin,r->zmax)>=0;
    }
    visual_saved_live=fclose(f)==0 && ok;
}
