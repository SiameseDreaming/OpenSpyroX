#pragma once
#include "native_terrain.h"
#ifdef X_live_SUBPIXEL
#include "precision_precision.h"
#endif
/* These loops run on one worker without yielding. The only writes are to
 * scratch and GTE data registers. The command vector, divide table, cull
 * globals and RAM are immutable for the duration of a batch. */
unsigned world_runs_live[4],world_vertices_live[4],world_declines_live[4];
typedef struct {
    uint8_t *gte,*scratch;
    const uint8_t *divide,*src;
    const uint16_t *ratios;
    uint32_t lo,hi,ram_reads,module_reads;
} Projection_live;

static inline const uint8_t *world_read_live(Projection_live *b,uint32_t addr,unsigned bytes,unsigned reads){
    SpyroMemory *m=x_direct_memory;
    if(!m || !bytes)return NULL;
    uint32_t off=addr;
    if(addr>=0xa0000000u)off=addr-0xa0000000u;
    else if(addr>=0x80000000u)off=addr-0x80000000u;
    if(off<SPYRO_RAM_SIZE && bytes<=SPYRO_RAM_SIZE-off && m->ram){
        b->ram_reads+=reads;
        return m->ram+off;
    }
    const uint8_t *p=span_live(SPYRO_MODULE_BASE,addr-SPYRO_MODULE_BASE,bytes);
    /* Cached inputs must stay independent of mutable GTE registers. */
    if(p && p<b->gte+216 && p+bytes>b->gte)return NULL;
    if(p)b->module_reads+=reads;
    return p;
}
/* The same focal length and PsyZ divide ROM are shared by terrain
 * batches. Cache only ratios representable in 16 bits. The full command
 * still runs for each final vertex, including all guest flags and FIFOs.
 * This state belongs to the single game worker. */
enum { FOCAL_live=341, MIN_Z_live=512, LIMIT_Z_live=32768 };
/* The bound ROM is read-only during x_wait_world. Drop its validation
 * on entry and exit. Other callers always check the complete table. */
/* Near-plane reciprocals can exceed 16 bits. Keep these separate so
 * the common table fits in the same cache footprint as before. */
static uint32_t near_geometry[MIN_Z_live];
static const uint8_t *world_rom_live;
static unsigned in_world_live;
static inline void terrain_scope_live(unsigned active){
    world_rom_live=NULL;
    in_world_live=active;
}
static const uint16_t *terrain_table_live(const uint8_t *rom,unsigned h){
    static uint16_t ratios[LIMIT_Z_live-MIN_Z_live];
    static uint8_t reference[257];
    static unsigned ready;
    if(h!=FOCAL_live)return NULL;
    if(rom==world_rom_live)return ratios;
    if(!ready){
        __builtin_memcpy(reference,rom,sizeof reference);
        for(unsigned z=MIN_Z_live;z<LIMIT_Z_live;z++){
            unsigned ignore=0;
            unsigned q=divide_live(reference,FOCAL_live,z,&ignore);
            ratios[z-MIN_Z_live]=q<=65535?q:0;
        }
        for(unsigned z=171;z<MIN_Z_live;z++){
            unsigned flags=0;
            near_geometry[z]=divide_live(reference,FOCAL_live,z,&flags);
        }
        ready=1;
    }
    if(__builtin_memcmp(reference,rom,sizeof reference))return NULL;
    if(in_world_live)world_rom_live=rom;
    return ratios;
}
static inline unsigned ratio_geometry(const uint16_t *ratios,unsigned z){
    if(!ratios || z>=LIMIT_Z_live)return 0;
    return z<MIN_Z_live?near_geometry[z]:ratios[z-MIN_Z_live];
}
static inline unsigned terrain_ratio_live(const Projection_live *b,unsigned z){
    unsigned q=ratio_geometry(b->ratios,z);
    if(q)return q;
    unsigned ignore=0;
    return divide_live(b->divide,(uint16_t)s16g_live(b->gte+200),z,&ignore);
}
static inline int project_bind_live(Projection_live *b,w2c_spyro *vm,uint8_t *bound,int cull){
#if WASM_RT_USE_SEGUE_FOR_THIS_MODULE
    return 0;
#else
    extern unsigned native_live;
    SpyroMemory *m=x_direct_memory;
    if(!bound || native_live!=7 || !m || !m->scratch)return 0;
    uint32_t base=*vm->w2c_env_0x5F_memory_base;
    /* One checked module prefix contains the divide ROM, the RTPS
     * dispatch slot and the entire register bank. Still check the live
     * function table and bound bank before touching scratch. */
    uint8_t *module=span_live(base,0,78496+216);
    if(!module || module+78496!=bound)return 0;
    const uint8_t *slot=module+8276;
    const wasm_rt_funcref_table_t *table=vm->w2c_env_0x5F_indirect_function_table;
    if(!table || !table->data)return 0;
    uint32_t index=(uint32_t)s32g_live(slot);
    if(index>=table->size)return 0;
    const wasm_rt_funcref_t *fn=table->data+index;
    if(fn->func_type!=w2c_spyro_t5 || fn->module_instance!=vm ||
       fn->func!=(wasm_rt_function_ptr_t)wrap_w2c_spyro_RTPS)return 0;
    b->gte=bound;
    b->divide=module+4976;
    b->scratch=m->scratch;
    b->ratios=terrain_table_live(b->divide,(uint16_t)s16g_live(b->gte+200));
    b->ram_reads=b->module_reads=0;
    if(cull){
        const uint8_t *lo=world_read_live(b,vm->w2c_GOT0x2Edata0x2Einternal0x2Eg_nNativeCullX0,4,1);
        const uint8_t *hi=world_read_live(b,vm->w2c_GOT0x2Edata0x2Einternal0x2Eg_nNativeCullX1,4,1);
        if(!lo || !hi)return 0;
        b->lo=(uint32_t)s32g_live(lo);b->hi=(uint32_t)s32g_live(hi);
    }
    return 1;
#endif
}
static inline void project_count_live(const Projection_live *b,unsigned path,unsigned n,unsigned scratch){
    extern unsigned transfers_live[2],geo_calls_live[3];
#ifdef X_live_LEAN
    (void)b;(void)path;(void)n;(void)scratch;
#else
    ++world_runs_live[path];world_vertices_live[path]+=n;
    geo_calls_live[0]+=n;transfers_live[0]+=4*n;
    x_direct_module_hits+=(5+b->module_reads)*n;
    x_direct_ram_hits+=b->ram_reads*n;
    x_wait_scratch+=scratch;x_gte_scratch+=scratch;x_worker_live.scratch+=scratch;
#endif
}
#include "projection/fast.h"
/* Preserve wasm call-depth limits and the existing command timer. */
static __attribute__((noinline)) unsigned project_one_live(const Projection_live *b){
    FUNC_PROLOGUE;FUNC_PROLOGUE;FUNC_PROLOGUE;
    uint64_t start=x_gte_enter(0);
    unsigned div=project_project(b->gte,b->divide,2,b->ratios);
    x_gte_leave(0,start);
    FUNC_EPILOGUE;FUNC_EPILOGUE;FUNC_EPILOGUE;
    return div;
}
/* Only XY and depth are read between consecutive RTPS commands in
 * these eight loops. The last command replaces all other results except
 * the two preceding XY and three preceding depth values. For batches of
 * at least four vertices, write those five values into their pre-final
 * FIFO slots directly. Short batches also depend on incoming FIFO data.
 *
 * Bound each coefficient once so that even signed -32768 inputs give
 * |dot| <= 3*16384*32768 < INT32_MAX. Wider matrices use full RTPS. */
static inline int compact_matrix_live(const uint8_t *p,unsigned count){
    if(count<2)return 0;
    /* Aggregate the bounds test across all three rows. An inclusive
     * +16384 also fits, so use the full check on that rare boundary. */
    unsigned mask=0;
    #pragma GCC unroll 9
    for(unsigned j=0;j<9;j++)mask|=(unsigned)(s16g_live(p+96+j*2)+16384);
    if(mask<32768)return 1;
    if(mask>=65536)return 0;
    for(unsigned j=0;j<9;j++)if(s16g_live(p+96+j*2)>16384)return 0;
    return 1;
}
/* The last vertex still runs a full RTPS. Pre-shift only the history
 * surviving a two or three vertex batch. Longer runs overwrite it all. */
static inline int compact_start_native(uint8_t *p,unsigned count){
    if(!compact_matrix_live(p,count))return 0;
    if(count==2){
        put32g_live(p+42,s32g_live(p+46));
        put32g_live(p+56,s32g_live(p+58));
    }else if(count==3)put16g_live(p+56,s16g_live(p+60));
    /* Pure yaw/pitch world batches use a zero X/Y cross term
     * and zero translation. The command loop only modifies data
     * registers, so this proof lasts for the entire vector batch. */
    return (s16g_live(p+98)|s32g_live(p+116)|s32g_live(p+120)|s32g_live(p+124))?1:2;
}
static inline __attribute__((always_inline)) void project_stream_live(const Projection_live *b,
        unsigned remaining,int compact,uint32_t input,uint32_t vz,uint32_t *xy,uint32_t *depth_out,unsigned scale_sync){
    uint8_t *p=b->gte;
    if(!compact || remaining==1){
        if(compact){put32g_live(p,input);put16g_live(p+4,vz);}
        unsigned div=project_one_live(b);(void)div;
        *xy=(uint32_t)s32g_live(p+46);
        *depth_out=(uint16_t)s16g_live(p+60);
#ifdef X_live_SUBPIXEL
        if(precision_live.collect && *depth_out && *depth_out<65535){
            /* Reuse the exact quotient already evaluated for the guest FIFO. */
            if(div<131071)
                remember_z_audio(*xy,div*(unsigned)s16g_live(p+32),div*(unsigned)s16g_live(p+34),distance_precision(*depth_out,scale_sync));
        }
#endif
        return;
    }
    FUNC_PROLOGUE;FUNC_PROLOGUE;FUNC_PROLOGUE;
    uint64_t start=x_gte_enter(0);
    unsigned ignore=0;
    int a=(int16_t)input,c=(int16_t)(input>>16),d=(int16_t)vz,v[3];
    if(compact==2){
        v[0]=(s16g_live(p+96)*a+s16g_live(p+100)*d)>>12;
        v[1]=(s16g_live(p+102)*a+s16g_live(p+104)*c+s16g_live(p+106)*d)>>12;
        v[2]=(s16g_live(p+108)*a+s16g_live(p+110)*c+s16g_live(p+112)*d)>>12;
    }else for(unsigned j=0;j<3;j++){
        const uint8_t *m=p+96+6*j;
        int dot=s16g_live(m)*a+s16g_live(m+2)*c+s16g_live(m+4)*d;
        v[j]=(int32_t)((uint32_t)s32g_live(p+116+j*4)+(uint32_t)(dot>>12));
    }
    unsigned z=satg_live(v[2],0,65535,0,&ignore);
    unsigned div=terrain_ratio_live(b,z);
    /* Each IR is signed 16-bit. For the common 16-bit reciprocal both
     * products fit signed i32, including -32768 * 65535. Near-plane and
     * saturated results keep the full signed high word. XY and the
     * fractional correction use the same product in both cases. */
    int ix=satg_live(v[0],-32768,32767,0,&ignore);
    int iy=satg_live(v[1],-32768,32767,0,&ignore);
    unsigned fx=div*(unsigned)ix,fy=div*(unsigned)iy;
    int dx,dy;
    if(__builtin_expect(div<=65535,1)){
        dx=(int32_t)fx>>16;dy=(int32_t)fy>>16;
    }else{
        /* div has exactly one high bit. Split it off instead of
         * recomputing a wide product on the 32-bit CPU. */
        dx=(((int)(div&65535)*ix)>>16)+ix;
        dy=(((int)(div&65535)*iy)>>16)+iy;
    }
    int x=(int32_t)((uint32_t)s32g_live(p+192)+(uint32_t)dx);
    int y=(int32_t)((uint32_t)s32g_live(p+196)+(uint32_t)dy);
    unsigned out=(uint16_t)satg_live(x,-1024,1023,0,&ignore) |
                 ((unsigned)(uint16_t)satg_live(y,-1024,1023,0,&ignore)<<16);
#ifdef X_live_SUBPIXEL
    if(z && z<65535 && div<131071)remember_z_audio(out,fx,fy,distance_precision(z,scale_sync));
#endif
    if(remaining<=4)put16g_live(p+64-2*remaining,z);
    if(remaining<=3)put32g_live(p+54-4*remaining,out);
    *xy=out;*depth_out=z;
    x_gte_leave(0,start);
    FUNC_EPILOGUE;FUNC_EPILOGUE;FUNC_EPILOGUE;
}
#define SCRATCH_live 0x1f800000u
/* The projection consumes the previous input. Read the next packed
 * word before writing the two scratch streams, including the final word. */
static inline __attribute__((always_inline)) int packed_live(w2c_spyro *vm,uint8_t *bound,uint32_t *l,unsigned mode){
    Projection_live b;
    const int basic=mode==34 || mode==32;
    unsigned path=mode==32?3:mode==34?0:1;
    uint32_t src=mode==32?l[8]:mode==34?l[33]:mode==79?l[4]:l[30];
    /* L32 tests the current pointer after consuming the final word. */
    uint32_t bytes=mode==32?l[10]-src+4:mode==34?l[4]-src:mode==79?l[5]:l[6];
    uint32_t out=mode==32?l[5]-SCRATCH_live:mode==34?l[31]-SCRATCH_live:0;
    uint32_t zoff=basic?0:l[25]-SCRATCH_live;
    if(!bytes || (bytes&3) || bytes>SPYRO_SCRATCH_SIZE ||
       (mode==32 && (!l[6] || (out&4))) ||
       (mode==34 && l[6]) ||
       (basic?(out>=1024 || bytes>(1024-out)/2):
                  (l[18] || zoff>=1024 || bytes/2>1024-zoff)) ||
       !project_bind_live(&b,vm,bound,mode==79 || mode==32) ||
       !(b.src=world_read_live(&b,src,bytes,1))){
#ifndef X_live_LEAN
        ++world_declines_live[path];
#endif
        return 0;
    }
    uint32_t word=basic?l[32]:l[31],xy=0,z=0,upper=0,code=0,outside=0;
    /* In a proven compact batch, carry the next vector in registers until
     * the final full RTPS. The fallback observes all original stores. */
    unsigned in_xy=(uint32_t)s32g_live(b.gte),in_z=(uint16_t)s16g_live(b.gte+4);
    int compact=compact_start_native(b.gte,bytes/4);
    for(unsigned i=0;i<bytes;i+=4){
        project_stream_live(&b,(bytes-i)/4,compact,in_xy,in_z,&xy,&z,basic?2:0);
        uint32_t next=(uint32_t)s32g_live(b.src+i);
        unsigned shift=basic?0:2;
        uint32_t vz=(basic?l[27]:l[29])+((word>>21)<<shift);
        uint32_t vx=(basic?l[30]:l[28])-(((word>>10)&2047u)<<shift);
        upper=((basic?l[3]:l[27])-((word&1023u)<<shift))<<16;
        in_xy=vx+upper;in_z=vz;
        if(!compact || i+4==bytes){put16g_live(b.gte+4,in_z);put32g_live(b.gte,in_xy);}
        if(mode==32){
            int32_t x=(int16_t)xy;
            outside=(x<(int32_t)b.lo || x>=(int32_t)b.hi)?xy&65024u:0;
            code=(xy<<5)|((int32_t)(xy-65536u)<=0?1u:0u)|
                 ((int32_t)(xy-16777216u)>=0?2u:0u)|(outside?4u:0u);
            put32g_live(b.scratch+out+2*i+4,z);
            put32g_live(b.scratch+out+2*i,code);
            l[24]&=code;
        }else if(mode==34){
            put32g_live(b.scratch+out+2*i,xy);put32g_live(b.scratch+out+2*i+4,z);
        }else{
            uint32_t value=xy;
            if(mode==79){
                int32_t x=(int16_t)xy;
                outside=(x<(int32_t)b.lo || x>=(int32_t)b.hi)?xy&65024u:0;
                code=(xy<<5)|((int32_t)(xy-65536u)<=0?1u:0u)|
                     ((int32_t)(xy-16777216u)>=0?2u:0u)|(outside?12u:0u);
                l[19]&=code;value=code;
            }
            put16g_live(b.scratch+zoff+i/2,z);put32g_live(b.scratch+i,value);
        }
        word=next;
    }
    if(mode==32){
        l[5]+=bytes*2;l[8]=src+bytes;l[22]=outside;l[23]=code;
        l[28]=xy&65024u;l[29]=l[32]=word;l[31]=0;l[33]=l[10];
    }else if(mode==34){
        l[23]=upper;l[28]=z;l[29]=l[32]=word;l[31]+=bytes*2;l[33]+=bytes;
    }else{
        l[18]=bytes;l[25]+=bytes/2;l[31]=word;
        if(mode==79){
            l[3]=(uint32_t)(int16_t)xy;l[6]=xy&65024u;l[22]=z;l[23]=xy;
            l[30]=word;l[32]=outside;l[33]=code;
        }else{l[19]=word;l[23]=upper;l[32]=z;l[33]=xy;}
    }
    project_count_live(&b,path,bytes/4,bytes/2);
    return 1;
}
/* Each 16-byte record contains the following input. The output goes
 * one record behind it. Keep the previous scale flag for depth. */
static __attribute__((noinline)) int near_live(w2c_spyro *vm,uint8_t *bound,uint32_t *l,unsigned end){
    Projection_live b;
    if(l[23]!=SCRATCH_live+16 || (end!=112 && end!=160 && end!=256 && end!=416) ||
       !project_bind_live(&b,vm,bound,1)){
#ifndef X_live_LEAN
        ++world_declines_live[2];
#endif
        return 0;
    }
    unsigned scaled=l[33],flags=0,xy=0;
    /* In a proven compact batch, carry the next vector in registers until
     * the final full RTPS. The fallback observes all original stores. */
    unsigned in_xy=(uint32_t)s32g_live(b.gte),in_z=(uint16_t)s16g_live(b.gte+4);
    int compact=compact_start_native(b.gte,end/16-1);
    for(unsigned i=16;i<end;i+=16){
        unsigned depth;
        project_stream_live(&b,(end-i)/16,compact,in_xy,in_z,&xy,&depth,scaled?4:0);
        uint8_t *q=b.scratch+i;
        unsigned a=(unsigned)s16g_live(q),b1=(unsigned)s16g_live(q+2),c=(unsigned)s16g_live(q+4);
        unsigned narrow=(a+256u<512u && b1+256u<512u && c+256u<512u);
        in_z=narrow?a<<4:a;
        in_xy=narrow?(c<<20)+(b1<<4):(c<<16)+b1;
        if(!compact || i+16==end){put16g_live(b.gte+4,in_z);put32g_live(b.gte,in_xy);}
        put32g_live(q-16,xy);
        flags=scaled?depth>>4:depth;
        if(end>=256 && !flags)flags|=61440u;
        if((int32_t)(xy-65536u)<=0)flags|=4096u;
        if((int32_t)(xy-16777216u)>=0)flags|=8192u;
        if((int32_t)(xy<<16)<=(int32_t)(b.lo<<16))flags|=16384u;
        unsigned x=(xy<<16)-33554432u,limit=(b.hi<<16)-33554432u;
        put32g_live(q-12,(int32_t)x<(int32_t)limit?flags:flags|32768u);
        scaled=narrow;
    }
    l[18]=b.lo;l[21]=l[33]=scaled;l[22]=SCRATCH_live+end-12;
    l[23]=SCRATCH_live+end;l[29]=l[22]-20;l[31]=b.hi;l[32]=flags;
    unsigned count=end/16-1;
    project_count_live(&b,2,count,5*count);
    return 1;
}

/* One constant-mode loop per translated entry. Keep the large translated
 * caller small and let the compiler remove the per-vertex path switch. */
#define PACKED_ENTRY_live(N) \
static __attribute__((noinline,unused)) int packed_live_##N(w2c_spyro *vm,uint8_t *base,uint32_t *l){ \
    return packed_live(vm,base,l,N); \
}
PACKED_ENTRY_live(32)
PACKED_ENTRY_live(34)
PACKED_ENTRY_live(79)
PACKED_ENTRY_live(81)
#undef PACKED_ENTRY_live
