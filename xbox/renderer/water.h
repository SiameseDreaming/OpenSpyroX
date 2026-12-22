#pragma once
#include "mesh.h"
typedef struct {unsigned id,kind;uint32_t words[42];} Tile_pause;
typedef struct {unsigned count,base,errors;Tile_pause tiles[16];} Water_pause;
static void load_pause(Water_pause *w,const uint8_t *ram){
    const uint32_t *world=span_terrain(ram,0x800785a8,9),*a=span_terrain(ram,0x80078560,4);
    w->count=w->errors=0;w->base=world[7];
    if(world[8]>128 || !span_terrain(ram,w->base,42*world[8])){w->errors++;return;}
    for(unsigned kind=0;kind<2;kind++,a+=2){
        if(!a[0])continue;
        const uint32_t *list=span_terrain(ram,a[1],a[0]);
        if(!list || a[0]>128){w->errors++;continue;}
        for(unsigned i=0;i<a[0];i++){
            const uint32_t *p=span_terrain(ram,list[i],2);
            if(!p){w->errors++;continue;}
            unsigned id=kind?p[1]&65535:p[1],j=0;
            while(j<w->count && w->tiles[j].id!=id)j++;
            if(id>=world[8] || j>=16){w->errors++;continue;}
            Tile_pause *t=w->tiles+j;
            if(j==w->count){
                w->count++;t->id=id;t->kind=0;
                memcpy(t->words,span_terrain(ram,w->base+168*id,42),168);
            }
            t->kind|=1u<<kind;
        }
    }
}
static unsigned dirty_pause(const Water_pause *w,const uint8_t *ram){
    unsigned mask=0;
    if(span_terrain(ram,0x800785a8,9)[7]!=w->base)return 0;
    for(unsigned i=0;i<w->count;i++){
        const Tile_pause *t=w->tiles+i;
        if(memcmp(t->words,span_terrain(ram,w->base+168*t->id,42),168))mask|=1u<<i;
    }
    return mask;
}
