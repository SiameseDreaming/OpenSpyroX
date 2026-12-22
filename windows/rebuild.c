/* Rebuild the small disc-dependent regions in the alpha executable.
 * Layout is specific to the verified USA disc and the pinned guest. */
#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include "layout.h"
#include "../xbox/assets/pack_assets.h"

enum { N=238, MODEL_RAM=0x1c5bb8, MODEL_DISC=0x7cb800 };
typedef int Pose[N][3];
static Pose idle, opened, closed;
static int (*vertex)[3];
static void record_vertex(unsigned offset, int *xyz){
    if(offset/4<N) memcpy(vertex[offset/4],xyz,3*sizeof(int));
}
#define BUILDER_POSE
#include "../xbox/assets/model.c"

static uint32_t word(const uint8_t *p){
    uint32_t x; memcpy(&x,p,4); return x;
}
static void store(uint8_t *p,uint32_t x){memcpy(p,&x,4);}
static void sector_bytes(const uint8_t *disc,unsigned pos,void *dst,unsigned size){
    uint8_t *p=dst;
    while(size){
        unsigned n=2048-pos%2048;
        if(n>size)n=size;
        memcpy(p,disc+2352*(pos/2048)+24+pos%2048,n);
        p+=n; pos+=n; size-=n;
    }
}
static void pose(const uint8_t *disc,const uint8_t *image,int anim,int frame,Pose dst){
    memset(ram,0,sizeof ram);
    memcpy(ram+0x6bbd4,image+TABLE_OFFSET,0x6fcf4-0x6bbd4);
    uint8_t *model=ram+MODEL_RAM;
    sector_bytes(disc,MODEL_DISC,model,0x30000);
    store(ram+0x76378,0x80000000+MODEL_RAM);
    unsigned data=MODEL_RAM+word(model+52);
    for(int k=0;k<=15;k++){
        if(k!=0 && k!=anim)continue;
        uint8_t *entry=model+56+4*k;
        uint8_t *a=model+word(entry);
        store(entry,0x80000000+(unsigned)(a-ram));
        for(int i=16;i<=24;i+=4)store(a+i,0x80000000+data+word(a+i));
        for(unsigned i=0;i<a[0];i++){
            uint8_t *p=a+36+i*4;
            uint32_t x=word(p);
            store(p,(x&0xffe00000)|(((x&0x1fffff)+data)>>1));
        }
    }
    ram[0x78a58+26]=anim;
    ram[0x78a58+32]=frame;
    vertex=dst;
    HaRegs regs={0};
    ha_RasterizeSpyroModel(&regs,0x80023ac4u);
}

/* Fit a rigid transform between skull anchors as in assets/mesh.py.
 * Jacobi diagonalization of the symmetric quaternion alignment matrix. */
static void align_pose(Pose src,const int *ids,int count){
    double x[3]={0},y[3]={0},h[3][3]={{0}};
    for(int i=0;i<count;i++)for(int j=0;j<3;j++){
        x[j]+=src[ids[i]][j]/(double)count;
        y[j]+=idle[ids[i]][j]/(double)count;
    }
    for(int i=0;i<count;i++)for(int j=0;j<3;j++)for(int k=0;k<3;k++)
        h[j][k]+=(src[ids[i]][j]-x[j])*(idle[ids[i]][k]-y[k]);
    double m[4][4]={{0}},v[4][4]={{0}};
    for(int i=0;i<4;i++)v[i][i]=1;
    for(int i=0;i<3;i++)m[0][0]+=h[i][i];
    for(int i=0;i<3;i++){
        int a=(i+1)%3,b=(i+2)%3;
        m[0][i+1]=m[i+1][0]=h[a][b]-h[b][a];
        for(int j=0;j<3;j++)m[i+1][j+1]=h[i][j]+h[j][i]-(i==j?m[0][0]:0);
    }
    for(int step=0;step<12;step++)for(int i=0;i<4;i++)for(int j=i+1;j<4;j++){
        if(fabs(m[i][j])<1e-10)continue;
        double angle=atan2(2*m[i][j],m[i][i]-m[j][j])/2;
        double c=cos(angle),s=sin(angle);
        for(int k=0;k<4;k++){
            double a=m[i][k],b=m[j][k];
            m[i][k]=a*c+b*s; m[j][k]=b*c-a*s;
        }
        for(int k=0;k<4;k++){
            double a=m[k][i],b=m[k][j];
            m[k][i]=a*c+b*s; m[k][j]=b*c-a*s;
            a=v[k][i]; b=v[k][j];
            v[k][i]=a*c+b*s; v[k][j]=b*c-a*s;
        }
    }
    int best=0;
    for(int i=1;i<4;i++)if(m[i][i]>m[best][best])best=i;
    double w=v[0][best],q[]={v[1][best],v[2][best],v[3][best]};
    for(int i=0;i<N;i++){
        double p[3],dot=0;
        for(int j=0;j<3;j++){p[j]=src[i][j]-x[j];dot+=q[j]*p[j];}
        for(int j=0;j<3;j++){
            int a=(j+1)%3,b=(j+2)%3;
            double r=(2*w*w-1)*p[j]+2*q[j]*dot+2*w*(q[a]*p[b]-q[b]*p[a]);
            src[i][j]=(int)nearbyint(r+y[j]-idle[i][j]);
        }
    }
}
static void shapes(const uint8_t *disc,uint8_t *image){
    pose(disc,image,0,0,idle);
    pose(disc,image,15,26,opened);
    pose(disc,image,1,2,closed);
    align_pose(opened,(int[]){107,127,147,176,184,172,192,206},8);
    align_pose(closed,(int[]){147,176,184,172,192,206,141,156,200,198},10);
    for(int i=0;i<N;i++){
        int *d=opened[i];
        int mouth=i>=100 && i<222 && d[0]*d[0]+d[1]*d[1]+d[2]*d[2]>=144;
        int lid=(i==100 || i==101 || (i>=104 && i<=109)) || (i>=125 && i<=128) || i==130 || i==138 ||
            i==158 || (i>=159 && i<=168) || i==214 || i==215 || (i>=218 && i<=221);
        for(int j=0;j<3;j++){
            int16_t pair[]={idle[i][j],mouth?d[j]:0};
            memcpy(image+MODEL_OFFSET+12*i+2*j,pair,2);
            memcpy(image+MODEL_OFFSET+12*i+2*j+6,pair+1,2);
            image[BLINK_OFFSET+3*i+j]=lid?closed[i][j]:0;
        }
    }
}

static unsigned spread(unsigned x){
    unsigned r=0;
    for(unsigned i=0;i<8;i++)r|=((x>>i)&1)<<(2*i);
    return r;
}
static int tile(const uint8_t *disc,uint16_t *tex,unsigned u,unsigned v,unsigned k){
    /* Logical offsets of the 16-colour CLUTs in the verified retail image. */
    static const unsigned palettes[][2]={
        {31423,533248},{31359,557792},{27517,549536},{27645,557728},
        {30975,541376},{31231,533152},{31679,533376},{31167,549600},
        {31295,557760},{31487,533280},{31039,541408},{31615,533344},
        {31551,533312},{30911,533216},{30847,533184},{31103,549568},{27581,541344}
    };
    unsigned offset=0;
    for(unsigned i=0;i<sizeof palettes/sizeof *palettes;i++)
        if(palettes[i][0]==k)offset=palettes[i][1];
    if(!offset)return 0;
    uint16_t pal[16];
    sector_bytes(disc,offset,pal,sizeof pal);
    for(unsigned y=v;y<v+32;y++){
        uint8_t row[16];
        sector_bytes(disc,(y<128?8731520:1975168)+1024*y+u/2,row,16);
        for(unsigned x=0;x<32;x++){
            unsigned c=pal[row[x/2]>>(4*(x%2))&15];
            tex[y*256+u+x]=(u==32 && v==64 && !c)?0:0x8000|((c&31)<<10)|(c&992)|((c>>10)&31);
        }
    }
    return 1;
}
static int surfaces(const uint8_t *disc,uint8_t *image){
    static uint16_t tex[65536];
    uint8_t seen[64]={0};
    uint8_t *model=ram+MODEL_RAM,*faces=model+word(model+52);
    uint8_t *colors=faces+0x1cf0;
    unsigned count=0;
    for(unsigned j=4;j<4+word(faces);){
        unsigned a=word(faces+j),b=word(faces+j+4),c=word(faces+j+8);
        unsigned ids[]={a>>22&511,a>>13&511,a>>4&511,c>>2&511};
        unsigned cols[]={b>>19&511,b>>10&511,b>>1&511,c>>11&511};
        uint8_t *uv=faces+j+8+4*(a>>31);
        for(unsigned n=0;n<((a>>31)?6:3);n++){
            unsigned i=(int[]){0,1,2,1,2,3}[n];
            unsigned t=word(uv+4*(i<3?i:2))>>(i==3?16:0);
            unsigned u=t&224,v=t>>8&224,key=v/4+u/32;
            if(!seen[key] && !tile(disc,tex,u,v,word(uv)>>16))return 0;
            seen[key]=1;
            if(count+6>CORNERS_SIZE || ids[i]>=N || cols[i]>=123)return 0;
            unsigned char *p=image+CORNERS_OFFSET+count;
            p[0]=ids[i];p[1]=t;p[2]=t>>8;memcpy(p+3,colors+4*cols[i],3);
            count+=6;
        }
        j+=20+4*(a>>31);
    }
    if(count!=CORNERS_SIZE)return 0;
    tex[0]=tex[1]=tex[256]=tex[257]=65535;
    for(int y=-16;y<48;y++)for(int x=-16;x<48;x++){
        int u=x<0?0:x>31?31:x,v=y<0?0:y>31?31:y;
        if(u>=8 && u<=23 && v>=7 && v<=27)v=v<=21?v+6:37-v;
        tex[(144+y)*256+16+x]=tex[(192+v)*256+96+u];
    }
    for(int side=0;side<2;side++)for(int y=-16;y<48;y++)for(int x=-16;x<48;x++){
        int u=x;
        if(y>=7 && y<=24 && x>=6 && x<=25){
            u=x+(side?-2:2);
            if(u<7)u=7;
            if(u>24)u=24;
        }
        if((y==28 || y==29) && x>=11 && x<=20)u=10;
        tex[(144+y)*256+80+side*64+x]=tex[(144+y)*256+16+u];
    }
    for(unsigned y=0;y<256;y++)for(unsigned x=0;x<256;x++){
        if((y<32 && x>=16 && x<224) || (y>=68 && y<122 && x>=100 && x<250))continue;
        memcpy(image+SKIN_OFFSET+2*(spread(x)+2*spread(y)),tex+256*y+x,2);
    }
    return 1;
}

/* Caller holds a read-only mapping of the hash-verified BIN. */
int reconstruct(const uint8_t *disc,uint8_t *image){
    unsigned count=0;
    uint8_t lanes[40];
    for(unsigned i=FIRST_PACK;i<LAST_PACK;i+=8){
        for(unsigned j=0;j<8;j++)memcpy(lanes+5*j,disc+2352*(i+j)+15,5);
        uint8_t *p=image+RUNS_OFFSET+count;
        if(count && !memcmp(p-40,lanes,40))continue;
        if(count+44>RUNS_SIZE)return 0;
        store(p,i); memcpy(p+4,lanes,40);count+=44;
    }
    shapes(disc,image);
    return count==RUNS_SIZE && surfaces(disc,image);
}
