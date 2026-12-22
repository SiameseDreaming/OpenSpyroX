/* The UI owns selection while the worker is parked. Only the real pause
 * update can consume a request. The original handler owns loading. */
static const char *const destinations_live[]={
    "Artisans","Stone Hill","Dark Hollow","Town Square","Toasty","Sunny Flight",
    "Peace Keepers","Dry Canyon","Cliff Town","Ice Cavern","Doctor Shemp","Night Flight",
    "Magic Crafters","Alpine Ridge","High Caves","Wizard Peak","Blowhard","Crystal Flight",
    "Beast Makers","Terrace Village","Misty Bog","Tree Tops","Metalhead","Wild Flight",
    "Dream Weavers","Dark Passage","Lofty Castle","Haunted Towers","Jacques","Icy Flight",
    "Gnorc Gnexus","Gnorc Cove","Twilight Harbor","Gnasty Gnorc","Gnasty's Loot"
};
typedef struct {
    unsigned open,index,previous,pending,block,pressed,world,requests,last;
} Picker_live;
static Picker_live picker_live;
static unsigned destination_live(unsigned index){
    return index<35?10*(1+index/6)+index%6:0;
}
static int pause_live(void){
    return title_pad.active && title_word(0x800757d8u)==2 &&
        !title_word(0x80075714u) && !title_word(0x800757c8u) &&
        !title_word(0x80075880u);
}
static unsigned pick_live(unsigned buttons,int click,int connected){
    Picker_live *p=&picker_live;
    unsigned input=buttons|(click?PAD_R3:0);
    unsigned edge=input&~p->previous;
    p->previous=input;
    if(!connected || !pause_live()){
        p->open=p->pending=0;
        if(!connected)p->block=1;
    }else if(!p->open && !p->pending && (edge&PAD_R3)){
        unsigned current=title_word(0x8007596cu)&65535;
        p->index=0;
        for(unsigned i=0;i<35;i++)if(destination_live(i)==current)p->index=i;
        p->open=1;
    }else if(p->open){
        if(edge&(PAD_CIRCLE|PAD_R3|PAD_START))p->open=0;
        else if(edge&PAD_CROSS){
            p->pending=destination_live(p->index);p->open=0;
        }else if(edge&PAD_LEFT)p->index=(p->index+34)%35;
        else if(edge&PAD_RIGHT)p->index=(p->index+1)%35;
        else if(edge&(PAD_UP|PAD_DOWN)){
            unsigned world=(p->index/6+(edge&PAD_DOWN?1:5))%6;
            unsigned slot=p->index%6;
            p->index=world*6+(world==5 && slot==5?4:slot);
        }
    }
    if(p->open || p->pending)p->block=1;
    if(p->block){
        if(!input && !p->open && !p->pending)p->block=0;
        return 0;
    }
    return buttons;
}
static void put_live(uint32_t addr,uint32_t v){memcpy(xbox_memory_guest_checked(addr,4),&v,4);}
int x_live_warp_begin(void){
    static const unsigned keys[]={PAD_CIRCLE,PAD_CROSS,PAD_SQUARE,PAD_TRIANGLE,PAD_RIGHT,PAD_DOWN};
    unsigned id=picker_live.pending;
    if(!id)return 0;
    if(!title_pad.connected || !pause_live() || id<10 || id>64 || id%10>5){
        picker_live.pending=0;return 0;
    }
    if(title_word(0x800758b8u)<5)return 0;
    picker_live.pending=0;
    picker_live.pressed=title_word(0x80077378u);
    picker_live.world=title_word(0x800758ecu);
    put_live(0x800758ecu,id/10);
    put_live(0x80077378u,keys[id%10]);
    picker_live.last=id;++picker_live.requests;
    return 1;
}
void x_live_warp_end(void){
    put_live(0x80077378u,picker_live.pressed);
    put_live(0x800758ecu,picker_live.world);
}
