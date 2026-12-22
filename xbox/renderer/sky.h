#pragma once
#include "portal.h"
// Immutable sky faces are authored in spatial groups. Keep the GPU vertex
// order, but classify small groups before scanning any individual corners.
enum { Step_sky=72, Limit_sky=(Max_terrain+Step_sky-1)/Step_sky };
static Block_uncapped skyBlocks_sky[Limit_sky];
static unsigned nBlocks_sky;
static void buildSky_sky(const Mesh_terrain *m){
    nBlocks_sky=0;
    for(unsigned j=m->count;j<m->skyEnd;j+=Step_sky){
        Block_uncapped *b=skyBlocks_sky+nBlocks_sky++;
        b->first=j;b->n=m->skyEnd-j;
        if(b->n>Step_sky)b->n=Step_sky;
        for(int k=0;k<3;k++){
            float lo=m->v[j].a[k],hi=lo;
            for(unsigned i=1;i<b->n;i++){
                float x=m->v[j+i].a[k];
                if(x<lo)lo=x;
                if(x>hi)hi=x;
            }
            b->center[k]=(lo+hi)*.5f;
            b->extent[k]=(hi-lo)*.5f+1;
        }
    }
}
