#pragma once
// Indices are local to one producer and one frame. A packet's source
// range narrows a shared screen coordinate to the actual actor.
typedef struct {
    int16_t x,y; // displacement from guest XY, in 1/256 pixels
    uint16_t depth,link,delta;
    uint8_t owner,matched;
} Vertex_pause;
typedef struct {
    Vertex_pause vertices[2048];
    uint16_t head[4096];
    uint16_t base_dual[128];
    unsigned start[128],actors,count,current;
} Geometry_pause;
extern Geometry_pause geo_pause[3];
// A corner outside the guest coordinate key can still belong to a visible
// triangle. Preserve its exact signed XY for the player only.
typedef struct { unsigned xy; int16_t x,y; uint16_t depth,state; } Outer_pause;
extern Outer_pause outer_pause[128];
static inline unsigned outerHash_pause(unsigned xy){
    return ((xy^(xy>>16))*2654435761u)>>25;
}
static inline void outside_pause(unsigned xy,int x,int y,unsigned depth){
    unsigned h=outerHash_pause(xy);
    for(unsigned i=0;i<4;i++){
        Outer_pause *p=&outer_pause[(h+i)&127];
        if(!p->state){*p=(Outer_pause){xy,x,y,depth,1};return;}
        if(p->xy==xy){
            if(p->depth!=depth || p->x!=x || p->y!=y)p->state=2;
            return;
        }
    }
}

static inline unsigned owner_pause(const Geometry_pause *g,unsigned src){
    unsigned lo=0,hi=g->actors;
    while(lo<hi){
        unsigned mid=(lo+hi)/2;
        if(g->start[mid]<=src)lo=mid+1;else hi=mid;
    }
    return lo;
}
static inline void actorRange_pause(Geometry_pause *g,unsigned start){
    if(g->actors>=128 || start-0x80200000u>=0x100000u ||
       (g->actors && start<g->start[g->actors-1])){g->current=0;return;}
    g->base_dual[g->actors]=g->count;
    g->start[g->actors++]=start;
    g->current=g->actors;
}
