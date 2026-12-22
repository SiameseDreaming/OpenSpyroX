/* These settings belong to this game session. */
unsigned graphics_precision;
static unsigned graphicsOpen_precision,graphicsRow239;
static int update239(w2c_spyro *instance,unsigned edge){
    if(!graphicsOpen_precision)return 0;
    if(WORD216(g_nGamestate)!=2 || WORD216(g_nPauseMenuSubstate)!=1){
        graphicsOpen_precision=0;
        return 0;
    }
    if(edge&(PAD_CIRCLE|PAD_TRIANGLE|PAD_START)){
        graphicsOpen_precision=0;
    }else if(edge&(PAD_UP|PAD_DOWN)){
        graphicsRow239=(graphicsRow239+((edge&PAD_UP)?4:1))%5;
        sound216(instance,0x2d);
        return 1;
    }else if(edge&(PAD_CROSS|PAD_LEFT|PAD_RIGHT)){
        if(!graphicsRow239){
            extern void change_detail_live(unsigned);
            change_detail_live(edge&PAD_LEFT);
        }else if(graphicsRow239==4){
            if(!(edge&PAD_CROSS))return 1;
            graphicsOpen_precision=0;
        }else{
            unsigned bit=1u<<(graphicsRow239-1);
            if(edge&PAD_LEFT)graphics_precision&=~bit;
            else if(edge&PAD_RIGHT)graphics_precision|=bit;
            else graphics_precision^=bit;
        }
    }else return 1;
    sound216(instance,0x2c);
    return 1;
}
static void draw239(w2c_spyro *instance,unsigned frame){
    extern unsigned detail_choice_live;
    static const char *const detail[]={"ORIGINAL","ENHANCED","HIGH","MAXIMUM","ADAPTIVE"};
    static const char *const name[]={"WORLD DETAIL","FLAME LIGHT","SPARX GLOW","SOFT SHADOW"};
    label216(instance,frame,"GRAPHICS",256,82,0);
    for(unsigned j=0;j<4;j++){
        const char *v=j?((graphics_precision&(1u<<(j-1)))?"ON":"OFF"):
                          detail[detail_choice_live<5?detail_choice_live:0];
        label216(instance,frame,name[j],196,113+21*j,j==graphicsRow239);
        label216(instance,frame,v,352,113+21*j,j==graphicsRow239);
    }
    label216(instance,frame,"DONE",256,198,graphicsRow239==4);
}
static void sources239(w2c_spyro *instance){
    Lighting_precision *s=&precision_live.lighting;
    s->mask=0;
    if(!(graphics_precision&3) || WORD216(g_nGamestate) || WORD216(g_nDemoMode))return;
    int16_t rot[9];
    int32_t eye[3],p[3];
    for(unsigned i=0;i<9;i++)rot[i]=(int16_t)READ216(i32_load16_s_default32,0x80076de4u+2*i);
    for(unsigned i=0;i<3;i++)eye[i]=(int32_t)READ216(i32_load_default32,0x80076df8u+4*i);
    if((graphics_precision&FIRE_precision) && READ216(i32_load8_u_default32,GOT216(g_bSpyroFlameActive))){
        /* Centre on the active ribbon tips, including frozen impact points. */
        int64_t sum[3]={0};
        unsigned count=0;
        for(unsigned i=0;i<8;i++){
            if(!READ216(i32_load8_u_default32,(u64)GOT216(g_abSpyroFlameSlotAge)+i) ||
               !READ216(i32_load8_u_default32,(u64)GOT216(g_abSpyroFlameSlotState)+i))continue;
            for(unsigned j=0;j<3;j++)sum[j]+=(int32_t)READ216(i32_load_default32,0x800787a0u+12*i+4*j);
            ++count;
        }
        if(count){
            for(unsigned j=0;j<3;j++)p[j]=(int32_t)(sum[j]/count);
            source_precision(s,0,rot,eye,p,0);
        }
    }
    if(graphics_precision&SPARX_precision){
        unsigned a=WORD216(g_pSparxActor),health=WORD216(g_nSparxHealth);
        if(a>=0x80000000u && a<=0x801fffa8u && !(a&3) && health && health<=3){
            for(unsigned j=0;j<3;j++)p[j]=(int32_t)READ216(i32_load_default32,(u64)a+12+4*j);
            source_precision(s,1,rot,eye,p,health);
        }
    }
}
static void shadow239(w2c_spyro *instance,unsigned first){
    unsigned end=WORD216(g_pPrimBufferWriteCursor);
    if(first<0x80200000u || end>0x80300000u || end<=first || end-first>16*40 ||
       (end-first)%40 || (first&3))return;
    for(unsigned a=first;a<end;a+=40){
        if(READ216(i32_load_default32,a+4)!=0xe1000640u ||
           READ216(i32_load_default32,a+16)!=0x32608080u ||
           READ216(i32_load_default32,a+24) || READ216(i32_load_default32,a+32))return;
    }
    int64_t dz=(int32_t)WORD216(g_nSpyroWorldPosZ)-(int64_t)(int32_t)WORD216(g_nSpyroGroundHeightZ);
    unsigned height=dz<=356?0:dz>4452?4096:(unsigned)(dz-356);
    unsigned spread=28+height/64,strength=204-height/24;
    unsigned colour=0x32000000u|((96*strength/256)<<16)|((128*strength/256)*257);
    for(unsigned a=first;a<end;a+=40){
        unsigned centre=READ216(i32_load_default32,a+20);
        WRITE216(i32_store_default32,a+16,colour);
        for(unsigned k=28;k<=36;k+=8){
            unsigned edge=READ216(i32_load_default32,a+k);
            WRITE216(i32_store_default32,a+k,rim_precision(centre,edge,spread));
        }
        ++precision_live.lighting.shadows;
    }
}
