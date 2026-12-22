/* Use the actual journal and validators with a small in-memory guest slot. */
#include <assert.h>
#include <string.h>
#include <stdio.h>
#define SAVE_HOST_live
static unsigned requested_live, detail_choice_live;
static unsigned char guest[0x600];
static int xbox_memory_guest_valid(unsigned addr,unsigned size){
    return addr==0x80010000 && size==sizeof guest;
}
static void *xbox_memory_guest_checked(unsigned addr,unsigned size){
    assert(xbox_memory_guest_valid(addr,size));
    return guest;
}
#include "../game/platform_save.inc"
#include "../persistence/profile.inc"

Campaign_campaign campaignState;
void encode_qa(void *vm,unsigned addr){
    memcpy(xbox_memory_guest_checked(addr,SLOT_live),vm,SLOT_live);
}
unsigned decode_qa(void *vm,unsigned addr){
    memcpy(vm,xbox_memory_guest_checked(addr,SLOT_live),SLOT_live);
    return 1;
}

int main(int argc,char **argv){
    Profile_live a,b;
    if(argc==3){
        assert(readPath_qa(argv[1],&a)==1 && a.sequence==1);
        assert(readPath_qa(argv[2],&b)==1 && b.sequence==2);
        assert(!memcmp(a.game,"SC\x11\x01QA",6));
        assert(!memcmp(a.game,b.game,HEADER_live+SLOT_live));
        assert(memcmp(a.game+HEADER_live+SLOT_live,b.game+HEADER_live+SLOT_live,SLOT_live));
        puts("PASS exported generations, profile CRCs and slot checksums");
        return 0;
    }
    assert(argc==1 && !exists_live(scratchProfiles[0]) && !exists_live(scratchProfiles[1]));
    unsigned char slot[SLOT_live]={0};
    unsigned top=0x80010000+sizeof guest;
    campaignState.active=1;
    save_enabled_live=1;
    assert(!profile_qa(slot,top,0));
    save_enabled_live=0;
    for(unsigned i=0;i<2;i++){
        assert(profile_qa(slot,top,0));
        slot[0]=i+1;
        slot[0x58c]=slot[0];
        assert(profile_qa(slot,top,1));
        assert(restored_qa==2 && prior_qa==(i ? 3u : 0u));
    }
    assert(readPath_qa(scratchProfiles[0],&a)==1);
    a.game[4]='X';
    a.crc=crc_save_live(&a);
    assert(write_save_live(scratchProfiles[0],&a,sizeof a));
    assert(!profile_qa(slot,top,1));
    assert(readPath_qa(scratchProfiles[0],&b)==1 && !memcmp(&a,&b,sizeof a));
    puts("PASS repeated QA restores, torn write recovery and foreign profile protection");
}
