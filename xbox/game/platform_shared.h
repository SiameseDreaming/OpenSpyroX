#pragma once
/* Only unresolved terrain corners enter the frame-local dictionary.
 * Gather before publishing so a later, contradictory face can veto
 * a proposal. Never feed an estimate into another estimate. */
typedef struct { unsigned xy; uint16_t lo,hi,minZ,maxZ; int16_t firstX,firstY,sumX,sumY; unsigned mask; } Shared_precision;
static Shared_precision shared_precision[4096];
/* Reset only the 512-byte occupancy map. A slot is cleared before
 * first use, including discarded proposals with no depth or votes. */
static unsigned live_tour[128];
static Shared_precision *corner_precision(unsigned xy,int create){
    unsigned slot=(xy*2654435761u)>>20;
    for(unsigned i=0;i<6;i++){
        unsigned index=(slot+i)&4095;
        unsigned bit=1u<<(index&31);
        Shared_precision *p=shared_precision+index;
        if(!(live_tour[index>>5]&bit)){
            if(!create)return NULL;
            live_tour[index>>5]|=bit;
            *p=(Shared_precision){.xy=xy};
            return p;
        }
        if(!p->lo && !p->mask){
            if(!create)return NULL;
            p->xy=xy;
            return p;
        }
        if(p->xy==xy)return p;
    }
    return NULL;
}
/* On a planar rectangular patch the camera-space diagonals bisect
 * each other. Projected depths are proportional to the areas opposite
 * each corner. Require two measured depths and a well-sized convex face. */
static __attribute__((noinline)) int patch_precision(const uint32_t *r,const uint16_t *z,unsigned out[4]){
    int x[4],y[4],u[4],v[4],area[4];
    for(unsigned i=0;i<4;i++){
        unsigned xy=r[21+3*i],uv=r[22+3*i];
        if(!point_key_live(xy))return 0;
        x[i]=(int16_t)xy;y[i]=(int16_t)(xy>>16);u[i]=uv&255;v[i]=(uv>>8)&255;
    }
    if(u[0]+u[3]!=u[1]+u[2] || v[0]+v[3]!=v[1]+v[2] ||
       (u[1]-u[0])*(v[2]-v[0])==(u[2]-u[0])*(v[1]-v[0]))return 0;
    unsigned anchor=4;
    for(unsigned i=0;i<4;i++){
        unsigned a=i^1,b=i^2,c=i^3;
        int d=(x[a]-x[c])*(y[b]-y[c])-(x[b]-x[c])*(y[a]-y[c]);
        if(i==1 || i==2)d=-d;
        if((d>-512 && d<512) || (i && (d<0)!=(area[0]<0)))return 0;
        area[i]=d;
        if(z[i] && (anchor==4 || z[i]>z[anchor]))anchor=i;
    }
    if(anchor==4)return 0;
    float scale=(float)z[anchor]/area[anchor];
    for(unsigned i=0;i<4;i++){
        float guess=area[i]*scale;
        if(guess<171 || guess>65534 || guess*3<z[anchor] || guess>3*z[anchor])return 0;
        out[i]=(unsigned)(guess+.5f);
        int err=(int)out[i]-z[i];
        if(z[i] && (err*32>z[i] || -err*32>z[i]))return 0;
    }
    return 1;
}
/* Four 16x16 subtiles can share a generated centre which was never
 * projected. Reconstruct camera-space X,Y,Z from each quadrant's three
 * measured corners. Move the centre only with four consistent votes. */
static __attribute__((noinline)) void centreVote_precision(Shared_precision *p,const uint32_t *r,const uint16_t *z,unsigned k){
    unsigned a=k^1,b=k^2,c=k^3;
    int depth=z[a]+z[b]-z[c];
    if(depth<64 || depth>65534)return;
    int dx[2];
    for(unsigned axis=0;axis<2;axis++){
        int uv[4],x[4];
        for(unsigned i=0;i<4;i++){
            uv[i]=(r[22+3*i]>>(8*axis))&255;
            x[i]=(int16_t)(r[21+3*i]>>(16*axis));
            if(x[i]<=-1024 || x[i]>=1023)return;
        }
        int step=1<<axis;
        if(uv[step]!=uv[0]+15 || uv[step^3]!=uv[0] || uv[3]!=uv[step] ||
           (uv[0]&31)!=((k&step)?0:16))return;
        int delta=z[a]*(x[a]-x[k])+z[b]*(x[b]-x[k])-z[c]*(x[c]-x[k]);
        if(delta>48*depth || delta< -48*depth)return;
        dx[axis]=delta*16/depth;
    }
    if(p->mask&(1u<<k))p->mask|=16;
    if(p->mask && (dx[0]-p->firstX>64 || dx[0]-p->firstX< -64 ||
                   dx[1]-p->firstY>64 || dx[1]-p->firstY< -64))p->mask|=16;
    if(!p->mask){p->firstX=dx[0];p->firstY=dx[1];}
    if(p->mask&16)return;
    p->mask|=1u<<k;
    p->sumX+=dx[0];p->sumY+=dx[1];
    if(!p->minZ || depth<p->minZ)p->minZ=depth;
    if(depth>p->maxZ)p->maxZ=depth;
}
static inline int centreReady_precision(const Shared_precision *p){
    return p && p->mask==15 && (p->maxZ-p->minZ)*32<=p->minZ;
}
static int propose_precision(const uint32_t *r){
    unsigned id=r[0],op=r[5],stride=op==0x20?1:(op&4)?3:2,n=(op&8)?4:3;
    unsigned private=precision_live.private_precision[id];
    uint16_t *z=precision_live.packet_z[id];
    /* A presentation retry can gather the same packet again. Do not
     * count a centre from the last submission as a measured corner. */
    if(op==0x3c && ((precision_live.captured[id][0]|precision_live.captured[id][1]|
                     precision_live.captured[id][2]|precision_live.captured[id][3])&0x400))
    for(unsigned j=0;j<4;j++){
        if(precision_live.captured[id][j]&0x400){
            precision_live.captured[id][j]&=~0x400u;
            z[j]=0;
        }
    }
    if(!private && z[0] && z[1] && z[2] && (n==3 || z[3]))return 0;
    unsigned low=65535,high=0,known=0;
    for(unsigned j=0;j<n;j++)if(z[j] && j+1!=private){
        if(z[j]<low)low=z[j];
        if(z[j]>high)high=z[j];
        ++known;
    }
    /* A face with fewer than two anchors cannot propose a planar
     * or centre correction. Leave its corners eligible for later votes.
     * A private recovered depth can still contribute by itself. */
    if(!private && known<2)return 1;
    unsigned patch[4]={0};
    int planar=op==0x3c && !private && known>=2 && low>=171 && high<65535 &&
               patch_precision(r,z,patch);
    for(unsigned j=0;j<n;j++)if(!z[j] || j+1==private){
        unsigned xy=r[21+j*stride],guess=planar?patch[j]:z[j];
        int centre=op==0x3c && known==3 && low>=64 && high<65535 && high<=4*low;
        int close=known>=2 && low>=171 && high<65535 && (high-low)*16<=low;
        if(!guess && !centre && !close)continue;
        Shared_precision *p=corner_precision(xy,1);
        if(!p)continue;
        if(centre)
            centreVote_precision(p,r,z,j);
        if(!guess){
            if(!close)continue;
            guess=(low+high+1)/2;
        }
        if(!p->lo || guess<p->lo)p->lo=guess;
        if(guess>p->hi)p->hi=guess;
    }
    return 1;
}
static void resolve_precision(const uint32_t *r){
    unsigned id=r[0],op=r[5],stride=op==0x20?1:(op&4)?3:2,n=(op&8)?4:3;
    uint16_t *z=precision_live.packet_z[id];
    unsigned private=precision_live.private_precision[id];
    for(unsigned j=0;j<n;j++)if(!z[j] || j+1==private){
        Shared_precision *p=corner_precision(r[21+j*stride],0);
        if(op==0x3c && centreReady_precision(p)){
            z[j]=(p->minZ+p->maxZ+1)/2;
            precision_live.captured[id][j]|=0x400;
            ++precision_live.shared_precision;
        }else if(p && p->lo && (p->hi-p->lo)*16<=p->lo){
            z[j]=(p->lo+p->hi+1)/2;
            ++precision_live.shared_precision;
        }else{
            z[j]=0;
            if(p)++precision_live.conflict_precision;
        }
    }
}

static unsigned char resolve_tour[X_capture_MAX_RECORDS];
void gather_tour(unsigned index,const uint32_t *r){
    resolve_tour[index]=r && terrain_packet_live(r[0]) && propose_precision(r);
}
