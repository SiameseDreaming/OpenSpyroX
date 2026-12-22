/* The guest normally pulls grounded props towards the viewer so they
 * clear their supporting floor. From underneath, that puts them in front
 * of the ceiling. Adjust only the sort byte consumed by the draw pass. */
unsigned underside_live;
static unsigned eye_live[3];
void begin_depth_live(void){
    unsigned pitch=(title_word(0x80076e1cu)>>16)&4095u;
    underside_live=pitch>=3072 && pitch<4096 && !title_word(0x800757d8u);
    if(underside_live)
        for(unsigned i=0;i<3;i++)eye_live[i]=title_word(0x80076df8u+4*i);
}
unsigned prop_depth_live(unsigned actor,unsigned rotation){
    unsigned bias=rotation>>24;
    if(!underside_live || (bias!=2 && bias!=4) || (actor&3) ||
       actor<0x80000000u || actor>0x80200000u-0x58)return rotation;
    /* actor_type.h. Exclude HUD models, enemies, debris and effects. */
    unsigned min_height=1024;
    switch(title_word(actor+0x34)>>16){
    case 9: /* level exit */
    case 83:case 84:case 85:case 86:case 87: /* gems */
        break;
    /* The base still sorts through the ledge as the camera rises. Only
     * restore the normal floor bias when the eye reaches the base. */
    case 250: /* dragon statue */
    case 174:case 194:case 195:case 390:case 392:case 421:case 422: /* chests */
        min_height=1;
        break;
    default:return rotation;
    }
    /* Require an overhead prop, well inside the ordering table. Use
     * unsigned differences so malformed positions cannot overflow. */
    unsigned height=title_word(actor+20)-eye_live[2];
    if(height<min_height || height>16384 ||
       title_word(actor+12)-eye_live[0]+16384u>32768u ||
       title_word(actor+16)-eye_live[1]+16384u>32768u)return rotation;
    return (rotation&0xffffffu)|0xfe000000u; /* signed -2 */
}
