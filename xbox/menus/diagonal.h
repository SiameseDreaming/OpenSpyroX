#pragma once
/* Build-time of a level only. Borrow the empty floor index before indexFloor_actor.
 * Packed coordinates follow UnpackWorldCollisionTri in asm/text.s. */
typedef struct {int x,y,z;} GridPoint_ui;
static void unpack_ui(const uint32_t *w,GridPoint_ui v[3]){
    int x=w[0]&16383,y=w[1]&16383,z=w[2]&16383;
    v[0]=(GridPoint_ui){x,y,z};
    v[1]=(GridPoint_ui){x+((int32_t)(w[0]<<9)>>23),y+((int32_t)(w[1]<<9)>>23),z+(int)(w[2]>>16&255)};
    v[2]=(GridPoint_ui){x+((int32_t)w[0]>>23),y+((int32_t)w[1]>>23),z+(int)(w[2]>>24)};
}
static int area_ui(GridPoint_ui a,GridPoint_ui b,GridPoint_ui c){
    return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
}
static unsigned point_ui(GridPoint_ui p){
    return p.x*73856093u ^ p.y*19349663u ^ p.z*83492791u;
}
static unsigned bucket_ui(GridPoint_ui a,GridPoint_ui b,GridPoint_ui c){
    return (point_ui(a)^point_ui(b)^point_ui(c))&(Cells_actor-1);
}
static int same_ui(GridPoint_ui a,GridPoint_ui b){
    return a.x==b.x && a.y==b.y && a.z==b.z;
}
static int triangle_ui(const Floor_mesh *f,GridPoint_ui a,GridPoint_ui b,GridPoint_ui c){
    unsigned id=grid_actor.start[bucket_ui(a,b,c)];
    while(id){
        GridPoint_ui p[3];
        unpack_ui(f->faces+3*(id-1),p);
        for(unsigned j=0;j<3;j++)if(same_ui(a,p[j])){
            GridPoint_ui u=p[(j+1)%3],v=p[(j+2)%3];
            if((same_ui(b,u)&&same_ui(c,v))||(same_ui(b,v)&&same_ui(c,u)))return 1;
        }
        id=grid_actor.face[id-1];
    }
    return 0;
}
static GridPoint_ui gridPoint_ui(Cached_sky v){
    return (GridPoint_ui){v.a[0]/16,v.a[1]/16,v.a[2]/16};
}
static void normal_ui(Mesh_terrain *m,unsigned i,int sign){
    const float *a=m->v[i].a,*b=m->v[i+1].a,*c=m->v[i+2].a;
    float scale=1.f/256.f,n[3];
    for(unsigned l=0;l<3;l++){
        unsigned u=(l+1)%3,v=(l+2)%3;
        n[l]=sign*((b[u]-a[u])*(c[v]-a[v])-(b[v]-a[v])*(c[u]-a[u]));
        while(__builtin_fabsf(n[l]*scale)>32767.f)scale*=.5f;
    }
    for(unsigned l=0;l<3;l++)m->normal[i/3][l]=(int16_t)(n[l]*scale);
}
static int split_ui(Mesh_terrain *m,unsigned i,const Floor_mesh *f,unsigned flags){
    Cached_sky *v=m->v+i;
    GridPoint_ui a=gridPoint_ui(v[0]),b=gridPoint_ui(v[1]),c=gridPoint_ui(v[5]),d=gridPoint_ui(v[2]);
    int abc=area_ui(a,b,c),acd=area_ui(a,c,d),abd=area_ui(a,b,d),bcd=area_ui(b,c,d);
    if(!abc||!acd||!abd||!bcd || (abc<0)!=(acd<0) || (abc<0)!=(abd<0) || (abc<0)!=(bcd<0))return 0;
    int sign=(flags&4)?0:(flags&2)?1:-1;
    if(sign && (abc<0)==(sign>0))return 0;
    if((int64_t)abc*(d.z-a.z)+(int64_t)acd*(b.z-a.z)==(int64_t)abd*(c.z-a.z))return 0;
    if(!triangle_ui(f,a,b,c)||!triangle_ui(f,a,c,d)||
       triangle_ui(f,a,b,d)||triangle_ui(f,b,c,d))return 0;
    /* ABD, BDC -> ABC, ADC. Keep attributes attached to the same corners. */
    v[2]=v[5];v[3]=v[0];
    normal_ui(m,i,sign);normal_ui(m,i+3,-sign);
    return 1;
}
static unsigned matchFloors_ui(Mesh_terrain *m,const uint8_t *ram,const Floor_mesh *f){
    if(!f->count || f->count>32768 || !f->faces)return 0;
    memset(grid_actor.start,0,sizeof grid_actor.start);
    for(unsigned j=0;j<f->count;j++){
        GridPoint_ui p[3];
        unpack_ui(f->faces+3*j,p);
        if(area_ui(p[0],p[1],p[2])>=0)continue;
        unsigned k=bucket_ui(p[0],p[1],p[2]);
        grid_actor.face[j]=grid_actor.start[k];
        grid_actor.start[k]=j+1;
    }
    unsigned changed=0;
    const uint32_t *table=span_terrain(ram,*span_terrain(ram,0x800785a8,1),m->chunks);
    if(!table)return 0;
    for(unsigned k=0;k<m->chunks;k++){
        if(mask_world[k])continue;
        /* decode_terrain already validated the full span from this same snapshot. */
        const uint32_t *h=span_terrain(ram,table[k],7);
        if(!h)continue;
        unsigned desc=h[5],nf=desc>>16&255,off=7+(desc>>24)+(desc&255)+2*(desc>>8&255);
        if(!span_terrain(ram,table[k],off+4*nf))continue;
        unsigned i=m->bounds[k].start;
        for(unsigned j=0;j<nf;j++){
            const uint32_t *face=h+off+j*4;
            unsigned n=((face[0]^(face[0]>>8))&255)?6:3;
            if(i+n>m->bounds[k].end)break;
            if(n==6)changed+=split_ui(m,i,f,face[3]);
            i+=n;
        }
    }
    return changed;
}
