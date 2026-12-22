#include "disc.h"
/* Synchronous requests belong exclusively to the reader thread. The
 * controller and render loop never issue device requests. */
static unsigned status_disc,stop_disc;
static unsigned char sector_disc[4096] __attribute__((aligned(4096)));
static unsigned state_disc(void){return __atomic_load_n(&status_disc,__ATOMIC_ACQUIRE);}
static void notify_disc(unsigned state){__atomic_store_n(&status_disc,state,__ATOMIC_RELEASE);}
static unsigned quitting_disc(void){return __atomic_load_n(&stop_disc,__ATOMIC_ACQUIRE);}
static int open_disc(HANDLE *device){
    ANSI_STRING path;
    OBJECT_ATTRIBUTES attributes;
    IO_STATUS_BLOCK io;
    RtlInitAnsiString(&path,"\\Device\\Cdrom0");
    InitializeObjectAttributes(&attributes,&path,OBJ_CASE_INSENSITIVE,NULL,NULL);
    return NT_SUCCESS(NtOpenFile(device,GENERIC_READ|SYNCHRONIZE|FILE_READ_ATTRIBUTES,
        &attributes,&io,FILE_SHARE_READ,FILE_NON_DIRECTORY_FILE|FILE_SYNCHRONOUS_IO_NONALERT));
}
static unsigned request_disc(HANDLE h,unsigned code,void *in,unsigned size,unsigned bytes){
    IO_STATUS_BLOCK io={0};
    NTSTATUS result=NtDeviceIoControlFile(h,NULL,NULL,NULL,&io,code,in,size,sector_disc,bytes);
    if(!NT_SUCCESS(result) || result==0x103 || !NT_SUCCESS(io.Status))return 0;
    return io.Information;
}
static int media_disc(ULONG serial){
    ULONG tray=0,change=0;
    return NT_SUCCESS(HalReadSMCTrayState(&tray,&change)) &&
           tray_disc(tray)==READ_disc && serial==change;
}
static int readSector_disc(HANDLE h,unsigned lba,ULONG serial){
    struct { int64_t offset; uint32_t sectors,mode; } req={(int64_t)lba*2048,1,2};
    for(unsigned i=0;i<3 && !quitting_disc();i++){
        if(request_disc(h,0x2403e,&req,sizeof req,SECTOR_disc)==SECTOR_disc)return 1;
        if(!media_disc(serial))break;
        SDL_Delay(20);
    }
    return 0;
}
static void stream_disc(HANDLE h,Track_disc track,ULONG serial){
    int16_t pcm[OUT_disc*2];
    int prev[2]={0},swap=-1;
    unsigned offset=0,total=length_film()*1920u;
    unsigned blocks=(total+BLOCK_film-1)/BLOCK_film+DEVICE_film;
    unsigned lba=track.first;
    for(unsigned head=0;head<blocks;head++){
        while(head-__atomic_load_n(&song_film.tail,__ATOMIC_ACQUIRE)>=QUEUE_film){
            if(quitting_disc())return;
            SDL_Delay(3);
        }
        if(quitting_disc())return;
        if(!(head%5) && !media_disc(serial)){notify_disc(REMOVED_disc);return;}
        int16_t *dst=(int16_t*)page_soundtrack(head);
        unsigned used=0;
        while(used<BLOCK_film){
            unsigned pos=head*BLOCK_film+used;
            if(pos>=total){memset(dst+2*used,0,(BLOCK_film-used)*4);break;}
            if(!offset){
                if(lba>=track.end || !readSector_disc(h,lba,serial)){
                    notify_disc(media_disc(serial)?ERROR_disc:REMOVED_disc);return;
                }
                lba++;
                if(swap<0)swap=order_disc(sector_disc);
                if(swap<0){
                    if(lba-track.first>=225){notify_disc(ERROR_disc);return;}
                    memset(pcm,0,sizeof pcm);
                }else convert_disc(sector_disc,swap,prev,pcm);
            }
            unsigned n=OUT_disc-offset;
            if(n>BLOCK_film-used)n=BLOCK_film-used;
            if(n>total-pos)n=total-pos;
            memcpy(dst+2*used,pcm+2*offset,n*4);
            used+=n;
            offset=(offset+n)%OUT_disc;
        }
        __asm__ __volatile__("sfence" ::: "memory");
        __atomic_store_n(&song_film.head,head+1,__ATOMIC_RELEASE);
        if(head+1==QUEUE_film)notify_disc(READY_disc);
    }
}
static int SDLCALL reader_disc(void *unused){
    (void)unused;
    ULONG prior=0;
    unsigned tried=0;
    while(!quitting_disc()){
        ULONG tray=0,serial=0;
        if(!NT_SUCCESS(HalReadSMCTrayState(&tray,&serial))){notify_disc(DEVICE_disc);return 1;}
        enum Status_disc state=tray_disc(tray);
        if(state!=READ_disc){notify_disc(state);tried=0;}
        else if(!tried || prior!=serial){
            prior=serial;tried=1;notify_disc(READ_disc);
            for(int retry=0;retry<4 && !quitting_disc();retry++){
                HANDLE drive=NULL;
                if(!media_disc(serial)){tried=0;break;}
                if(open_disc(&drive)){
                    unsigned bytes=request_disc(drive,0x24000,NULL,0,804);
                    if(bytes>=4 && bytes<=804){
                        Track_disc track;
                        if(layout_disc(sector_disc,bytes,&track)){
                            stream_disc(drive,track,serial);
                            NtClose(drive);
                            if(state_disc()==READY_disc || quitting_disc())return 0;
                            /* A failure before prefill can be retried after
                             * eject. Never reset a ring already in use. */
                            if(song_film.head>=QUEUE_film)return 0;
                            song_film.head=0;
                            break;
                        }
                        NtClose(drive);notify_disc(WRONG_disc);break;
                    }
                    NtClose(drive);
                }
                if(retry==3)notify_disc(ERROR_disc);
                else SDL_Delay(150);
            }
        }
        SDL_Delay(80);
    }
    return 0;
}
