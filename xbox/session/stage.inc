#include "../renderer/actor.h"
Shift_render frozen_render[Points_measure+1];
unsigned sharedCorners_render;
uint8_t cause_sample[Faces_measure];
uint16_t faces_measure[Faces_measure][4];
Projected_measure positions_measure[Points_measure+1];
unsigned actorReuse_measure,actorNew_measure;
static uint16_t recent_measure[4096];
static void resetPool_measure(void){
    if(actorNew_measure)memset(frozen_render+1,0,actorNew_measure*sizeof *frozen_render);
    actorReuse_measure=actorNew_measure=0;
    memset(recent_measure,0,sizeof recent_measure);
}
// Slot numbers repeat between actors and layers. Compare both coordinates
// before sharing. Never expose the mutable transform table to the UI.
static unsigned freezePoint_measure(unsigned layer,unsigned k,unsigned xy){
    unsigned frac=projected_measure[layer-PRIMARY_live][k];
    Projected_measure p={(int16_t)xy*256+(int)(frac&255)-128,(int16_t)(xy>>16)*256+(int)(frac>>8)-128};
    unsigned id=recent_measure[k];
    if(id && !frozen_render[id].x && !frozen_render[id].y && positions_measure[id].x==p.x && positions_measure[id].y==p.y){
        actorReuse_measure++;return id;
    }
    if(actorNew_measure==Points_measure)return 0;
    positions_measure[++actorNew_measure]=p;
    return recent_measure[k]=actorNew_measure;
}
#include "../renderer/geometry.h"
unsigned modelStats_pause[5],reject_pause[5],outerRecovered_pause;
static unsigned recoverOuter_pause(unsigned xy,uint16_t *depth){
    if(point_key_live(xy))return 0;
    unsigned h=outerHash_pause(xy);
    for(unsigned i=0;i<4;i++){
        const Outer_pause *p=&outer_pause[(h+i)&127];
        if(!p->state)break;
        if(p->xy==xy && p->state==1 && actorNew_measure<Points_measure){
            *depth=p->depth;
            positions_measure[++actorNew_measure]=(Projected_measure){(int16_t)xy*256+p->x,(int16_t)(xy>>16)*256+p->y};
            outerRecovered_pause++;
            return actorNew_measure;
        }
    }
    return 0;
}
// Resolve only within the originating model. A shared screen pixel can
// represent several local vertices. Keep seams together for a shallow
// cluster, and reject unrelated surfaces separated in depth.
static unsigned resolve_pause(unsigned layer,unsigned owner,unsigned k,unsigned xy,
                            uint16_t *z,uint16_t *delta,uint16_t *packed){
    Geometry_pause *g=geo_pause+layer-PRIMARY_live;
    if(!g->count){reject_pause[0]++;return 0;}
    // With no source range, accept only a unique producer at this slot.
    // A collision between two actors must never borrow either one's motion.
    unsigned infer=!owner && layer!=PLAYER_live;
    int x=0,y=0;
    int dx=0,dy=0;
    unsigned samples=0,maxScale=1;
    int mx_render=0,my_render=0;unsigned tracked_render=0;
    unsigned n=0,lo=65535,hi=0,sum=0,steps=0;
    const Vertex_pause *first=NULL;
    unsigned head=g->head[k];
    const Vertex_pause *top=head && head<=g->count?g->vertices+head-1:NULL;
    // Uncontested vertices require no depth range scan or averaging.
    if(top && !top->link && top->depth && (infer || top->owner==owner)){
        first=top;x=top->x;y=top->y;sum=lo=hi=top->depth;n=1;
    }else for(unsigned link=head;link && link<=g->count;){
        if(++steps>128){reject_pause[1]++;return 0;}
        const Vertex_pause *v=g->vertices+link-1;
        if(v->link>=link){reject_pause[1]++;return 0;}
        link=v->link;
        if(!v->depth)continue;
        if(infer){
            if(!first)owner=v->owner;
            else if(owner!=v->owner){reject_pause[2]++;modelStats_pause[3]++;return 0;}
        }else if(v->owner!=owner)continue;
        if(!first)first=v;
        if(lo>v->depth)lo=v->depth;
        if(hi<v->depth)hi=v->depth;
        if(v->matched==16 && layer!=PLAYER_live){
            Shift_render d=shifts_render[layer-PRIMARY_live][v-g->vertices];
            mx_render+=d.x;my_render+=d.y;tracked_render++;
        }
        // Convert ordinary actor deltas back into common quarter-pixel
        // units before combining a shallow seam. Scale 16 is cinematic.
        if(layer!=PLAYER_live && v->matched && v->matched<=8){
            dx+=(int8_t)v->delta*v->matched;
            dy+=(int8_t)(v->delta>>8)*v->matched;
            if(v->matched>maxScale)maxScale=v->matched;
            samples++;
        }
        sum+=v->depth;x+=v->x;y+=v->y;n++;
    }
    if(!n || hi-lo>32+lo/8){reject_pause[n?4:3]++;modelStats_pause[3]++;return 0;}
    unsigned id=recent_measure[k];
    if(n>1){x/=(int)n;y/=(int)n;}
    Projected_measure p={(int16_t)xy*256+x,(int16_t)(xy>>16)*256+y};
    Shift_render motion={0};
    // The endpoint averages the same owner's shallow cluster. Use that
    // same set for the midpoint so shared corners don't snap to integer XY.
    int script_render=first->matched==16 && layer!=PLAYER_live &&
        !precision_live.motion.disabled_native && (n==1 || tracked_render==n);
    if(script_render){
        if(n==1)motion=shifts_render[layer-PRIMARY_live][first-g->vertices];
        else {
            motion=(Shift_render){mx_render/(int)n,my_render/(int)n};
            sharedCorners_render++;
        }
    }
    if(id && positions_measure[id].x==p.x && positions_measure[id].y==p.y &&
       frozen_render[id].x==motion.x && frozen_render[id].y==motion.y)actorReuse_measure++;
    else {
        if(actorNew_measure==Points_measure)return 0;
        recent_measure[k]=id=++actorNew_measure;
        positions_measure[id]=p;
        frozen_render[id]=motion;
    }
    *z=n==1?sum:sum/n;
    if(script_render){
        *delta=0;
    }else if(n>1 && layer!=PLAYER_live){
        // Never pick an arbitrary member of a shared cluster. If a vertex
        // lacks history, keep the packet's validated fallback unchanged.
        if(samples==n && !precision_live.motion.disabled_native){
            int divisor=(int)(n*maxScale);
            dx=(dx+(dx<0?-divisor/2:divisor/2))/divisor;
            dy=(dy+(dy<0?-divisor/2:divisor/2))/divisor;
            *delta=(uint8_t)dx|((unsigned)(uint8_t)dy<<8);
            unsigned bits=maxScale==8?0xc00u:maxScale==4?0x400u:maxScale==2?0x800u:0;
            *packed=(*packed&~0xc00u)|bits;
            modelStats_pause[4]++;
        }
    }else if(first->matched && first->matched!=16 && (first->matched==1 || (n==1 && !infer)) && !precision_live.motion.disabled_native){
        *delta=first->delta;
        *packed&=~0xc00u;
        if(first->matched==2)*packed|=0x800;
        if(first->matched==4)*packed|=0x400;
        if(first->matched==8)*packed|=0xc00;
        modelStats_pause[4]++;
    }
    modelStats_pause[layer==PLAYER_live]++;
    modelStats_pause[2]+=!(*packed&1023);
    return id;
}
