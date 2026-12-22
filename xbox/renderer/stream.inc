// Recalculate a conservative bounding box against each clipping plane.
// Static bounding spheres cannot cull vertices that moved outside them.
static int animatedVisible_world(const Sample_world *s,unsigned i,float m[5][4]){
    const Track_world *t=s->track+i;
    unsigned outside=31;
    // Include all stationary corners as well as the animated prefix.
    unsigned id=t->id;
    if(!offsets_world[id])return 0;
    for(unsigned v=cache_terrain->bounds[id].start;v<cache_terrain->bounds[id].end && outside;v++){
        unsigned k=indices_world[offsets_world[id]-1+v-cache_terrain->bounds[id].start];
        const float *p=k<t->n?s->xyz[t->first+k]:cache_terrain->v[v].a;
        float z=dot_world(p,m[2])+m[2][3],x=dot_world(p,m[0])+m[0][3],y=dot_world(p,m[1])+m[1][3];
        outside&=(z<Near_terrain)|((x<0)<<1)|((x>640*z)<<2)|((y<0)<<3)|((y>480*z)<<4);
    }
    return !outside;
}
static void stream_world(float m[5][4]){

    const Sample_world *s=sampleDraw_world;
    for(unsigned i=0;i<s->count;i++){
        if(!(s->dirty&(1u<<i)))continue;
        unsigned id=s->track[i].id;
        if(zones_mesh && activeZone_mesh>=0 && !floorMap_mesh.visible[activeZone_mesh][id])continue;
        if(!animatedVisible_world(s,i,m))continue;
        unsigned limit=2*(cache_terrain->bounds[id].end-cache_terrain->bounds[id].start);
        if(!room_sky(limit)){telemetry_world[16]++;telemetry_world[8]++;continue;}
        unsigned before=telemetry_world[8];
        unsigned n=deform_world(cache_terrain,s,i,m[2],(Vertex_terrain *)(void *)(nativeV_world+base_camera+extra_camera),capacity_world-base_camera-extra_camera,&telemetry_world[8]);
        telemetry_world[16]+=telemetry_world[8]-before;
        extra_camera+=n;chunks_camera++;
        telemetry_world[6]+=n/3;
    }
    if(extra_camera>telemetry_world[10])telemetry_world[10]=extra_camera;
}
