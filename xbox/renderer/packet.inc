#include "geometry.h"
static inline void tagPacket_dual(unsigned src,unsigned pos,unsigned words,int single){
    Precision_live *p=&precision_live;
    if(!enabled_world || pos>65534 || words>65534-pos || words>255)return;
    // Consume the OT span even for an empty or sky packet.
    unsigned remaining=left_world;
    unsigned slot=tag_world(src,words);
    // LinkOTPrimitives appends the overlay after the last world bin.
    // pos indexes the copied chain, including the two-word packet header.
    if(remaining && !left_world)overlayWord_pause=pos+2+words;
    if(words>=4 && words<=12){unsigned gem=pickupTag_pause(src);if(gem){slot=gem;p->ot[pos+2]=SPRITE_pacing;}}
    if(!words || p->ot[pos+2]==SKY_motion)return;
    if(p->ot[pos+2]==SPRITE_pacing && src>=p->motion.sprite_lo && src<p->motion.sprite_hi &&
       (p->motion.sprites.state==11 || p->motion.sprites.state==12))slot=0;
    // Guest ordering-table payloads are usually 6, 8, 9 or 12 words.
    uint16_t *to=p->sky_depth+pos+2;
    // Single polygons have one opcode. Preserve all tags on compound
    // chains, which the guest can dispatch at multiple internal offsets.
    if(single){
        to[0]=slot;to[1]=slot;to[2]=slot;
    }else switch(words){
        case 6:for(unsigned j=0;j<6;j++)to[j]=slot;break;
        case 8:for(unsigned j=0;j<8;j++)to[j]=slot;break;
        case 9:for(unsigned j=0;j<9;j++)to[j]=slot;break;
        case 12:for(unsigned j=0;j<12;j++)to[j]=slot;break;
        default:for(unsigned j=0;j<words;j++)to[j]=slot;
    }
    // The first XY word is never a command. Keep the original bin on the opcode.
    unsigned layer=p->ot[pos+2];
    if(words>=4 && (layer==PRIMARY_live || layer==SECONDARY_live)){
        // Sequential packets often belong to the same actor. Revalidate
        // both ends against this frame's ranges before skipping the search.
        static unsigned recentOwner[2];
        unsigned l=layer-PRIMARY_live;
        const Geometry_pause *g=geo_pause+l;
        unsigned owner=recentOwner[l];
        if(!owner || owner>g->actors || src<g->start[owner-1] ||
            (owner<g->actors && src>=g->start[owner]))
            owner=recentOwner[l]=owner_pause(g,src);
        if(owner){to[1]=0xb000|owner;to[2]=(src-g->start[owner-1])>>2;}
    }
}
void packet_world(unsigned src,unsigned pos,unsigned words){
    tagPacket_dual(src,pos,words,0);
}
