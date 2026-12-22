/* Only the disposable campaign calls this. Never use a player path, card
 * command, dashboard metadata or a buffer read from an untrusted file as
 * guest input. Compare readback with this run's serializer output first. */
extern void encode_qa(void *,unsigned);
extern unsigned decode_qa(void *,unsigned);
static Profile_live test_qa,readback_qa;
static unsigned char backup_qa[SLOT_live];
unsigned restored_qa,prior_qa;
static const char *const scratchProfiles[2]={
#ifdef SAVE_HOST_live
    "QAA.tmp","QAB.tmp"
#else
    "D:\\QAA.tmp","D:\\QAB.tmp"
#endif
};
static int checkDisk_qa(void *vm,unsigned addr,unsigned char *buf){
    Profile_live *p=&test_qa;
    unsigned char *latest=p->game+HEADER_live+SLOT_live;
    encode_qa(vm,addr);
    memcpy(latest,buf,SLOT_live);
    if(!valid_game_live(p->game))return 0;
    for(unsigned j=0;j<2;j++){
        int status=readPath_qa(scratchProfiles[j],&readback_qa);
        if(status==-2 || (status==1 && memcmp(readback_qa.game+4,p->game+4,5)))return 0;
        if(status==1)prior_qa|=1u<<j;
    }
    /* Retain the first generation while simulating a torn second write. */
    unsigned char saved[SLOT_live];
    memcpy(saved,latest,SLOT_live);
    memset(latest,0,SLOT_live);
    p->sequence=1;p->crc=crc_save_live(p);
    if(!write_save_live(scratchProfiles[0],p,sizeof *p) ||
       !write_save_live(scratchProfiles[1],p,sizeof *p/2) ||
       readPath_qa(scratchProfiles[1],&readback_qa)!=-1 ||
       readPath_qa(scratchProfiles[0],&readback_qa)!=1 || memcmp(p,&readback_qa,sizeof *p))return 0;
    memcpy(buf,readback_qa.game+HEADER_live,SLOT_live);
    if(!decode_qa(vm,addr))return 0;
    encode_qa(vm,addr);
    if(memcmp(buf,p->game+HEADER_live,SLOT_live))return 0;
    restored_qa=1;
    memcpy(latest,saved,SLOT_live);
    p->sequence=2;p->crc=crc_save_live(p);
    if(!write_save_live(scratchProfiles[1],p,sizeof *p) ||
       readPath_qa(scratchProfiles[1],&readback_qa)!=1 || memcmp(p,&readback_qa,sizeof *p))return 0;
    memcpy(buf,readback_qa.game+HEADER_live+SLOT_live,SLOT_live);
    if(!decode_qa(vm,addr))return 0;
    encode_qa(vm,addr);
    if(memcmp(buf,latest,SLOT_live))return 0;
    restored_qa=2;
    return 1;
}
int profile_qa(void *vm,unsigned top,int final){
    if(!campaignState.active || campaignState.late || save_enabled_live || commits_live ||
       top<0x80010000u+SLOT_live || top>0x80200000u || (top&3) ||
       !xbox_memory_guest_valid(top-SLOT_live,SLOT_live))return 0;
    unsigned addr=top-SLOT_live;
    unsigned char *buf=xbox_memory_guest_checked(addr,SLOT_live);
    memcpy(backup_qa,buf,SLOT_live);
    int ok;
    if(!final){
        test_qa.magic=0x5950534f;test_qa.version=1;
        memcpy(test_qa.game,"SC\x11\x01QA312",9);
        encode_qa(vm,addr);
        memcpy(test_qa.game+HEADER_live,buf,SLOT_live);
        ok=valid_game_live(test_qa.game);
    }else ok=checkDisk_qa(vm,addr,buf);
    memcpy(buf,backup_qa,SLOT_live);
    return ok;
}
