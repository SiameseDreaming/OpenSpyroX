#pragma once
#include <stdint.h>
#include <string.h>
/* A lab level replaces the parked draw list only. Everything downstream,
 * including the resident texture builder, uses the normal Xbox renderer. */
enum { LAB_BASELINE, LAB_CROWD, LAB_BOTS, LAB_TRIANGLES, LAB_QUADS, LAB_TEXTURES, LAB_CHURN, LAB_FILL, LAB_ALPHA,
       LAB_SWITCHES, LAB_MIXED, LAB_MESH, LAB_LEVELS, LAB_STEPS=9, LAB_TICKS=48, LAB_WARM=12, TOTAL=LAB_LEVELS*LAB_STEPS*LAB_TICKS };
typedef uint32_t Packet[32];
typedef struct {
    unsigned level,step,tick,load,count,actors,pairs,contacts,blends,build,limited;
} Scene;
typedef struct { int x,y,vx,vy; } Bot;
static Bot bots[1024];
static Packet model[512];
static unsigned faces;
static int left,top,extent;
static inline unsigned xy_bench(int x,int y){return (uint16_t)x|((unsigned)(uint16_t)y<<16);}
static inline int px_bench(unsigned v){return (int16_t)v;}
static inline int py_bench(unsigned v){return (int16_t)(v>>16);}

/* Keep one complete projected player pose, including UVs and draw order.
 * Reject unusually large/partial captures instead of truncating a model. */
static int snapshot_bench(Packet *src,unsigned n,const uint16_t tags[][4]){
    int right=-32768,bottom=-32768;
    left=top=32767;
    faces=0;
    for(unsigned i=0;i<n;i++){
        if((tags[i][0]>>12)!=4)continue;
        uint32_t *r=src[i];
        unsigned stride=(r[5]&4)?3:2,corners=(r[5]&8)?4:3;
        int flat=r[5]==0x20 && r[4]==4;
        if(faces==512 || (!flat && ((r[5]&~14u)!=0x30 || r[4]!=stride*corners)) ||
           r[17] || r[18]){faces=0;return 0;}
        memcpy(model[faces],r,sizeof(Packet));
        uint32_t *m=model[faces++];
        if(flat){
            m[4]=6;m[5]=0x30;
            m[25]=m[23];m[23]=m[22];
            m[24]=m[22]=m[20]&0xffffffu;
            m[20]=m[22]|0x30000000u;
        }
        for(unsigned j=0;j<corners;j++){
            unsigned *p=m+21+j*stride;
            int x=px_bench(*p)+(int16_t)m[10],y=py_bench(*p)+(int16_t)m[11];
            if(x<0 || x>511 || y<0 || y>239){faces=0;return 0;}
            *p=xy_bench(x,y);
            if(x<left)left=x;
            if(x>right)right=x;
            if(y<top)top=y;
            if(y>bottom)bottom=y;
        }
        m[6]=m[7]=m[10]=m[11]=0;m[8]=511;m[9]=239;
    }
    extent=right-left>bottom-top?right-left:bottom-top;
    if(faces<8 || extent<4)faces=0;
    return faces!=0;
}
static void polygon_bench(Packet r,unsigned id,unsigned op,int x,int y,int w,int h,
                       unsigned color,unsigned tile){
    memset(r,0,sizeof(Packet));
    unsigned stride=(op&4)?3:2,corners=(op&8)?4:3;
#ifdef LAB_RIGHT_PALETTES
    /* 32 distinct 16-colour palettes per row in the texture half.
     * Keep the 4-bit texture at x=512, y=0..15 separate from the palettes. */
    if(stride==3)tile=((16u+tile/32u)<<6)|32u|(tile&31u);
#endif
    r[0]=id;r[4]=stride*corners;r[5]=op;r[8]=511;r[9]=239;
    for(unsigned j=0;j<corners;j++){
        unsigned *p=r+20+j*stride;
        p[0]=color|(j?0:op<<24);
        p[1]=xy_bench(x+(j&1?w:0),y+(j&2?h:0));
        if(stride==3){
            unsigned uv=(j&1?15:0)|(j&2?15<<8:0);
            p[2]=uv|((j==0?tile:j==1?8u:0u)<<16);
        }
    }
}
static void simulate_bench(Scene *s,unsigned n){
    for(unsigned i=0;i<n;i++){
        Bot *b=bots+i;
        if(!s->tick)*b=(Bot){8+(int)(i*71%490),8+(int)(i*37%218),
                            i&1?1:-1,i&2?1:-1};
        b->x+=b->vx;b->y+=b->vy;
        if(b->x<=5 || b->x>=506)b->vx=-b->vx;
        if(b->y<=5 || b->y>=234)b->vy=-b->vy;
        for(unsigned j=0;j<i;j++){
            ++s->pairs;
            if((unsigned)(b->x-bots[j].x+6)<=12 && (unsigned)(b->y-bots[j].y+6)<=12){
                ++s->contacts;
                if(b->x>6 && b->x<505)b->vx=-b->vx;
            }
        }
    }
}
/* Rotating octahedra. Each object transforms six unique points, projects
 * in perspective and emits eight shaded triangles with no backface cull. */
static void mesh_bench(Packet *out,Scene *s,unsigned objects){
    static const int wave[16]={0,49,91,118,128,118,91,49,0,-49,-91,-118,-128,-118,-91,-49};
    for(unsigned i=0;i<objects;i++){
        int x=8+16*(i%32),y=8+16*(i/32%15);
        unsigned v[6]={xy_bench(x,y-7),xy_bench(x,y+7)};
        for(unsigned j=0;j<4;j++){
            unsigned a=(i+s->tick+j*4)&15;
            int z=384+wave[a],dx=wave[(a+4)&15];
            v[j+2]=xy_bench(x+18*dx/z,y+6*wave[a]/z);
        }
        for(unsigned j=0;j<8;j++){
            unsigned id=s->count++;
            unsigned color=0x482010+((i+j*19)&127)*0x010102u;
            polygon_bench(out[id],id,0x30,0,0,1,1,color,0);
            out[id][21]=v[j/4];out[id][23]=v[2+j%4];out[id][25]=v[2+(j+1)%4];
        }
    }
}
static Scene generate_bench(Packet *out,unsigned frame){
    Scene s={.level=frame/(LAB_STEPS*LAB_TICKS),.step=frame/LAB_TICKS%LAB_STEPS,.tick=frame%LAB_TICKS};
    unsigned k=1u<<s.step,n=0;
    switch(s.level){
    case LAB_MESH:
        s.load=s.actors=8*k;
        mesh_bench(out,&s,s.load);
        return s;
    case LAB_BASELINE: n=1;break;
    case LAB_CROWD:
        s.load=k;
        if(!faces){s.limited=2;n=1;break;}
        s.actors=k>X_capture_MAX_RECORDS/faces?X_capture_MAX_RECORDS/faces:k;
        s.limited=s.actors<k;
        for(unsigned a=0;a<s.actors;a++){
            unsigned cols=1;
            while(cols*cols<2*s.actors)cols++;
            int size=460/(int)cols;
            if(size>200)size=200;
            int x=3+(a%cols)*(512/cols),y=3+(a/cols)*(240/((s.actors+cols-1)/cols));
            int rowheight=240/(int)((s.actors+cols-1)/cols);
            if(size>rowheight-5)size=rowheight-5;
            for(unsigned f=0;f<faces;f++){
                uint32_t *r=out[s.count];
                memcpy(r,model[f],sizeof(Packet));r[0]=s.count++;
                s.blends+=(r[5]>>1)&1;
                for(unsigned j=21;j<20+r[4];j+=(r[5]&4)?3:2){
                    int u=(px_bench(r[j])-left)*size/extent,v=(py_bench(r[j])-top)*size/extent;
                    r[j]=xy_bench(x+u,y+v);
                }
            }
        }
        return s;
    case LAB_BOTS: s.actors=n=k*4;simulate_bench(&s,n);break;
    case LAB_TRIANGLES: case LAB_QUADS: n=k*64;break;
    case LAB_TEXTURES: case LAB_CHURN: n=1024;s.load=k*2;break;
    case LAB_FILL: case LAB_ALPHA: n=k;break;
    case LAB_SWITCHES: n=k*4;break;
    case LAB_MIXED: s.actors=k*2;simulate_bench(&s,s.actors);n=k*32;break;
    }
    if(!s.load)s.load=n;
    for(unsigned i=0;i<n;i++){
        int x=(i%64)*8,y=(i/64%30)*8,w=7,h=7;
        unsigned op=0x38,cl=0,color=0x403020u+((i*7919u)&0x7f7f7fu);
        switch(s.level){
        case LAB_BASELINE: x=16;y=8;w=480;h=224;break;
        case LAB_BOTS: x=bots[i].x-4;y=bots[i].y-4;break;
        case LAB_TRIANGLES: op=0x30;break;
        case LAB_TEXTURES: case LAB_CHURN:
            op=0x3c;cl=i%s.load+(s.level==LAB_CHURN?(s.tick%16)*512:0);
            color=0x808080;break;
        case LAB_ALPHA: op=0x3a; /* fall through */
        case LAB_FILL: x=1;y=1;w=509;h=237;break;
        case LAB_SWITCHES: op=i&1?0x3a:0x38;break;
        case LAB_MIXED:
            if(i<s.actors){x=bots[i].x-4;y=bots[i].y-4;}
            else if(i%8==0){op=0x3c;cl=(i/8)%(2*k);}
            else if(i%8==1)op=0x3a;
            else op=0x30;
            break;
        }
        polygon_bench(out[i],i,op,x,y,w,h,color,cl);
        s.blends+=(op>>1)&1;
    }
    s.count=n;
    return s;
}
