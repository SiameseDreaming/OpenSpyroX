#include "../campaign/campaign.h"
/* The game supplies its actual 512-byte SC header and three 1536-byte
 * saves. Only this fixed Xbox profile can be written. No guest path is
 * ever passed to the filesystem. Worker and UI access it at separate parks. */
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#ifdef SAVE_HOST_live
#include <sys/stat.h>
#include <errno.h>
#include <unistd.h>
#define ROOT_live "UDATA"
#define SEP_live "/"
#else
#include "memory_memory_adapter.h"
#define ROOT_live "E:\\UDATA"
#define SEP_live "\\"
#endif
#define TITLE_live ROOT_live SEP_live "4F535059"
#define SAVE_live TITLE_live SEP_live "4F5350590001"
enum { PAYLOAD_live=0x1400, SLOT_live=0x600, HEADER_live=0x200 };
typedef struct {
    uint32_t magic,version,sequence,wide,detail;
    uint8_t game[PAYLOAD_live];
    uint32_t crc;
} Profile_live;
_Static_assert(sizeof(Profile_live)==5144,"profile layout");
static const char *const paths_live[2]={SAVE_live SEP_live "ProfileA.osv",SAVE_live SEP_live "ProfileB.osv"};
static Profile_live saved_game_live,pending_profile_live,check_profile_live;
static unsigned current_save_live,blocked_live,creating_live,metadata_live;
static unsigned commits_live,errors_live,recovered_live,icon_error_live;
static unsigned creates_live,tag_reads_live,writes_live,reads_live;
unsigned save_enabled_live;
static uint32_t crc_save_live(const Profile_live *v){
    uint32_t c=~0u;
    const uint8_t *p=(const uint8_t *)v;
    for(unsigned i=0;i<sizeof(*v)-4;i++){
        c^=p[i];
        for(unsigned j=0;j<8;j++)c=(c>>1)^(0xedb88320u & (0u-(c&1u)));
    }
    return ~c;
}
#include <stddef.h>
#include "../../build/upstream/include/save_game.h"
#include "../../build/upstream/include/level_id.h"
static int valid_game_live(const uint8_t *g){
    if(g[0]!='S' || g[1]!='C' || g[2]<0x11 || g[2]>0x13 || g[3]!=1)return 0;
    for(unsigned i=0;i<3;i++){
        const uint8_t *p=g+HEADER_live+i*SLOT_live;
        uint32_t sum=0,stored;
        for(unsigned k=0;k<0x58c;k++)sum+=p[k];
        memcpy(&stored,p+0x58c,4);
        if(sum!=stored)return 0;
        /* The title menu uses visited[0] to decide if a slot is populated.
         * Only populated slots supply a world sprite and a load destination. */
        unsigned id=p[offsetof(SaveGameBuffer,levelId)];
        if(p[offsetof(SaveGameBuffer,levelVisited)] &&
           (id<LEVEL_ARTISANS || id>LEVEL_GNASTYS_LOOT ||
            LEVEL_IN_WORLD(id)>LEVEL_FLIGHT_SLOT))return 0;
    }
    return 1;
}
static int save_dir_live(const char *path){
#ifdef SAVE_HOST_live
    struct stat st;
    return !mkdir(path,0700) || (!stat(path,&st) && S_ISDIR(st.st_mode));
#else
    if(CreateDirectoryA(path,NULL))return 1;
    DWORD attr=GetFileAttributesA(path);
    return attr!=INVALID_FILE_ATTRIBUTES && (attr&FILE_ATTRIBUTE_DIRECTORY);
#endif
}
/* Distinguish absence from errors. An unreadable save must never be
 * mistaken for an empty slot, even if the other generation is readable. */
static int exists_live(const char *path){
#ifdef SAVE_HOST_live
    struct stat st;
    if(!stat(path,&st))return 1;
    return errno==ENOENT?0:-1;
#else
    if(GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES)return 1;
    DWORD e=GetLastError();
    return e==ERROR_FILE_NOT_FOUND || e==ERROR_PATH_NOT_FOUND ? 0:-1;
#endif
}
static int write_save_live(const char *path,const void *p,unsigned n){
#ifdef SAVE_HOST_live
    FILE *f=fopen(path,"wb");
    if(!f)return 0;
    int ok=fwrite(p,1,n,f)==n && !fflush(f) && !fsync(fileno(f));
    return !fclose(f) && ok;
#else
    HANDLE f=CreateFileA(path,GENERIC_WRITE,0,NULL,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,NULL);
    if(f==INVALID_HANDLE_VALUE)return 0;
    DWORD bytes=0;
    IO_STATUS_BLOCK status;
    int ok=WriteFile(f,p,n,&bytes,NULL) && bytes==n && NT_SUCCESS(NtFlushBuffersFile(f,&status));
    return CloseHandle(f) && ok;
#endif
}
#define TITLE_META_live TITLE_live SEP_live "TitleMeta.xbx"
#define DASHBOARD_NAME_live "TitleName=Spyro the Dragon\r\n"
static unsigned encode_meta_live(uint16_t out[64],const char *text){
    unsigned n=1;
    out[0]=0xfeff;
    while(*text && n<64)out[n++]=(unsigned char)*text++;
    return *text?0:2*n;
}
static int meta_live(const char *path,const char *text){
    uint16_t out[64];
    unsigned bytes=encode_meta_live(out,text);
    return bytes && write_save_live(path,out,bytes);
}
/* Existing users need the new dashboard title even if they just load.
 * Only replace the exact metadata produced by the prior releases. Never
 * touch a profile generation, image or timestamp on a matching boot. */
static int migrate_title_live(void){
    if(!(save_enabled_live && !campaignState.active) || blocked_live || !saved_game_live.sequence)return 1;
    int present=exists_live(TITLE_META_live);
    if(present<0)return 0;
    if(present){
        uint16_t old[64],disk[64];
        unsigned bytes=encode_meta_live(old,"TitleName=OpenSpyro\r\n");
        FILE *f=fopen(TITLE_META_live,"rb");
        if(!f)return 0;
        unsigned n=fread(disk,1,sizeof disk,f);
        int err=ferror(f);
        if(fclose(f) || err)return 0;
        if(n && (n!=bytes || memcmp(disk,old,bytes)))return 1;
    }
    return meta_live(TITLE_META_live,DASHBOARD_NAME_live);
}
static int ensure_save_live(void){
    if(metadata_live)return 1;
    metadata_live=save_dir_live(ROOT_live) && save_dir_live(TITLE_live) && save_dir_live(SAVE_live) &&
        meta_live(TITLE_META_live,DASHBOARD_NAME_live) &&
        meta_live(SAVE_live SEP_live "SaveMeta.xbx","Name=Spyro the Dragon\r\n");
    return metadata_live;
}
/* One solid BC1 block per group of 4x4 pixels. Integer scaling preserves
 * the 16x16 first frame without filtering. PS1 palette index 0 is read
 * like every other entry, and colour word zero is transparent. */
static uint32_t xpr_live[2560];
static int icon_live(const uint8_t *g,unsigned log2size,const char *path){
    unsigned side=1u<<log2size,bytes=2048+side*side/2;
    memset(xpr_live,0,2048);
    xpr_live[0]=0x30525058;xpr_live[1]=bytes;xpr_live[2]=2048;xpr_live[3]=0x40001;
    xpr_live[6]=(log2size<<24)|(log2size<<20)|0x10c29;
    xpr_live[8]=UINT32_MAX;
    uint32_t *dst=xpr_live+512;
    for(unsigned y=0;y<side;y+=4)for(unsigned x=0;x<side;x+=4){
        unsigned pixel=(y*16/side)*16+x*16/side;
        unsigned index=(g[128+pixel/2]>>(4*(pixel&1)))&15u;
        uint16_t c;memcpy(&c,g+96+index*2,2);
        unsigned green=(c>>5)&31;
        unsigned rgb=((c&31)<<11)|(green<<6)|((green>>4)<<5)|((c>>10)&31);
        *dst++=rgb|(rgb<<16);
        *dst++=c?0:UINT32_MAX;
    }
    return write_save_live(path,xpr_live,bytes);
}
/* 0 absent, 1 verified, -1 damaged, -2 I/O failure or newer format. */
static int readPath_qa(const char *path,Profile_live *v){
    int present=exists_live(path);
    if(present<=0)return present? -2:0;
    FILE *f=fopen(path,"rb");
    if(!f)return -2;
    unsigned n=fread(v,1,sizeof *v,f);
    /* nxdk PDCLib treats another read after EOF as an I/O error.
     * Only full reads need a trailing-byte check. */
    int extra=n==sizeof *v ? fgetc(f) : EOF;
    int err=ferror(f);
    if(fclose(f) || err)return -2;
    if(n>=8 && (v->magic!=0x5950534f || v->version!=1))return -2;
    if(n!=sizeof *v || extra!=EOF || v->crc!=crc_save_live(v) || !v->sequence ||
       v->wide>1 || v->detail>4 || !valid_game_live(v->game))return -1;
    return 1;
}
static int read_save_live(unsigned slot,Profile_live *v){
    return readPath_qa(paths_live[slot],v);
}
static void load_profile_live(void){
    int a=read_save_live(0,&pending_profile_live),b=read_save_live(1,&check_profile_live);
    saved_game_live=(Profile_live){0};
    creating_live=metadata_live=recovered_live=0;
    blocked_live=a==-2 || b==-2 || (a!=1 && b!=1 && (a || b));
    if(a!=1 && b!=1)return;
    current_save_live=b==1 && (a!=1 || check_profile_live.sequence>pending_profile_live.sequence);
    saved_game_live=current_save_live?check_profile_live:pending_profile_live;
    recovered_live=a<0 || b<0;
    requested_live=saved_game_live.wide;detail_choice_live=saved_game_live.detail;
}
static int commit_live(void){
    if(blocked_live || !(save_enabled_live && !campaignState.active) || saved_game_live.sequence==UINT32_MAX ||
       !valid_game_live(pending_profile_live.game) || !ensure_save_live())return 0;
    unsigned slot=saved_game_live.sequence?current_save_live^1u:0;
    Profile_live *p=&pending_profile_live;
    p->magic=0x5950534f;p->version=1;p->sequence=saved_game_live.sequence+1;
    p->wide=requested_live;p->detail=detail_choice_live;p->crc=crc_save_live(p);
    if(!write_save_live(paths_live[slot],p,sizeof *p) || read_save_live(slot,&check_profile_live)!=1 ||
       memcmp(p,&check_profile_live,sizeof *p))return 0;
    int icons=!saved_game_live.sequence || icon_error_live || memcmp(saved_game_live.game,p->game,HEADER_live);
    saved_game_live=*p;current_save_live=slot;creating_live=0;++commits_live;
    /* Also repair metadata after a power loss between the verified save
     * and the two nonessential image writes. */
    if(!icons && (exists_live(SAVE_live SEP_live "SaveImage.xbx")!=1 ||
                  exists_live(TITLE_live SEP_live "TitleImage.xbx")!=1))icons=1;
    if(icons)icon_error_live=!icon_live(p->game,6,SAVE_live SEP_live "SaveImage.xbx") ||
        !icon_live(p->game,7,TITLE_live SEP_live "TitleImage.xbx");
    return 1;
}
static int active_profile_live(void){return (save_enabled_live && !campaignState.active) && saved_game_live.sequence;}
static int profile_settings_live(void){
    pending_profile_live=saved_game_live;
    int ok=commit_live();
    if(!ok)++errors_live;
    return ok;
}
unsigned save_call_live(unsigned op,unsigned chan,unsigned name,unsigned buf,unsigned ofs,unsigned size){
    if(!(save_enabled_live && !campaignState.active) || chan)return 1;
    if(blocked_live)return 2;
    if(op==1 || op==2)return 0;
    if(op==6)return 2; /* A format request must never erase the profile. */
    static const char expected[]="BASCUS-94228SPYRO";
    if(!name || !xbox_memory_guest_valid(name,sizeof expected) ||
       memcmp(xbox_memory_guest_checked(name,sizeof expected),expected,sizeof expected))return 5;
    if(op==5){
        ++creates_live;
        if(buf!=1)return 7;
        if(saved_game_live.sequence)return 6;
        if(!ensure_save_live()){++errors_live;return 2;}
        creating_live=1;return 0;
    }
    if((op!=3 && op!=4) || !size || ofs>=PAYLOAD_live || size>PAYLOAD_live-ofs ||
       !buf || !xbox_memory_guest_valid(buf,size))return 2;
    if(!saved_game_live.sequence && !(creating_live && op==4))return 5;
    uint8_t *ptr=xbox_memory_guest_checked(buf,size);
    if(op==3){
        if(!ofs && size==128)++tag_reads_live;
        else ++reads_live;
        memcpy(ptr,saved_game_live.game+ofs,size);return 0;
    }
    ++writes_live;
    if(!((creating_live && !ofs && size==PAYLOAD_live) ||
         (saved_game_live.sequence && size==SLOT_live && ofs>=HEADER_live && (ofs-HEADER_live)%SLOT_live==0)))return 2;
    pending_profile_live=saved_game_live;
    memcpy(pending_profile_live.game+ofs,ptr,size);
    if(!commit_live()){++errors_live;return 2;}
    return 0;
}
