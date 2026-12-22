#ifdef X_live_LEAN
#define COUNT_SLOT_live() ((void)0)
#else
#define COUNT_SLOT_live() (++x_direct_module_hits)
#endif
/* Only fixed, non-yielding world and sprite geometry call sites. Read the
 * live vector each time. An unexpected target or relocated table runs
 * the original indirect dispatch, including all trap and type checks. */
static inline __attribute__((always_inline))
void command_live(w2c_spyro *vm,u32 cmd){
#if !WASM_RT_USE_SEGUE_FOR_THIS_MODULE
    extern unsigned native_live;
    if(native_live==7){
        u32 op=cmd&63u;
        uint8_t *slot=span_live(*vm->w2c_env_0x5F_memory_base,8272+op*4,4);
        wasm_rt_funcref_table_t *table=vm->w2c_env_0x5F_indirect_function_table;
        if(slot && table && table->data){
            u32 index;
            __builtin_memcpy(&index,slot,4);
            if(index<table->size){
                const wasm_rt_funcref_t *ref=table->data+index;
                if(ref->func_type==w2c_spyro_t5 && ref->module_instance==vm){
#define ROUTE_live(code,name) case code: \
    if(ref->func==(wasm_rt_function_ptr_t)wrap_w2c_spyro_##name){ \
        FUNC_PROLOGUE; FUNC_PROLOGUE; COUNT_SLOT_live(); \
        w2c_spyro_##name(vm,cmd); FUNC_EPILOGUE; FUNC_EPILOGUE; return; \
    } break
                    switch(op){
                        ROUTE_live(1,RTPS);
                        ROUTE_live(6,NCLIP_cmd);
                        ROUTE_live(16,DPCS);
                        ROUTE_live(17,INTPL);
                        ROUTE_live(18,MVMVA);
                        ROUTE_live(61,AVSZ3_cmd);
                    }
#undef ROUTE_live
                }
            }
        }
    }
#endif
    w2c_spyro_ha_gte_command(vm,cmd);
}

#if defined(X_live_LEAN) && !WASM_RT_USE_SEGUE_FOR_THIS_MODULE
/* bind_live has proved the whole prefix through the last GTE register.
 * This pointer is worker-private until the current non-yielding routine
 * returns. Never cache the mutable opcode slot or its function reference.
 * Share each kernel across call sites to limit pressure on the i-cache. */
static inline __attribute__((always_inline))
int matches_live(w2c_spyro *vm,uint8_t *p,u32 op,wasm_rt_function_ptr_t target){
    extern unsigned native_live;
    if(!p || native_live!=7 || *vm->w2c_env_0x5F_memory_base!=SPYRO_MODULE_BASE)return 0;
    wasm_rt_funcref_table_t *t=vm->w2c_env_0x5F_indirect_function_table;
    if(!t || !t->data)return 0;
    u32 i;
    __builtin_memcpy(&i,p-78496+8272+op*4,4);
    if(i>=t->size)return 0;
    const wasm_rt_funcref_t *r=t->data+i;
    return r->func_type==w2c_spyro_t5 && r->module_instance==vm && r->func==target;
}
#define KERNEL_live(name,cmd,body) \
static __attribute__((noinline)) void run_live_##name(w2c_spyro *vm,uint8_t *p){ \
    if(!matches_live(vm,p,(cmd)&63u,(wasm_rt_function_ptr_t)wrap_w2c_spyro_##name)){ \
        command_live(vm,cmd); return; \
    } \
    FUNC_PROLOGUE; FUNC_PROLOGUE; FUNC_PROLOGUE; \
    body; \
    FUNC_EPILOGUE; FUNC_EPILOGUE; FUNC_EPILOGUE; \
}
KERNEL_live(RTPS,1572865u,bound_geometry_live(p,p-78496+4976,1572865u,0))
KERNEL_live(NCLIP_cmd,20971526u,bound_geometry_live(p,NULL,20971526u,2))
KERNEL_live(DPCS,7864336u,bound_shade_live(p,7864336u,0))
KERNEL_live(INTPL,9961489u,bound_shade_live(p,9961489u,1))
KERNEL_live(AVSZ3_cmd,26214461u,bound_shade_live(p,26214461u,2))
#undef KERNEL_live
#endif
