#include "../renderer/project.h"
uint16_t projected_measure[3][4096];
// Worker only. The original packet_z is occupied by animation deltas.
extern unsigned enabled_world,padLayer_world,telemetry_world[28];
extern int glintDepth_world(unsigned,uint16_t *);
uint16_t modelZ_world[3][4096];
uint16_t capturedZ_world[PRECISION_SLOTS_live][4];
static int modelSlot_world(unsigned layer,unsigned xy){
    unsigned key=point_key_live(xy);
    if(!key)return -1;
    unsigned hash=(key*0x9e3779b1u)>>18;
    const ModelMap_live *m=precision_live.model+layer-PRIMARY_live;
    for(unsigned j=0;j<6;j++){
        unsigned k=(hash+j)&4095;
        if(m->points[k]>>10==key+m->generation)return k;
    }
    return -1;
}
void point_world(unsigned layer,unsigned xy,unsigned sz,unsigned shift){
    if(layer<PRIMARY_live||layer>PLAYER_live)return;
    int k=modelSlot_world(layer,xy);
    if(k<0)return;
    // Actor translations carry their model shift in control register 13.
    // Player transforms already use world units.
    if(layer==PLAYER_live)shift=0;
    unsigned d=shift<=6?(sz<<shift)>>2:0;
    // Checkpoint disks overlap grass. Keep the relief above the receiver
    // without pulling unrelated props through walls.
    if(layer==padLayer_world && d>88 && d<65535){d-=20;telemetry_world[9]++;}
    modelZ_world[layer-PRIMARY_live][k]=d<65535?d:0;
}
#include "../renderer/order.h"
extern unsigned overlayWord_pause;
uint32_t overlayBits_pause[512];
uint32_t actorShadow_pause[512],heroShadow_pause[512];
extern int actorDecal_pause(unsigned);
extern int shadowDepth_world(unsigned tag,uint16_t *out);
extern unsigned depthStats_world[6];
#include "stage.inc"
#include "../renderer/lock.inc"
static void freeze_world(unsigned id,const void *wire,unsigned op,unsigned addr){
    if(id>=PRECISION_SLOTS_live)return;
    unsigned layer=captured_layer_live(id);
    markShadow_pause(id,0);
    heroShadow_pause[id>>5]&=~(1u<<(id&31));
    gemFace_sample[id]=0;
    int slot_measure[4];
    uint16_t nativeZ[4]={0};
    unsigned offset=addr-precision_live.base;
    unsigned bit=1u<<(id&31);
    if(precision_live.ready && precision_live.base && offset<262144 && (offset>>2)>=overlayWord_pause)
        overlayBits_pause[id>>5]|=bit;
    else overlayBits_pause[id>>5]&=~bit;
    // The shadow source tag already supplies all three depths. Avoid
    // probing the actor map for a ground decal, even at a shared pixel.
    unsigned source=precision_live.ready && precision_live.base && offset<262144 && !(offset&3)?
        precision_live.sky_depth[offset>>2]:0;
    if(enabled_world && source>0x8000 && source<=0x8200 && actorDecal_pause(source) &&
       (op==0x36 || op==0x32) && layer!=TERRAIN_live && layer!=SKY_motion){
        uint16_t *out=capturedZ_world[id];
        memset(out,0,8);
        int kind=shadowDepth_world(source,out);
        if(kind==2){
            extern void receiverStep_pause(unsigned,uint16_t *);
            markShadow_pause(id,1);
            receiverStep_pause(source,precision_live.packet_z[id]);
            depthStats_world[1]++;
            if(id<Faces_measure){memset(faces_measure[id],0,sizeof faces_measure[id]);cause_sample[id]=0;}
            return;
        }
        if(kind==1){depthStats_world[1]++;return;}
    }
    unsigned tag=offset<262140 && !(offset&3)?precision_live.sky_depth[(offset>>2)+1]:0;
    unsigned owner=layer!=PLAYER_live && (tag&0xff00)==0xb000?tag&255:0;
    if(layer>=PRIMARY_live && layer<=PLAYER_live){
        if(id<Faces_measure)cause_sample[id]=0;
        unsigned step=op==0x20?1:(op&4)?3:2;
        for(unsigned j=0;j<((op&8)?4:3);j++){
#ifdef CAPTURE_MODEL_SLOT_measure
            int k=slots_measure[j];
#else
            int k=modelSlot_world(layer,xy_view(wire,1+j*step));
#endif
            slot_measure[j]=k;
            if(id<Faces_measure){
                unsigned q=precision_live.captured[id][j]&1023;
                unsigned resolved=enabled_world && k>=0?resolve_pause(layer,owner,k,xy_view(wire,1+j*step),
                    nativeZ+j,&precision_live.packet_z[id][j],&precision_live.captured[id][j]):0;
                if(enabled_world && layer==PLAYER_live && k<0)
                    resolved=recoverOuter_pause(xy_view(wire,1+j*step),nativeZ+j);
                faces_measure[id][j]=resolved?resolved:k>=0 && q?freezePoint_measure(layer,k,xy_view(wire,1+j*step)):0;
                if(!faces_measure[id][j] && !cause_sample[id]){
                    // First unresolved corner determines the polygon's reason.
                    cause_sample[id]=k<0?(point_key_live(xy_view(wire,1+j*step))?1:2):!q?3:4;
                }
            }
        }
        lock_sample(id,layer,slot_measure,(op&8)?4:3,op);
        (void)step;
    }
    if(!enabled_world)return;
    uint16_t *z=capturedZ_world[id];
    memset(z,0,8);
    if(layer==SKY_motion || layer==TERRAIN_live)return;
    unsigned slot=source;
    // The merged HUD chain is outside the distance bins. Screen text and
    // fades retain painter ordering even when classified as model packets.
    if((slot&0xffc0u)==8192u && layer==SPRITE_pacing){pickupFace_pause(id,slot&63,op,wire,z);return;}
    if((slot&0xe000u)==0xc000u && op==0x40){
        effect_pause[0]+=glintDepth_world(slot,z);
        return;
    }
    if((slot&0xc000u)==16384u){effect_pause[0]+=glintDepth_world(slot,z);return;}
    if(slot<=2 || (op&0xe0)!=0x20 || op==0x2a){
        if(layer>=PRIMARY_live && layer<=PLAYER_live)telemetry_world[slot<=2?25:26]++;
        depthStats_world[0]++;return;
    }
    if(slot&32768){
        int kind=shadowDepth_world(slot,z);
        if(kind)depthStats_world[1]++;
        markShadow_pause(id,kind==2);
        if(kind==1)heroShadow_pause[id>>5]|=1u<<(id&31);
        if(kind==2){
            extern void receiverStep_pause(unsigned,uint16_t *);
            receiverStep_pause(slot,precision_live.packet_z[id]);
        }
        return;
    }
    // One OT step is 128 world units. Actor/terrain depth uses quarters.
    // Distant objects are shifted past a reserved range in the sort table.
    unsigned bin=slot>=320?slot-64:slot;
    unsigned coarse=bin*32;
    if(layer<PRIMARY_live||layer>PLAYER_live){
        depthStats_world[layer==SPRITE_pacing?2:3]++;
        for(unsigned j=0;j<4;j++)z[j]=coarse;
        return;
    }

    unsigned count=(op&8)?4:3,known=0;
    for(unsigned j=0;j<count;j++){
        int k=slot_measure[j];
        unsigned d=nativeZ[j]?nativeZ[j]:k<0?0:modelZ_world[layer-PRIMARY_live][k];
        if(!d)continue;
        // Reject stale XY matches only when well outside the object's bin.
        unsigned diff=d>coarse?d-coarse:coarse-d;
        if(diff>512+coarse/3){depthStats_world[5]++;continue;}
        z[j]=d;known++;depthStats_world[4]++;
    }
    if(!known)for(unsigned j=0;j<count;j++)z[j]=coarse;
}
