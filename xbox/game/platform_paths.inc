#include "platform_tour.h"
TourData_live tour_data_live;
/* The pack was opened for the first time. No guest cache page is live yet.
 * Only read the track, never the text, sound banks or credits overlay. */
static int load_paths_live(FILE *f,Block_live *scratch){
    unsigned next=0,previous=UINT32_MAX;
    for(unsigned j=0;j<TOUR_PAGES_live;++j){
        unsigned count=route_live[j].count,lba=route_live[j].sector;
        if(!count || count>TOUR_KEYS_live-next || lba>=SECTORS_live)return 0;
        unsigned left=count*sizeof(TourKey_live);
        uint8_t *dst=(uint8_t *)(tour_data_live.key+next);
        for(unsigned i=0;left;++i){
            unsigned n=lba+i,page=n/16;
            if(n>=SECTORS_live)return 0;
            if(previous!=page){
                if(fseek(f,HEAD_live+page*BLOCK_live,SEEK_SET) ||
                   fread(scratch,BLOCK_live,1,f)!=1 || scratch->page!=page ||
                   check_live((const uint8_t *)scratch+256,BLOCK_live-256)!=scratch->checksum)return 0;
                previous=page;
            }
            unsigned off=i?0:12,bytes=2048-off;
            if(bytes>left)bytes=left;
            memcpy(dst,scratch->data[n%16]+off,bytes);
            dst+=bytes;left-=bytes;
        }
        unsigned hash=check_live(tour_data_live.key+next,count*sizeof(TourKey_live));
        if(hash!=route_live[j].hash)return 0;
        tour_data_live.page[j]=(TourPage_live){route_live[j].level,next,count,hash};
        next+=count;
    }
    return next==TOUR_KEYS_live;
}
