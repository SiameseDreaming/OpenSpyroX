/* Xbox_file exclusively owns these read-only streams. Increase PDCLib's
 * read-ahead before first I/O. Leave positioning and EOF to stdio. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
unsigned buffered_live,requests_live,hits_live;
unsigned slow_sector_live,slow_other_live,peak_sector_live,peak_other_live;
static void read_time_live(unsigned len,uint64_t cycles){
    unsigned us=(unsigned)(cycles/733u);
    unsigned *peak=len==2352?&peak_sector_live:&peak_other_live;
    if(us>*peak)*peak=us;
    if(us>=16000){
        if(len==2352)++slow_sector_live;
        else ++slow_other_live;
    }
}
static void disc_buffer_live(FILE *file,const char *name){
    const char *ext=strrchr(name,'.');
    if(!file || !ext || strlen(ext)!=4 ||
       (ext[1]!='b' && ext[1]!='B') || (ext[2]!='i' && ext[2]!='I') ||
       (ext[3]!='n' && ext[3]!='N'))return;
    if(setvbuf(file,NULL,_IOFBF,16384)==0)++buffered_live;
}
