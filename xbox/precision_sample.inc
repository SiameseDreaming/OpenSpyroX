/* Observe the GTE after an RTPS. Guest registers and FIFO stay unchanged.
 * Near terrain sometimes uses a second projection with 16x inputs. */
static void sample_sync(w2c_spyro *instance,unsigned scaled,unsigned index,unsigned world){
    uint8_t *mem=instance->w2c_env_memory->data;
    uint64_t size=instance->w2c_env_memory->size;
    u64 base=*instance->w2c_env_0x5F_memory_base;
#define READ_sync(off) i32_load_default32(mem,size,instance->w2c_env_memory,base+78496u+(off))
    unsigned xy=READ_sync(46),z=READ_sync(60)&65535u,h=READ_sync(200)&65535u;
    unsigned fx=32768,fy=32768;
    if(z && z<65535 && h && h<2*z){
        unsigned shift=__builtin_clz(z)-16,d=z<<shift;
        unsigned u=257u+i32_load8_u_default32(mem,size,instance->w2c_env_memory,base+4976u+((d-32704u)>>7));
        d=(33554560u-d*u)>>8;
        d=(128u+d*u)>>8;
        u64 q=(((u64)(h<<shift)*d)+32768)>>16;
        unsigned ir=READ_sync(32);
        if(q<131071){
            fx=(unsigned)q*(int16_t)ir;fy=(unsigned)q*(int16_t)(ir>>16);
            if(index==~0u){
                remember_z_audio(xy,fx,fy,scaled?z>>4:z);
                ++precision_live.extra_sync;
            }
        }
    }
    if(index!=~0u)ring_point_sync(&precision_live.live_sync,index,xy,
        (int)world>0?world>>2:0,fx,fy);
#undef READ_sync
}
