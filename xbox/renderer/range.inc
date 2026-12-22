static void range_camera(unsigned begin,unsigned end,const float *eye,const float *depth,int sky,int crossing){
    unsigned start=begin;

    for(unsigned i=begin;i<end;i+=3){
        const Cached_sky *v=cache_terrain->v+i;
        int reject=0;
        if(!sky && cull_camera){
            const int16_t *n=cache_terrain->normal[i/3];
            reject=n[0]*(eye[0]-v->a[0])+n[1]*(eye[1]-v->a[1])+n[2]*(eye[2]-v->a[2])<0;
        }
        // Chunks entirely ahead of the near plane still need their surviving triangles
        // kept in the static draw run. Only rejected or clipped faces split it.
        int shifted=!sky && !reject && shiftUV_pause(v);
        if(!reject && !crossing && !shifted)continue;
        if(!reject){
            float dist[3];
            for(unsigned j=0;j<3;j++){
                const float *a=v[j].a;
                dist[j]=depth[0]*a[0]+depth[1]*a[1]+depth[2]*a[2]+depth[3]-Near_terrain;
            }
            if(dist[0]>=0 && dist[1]>=0 && dist[2]>=0 && !shifted)continue;
            if(dist[0]>=0||dist[1]>=0||dist[2]>=0){
                if(room_sky(6)){
                    Vertex_terrain tri[3]={animatedVertex_pause(v),animatedVertex_pause(v+1),animatedVertex_pause(v+2)};
                    extra_camera+=clip_terrain(tri,dist,(Vertex_terrain *)(void *)(nativeV_world+base_camera+extra_camera));
                }
                else {telemetry_world[14]++;telemetry_world[8]++;}
            }
        }
        if(i>start){runs_mesh+=queue_model(start,i);drawn_camera+=(i-start)/3;}
        start=i+3;
    }
    if(end>start){runs_mesh+=queue_model(start,end);drawn_camera+=(end-start)/3;}
}

#ifdef SKY_RANGES_sky
static void skyRanges_sky(float m[5][4],const float *eye){
    const float lim[4]={-2,642,-2,482};
    for(unsigned i=0;i<nBlocks_sky;i++){
        const Block_uncapped *b=skyBlocks_sky+i;
        int kind=classify_uncapped(b,m,lim);
        if(kind==1){
            runs_mesh+=queue_model(b->first,b->first+b->n);
            drawn_camera+=b->n/3;
        }else if(kind==2)range_camera(b->first,b->first+b->n,eye,m[2],1,1);
    }
}
#endif
