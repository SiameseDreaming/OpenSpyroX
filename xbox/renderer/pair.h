#pragma once
#include <stdint.h>
#include <string.h>

enum Mode_mode { Normal_mode, Both_mode, Paced_mode, Raw_launch, ExtendedRaw_launch, Second_mode };
typedef struct {
    uint32_t tenths,seconds,flags,rows,errors,timeouts;
} Summary_mode;
static enum Mode_mode select_mode(int left,int right){
    return left?(right?ExtendedRaw_launch:Raw_launch):(right?Paced_mode:Both_mode);
}
static int raw_mode(enum Mode_mode mode){
    return mode==Raw_launch || mode==ExtendedRaw_launch || mode==Second_mode;
}
static int spin_mode(enum Mode_mode mode){
    return mode==Both_mode || mode==Paced_mode || mode==ExtendedRaw_launch;
}
static int advance_mode(enum Mode_mode mode,unsigned result,unsigned saved,unsigned attempted){
    return mode==Both_mode && result==1 && saved && !attempted;
}

#include <stdlib.h>
static enum Mode_mode benchmarkMode;
static Summary_mode paced_mode;
static unsigned pending_phase,failed_phase,bytes_phase;
static unsigned char *checkpoint_phase;
// One bitmap bit per 16-byte guest block. Nothing on disk, and no host
// pointers, GPU queues, worker stacks or scheduler structures are restored.
enum { Ram_phase=2097152, Map_phase=Ram_phase/128 };
static int nonzero_phase(const unsigned char *p){
    uint32_t a[4];memcpy(a,p,16);
    return (a[0]|a[1]|a[2]|a[3])!=0;
}
static int save_phase(const unsigned char *ram,unsigned availableKiB){
    if(checkpoint_phase || !ram)return 0;
    unsigned size=Map_phase;
    for(unsigned i=0;i<Ram_phase;i+=16)if(nonzero_phase(ram+i))size+=16;
    if(availableKiB<1024+(size+1023)/1024)return 0;
    unsigned char *data=malloc(size);
    if(!data)return 0;
    memset(data,0,Map_phase);
    unsigned pos=Map_phase;
    for(unsigned i=0;i<Ram_phase;i+=16)if(nonzero_phase(ram+i)){
        if(pos+16>size){free(data);return 0;}
        data[i>>7]|=1u<<((i>>4)&7);
        memcpy(data+pos,ram+i,16);pos+=16;
    }
    if(pos!=size){free(data);return 0;}
    checkpoint_phase=data;bytes_phase=size;
    return 1;
}
static void release_phase(void){
    free(checkpoint_phase);checkpoint_phase=NULL;
}
static int restore_phase(unsigned char *ram){
    if(!ram || !checkpoint_phase)return 0;
    unsigned pos=Map_phase;
    for(unsigned i=0;i<Map_phase;i++){
        unsigned bits=checkpoint_phase[i];
        while(bits){pos+=16;bits&=bits-1;}
    }
    if(pos!=bytes_phase)return 0;
    pos=Map_phase;
    for(unsigned i=0;i<Ram_phase;i+=16){
        if(checkpoint_phase[i>>7]&(1u<<((i>>4)&7))){
            memcpy(ram+i,checkpoint_phase+pos,16);pos+=16;
        }else memset(ram+i,0,16);
    }
    release_phase();
    return 1;
}
