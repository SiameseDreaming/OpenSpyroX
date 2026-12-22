#pragma once
/* Only the verified RTPS dispatch uses the specialized command. */
#include "projection/fast.h"
static __attribute__((noinline)) void world_sample(w2c_spyro *vm,uint8_t *p,unsigned scaled){
    if(!matches_live(vm,p,1,(wasm_rt_function_ptr_t)wrap_w2c_spyro_RTPS)){
        command_live(vm,1572865u);
        if(precision_live.collect)sample_sync(vm,scaled,~0u,0);
        return;
    }
    FUNC_PROLOGUE; FUNC_PROLOGUE; FUNC_PROLOGUE;
    const uint8_t *rom=p-78496+4976;
    project_project(p,rom,scaled,terrain_table_live(rom,(uint16_t)s16g_live(p+200)));
    FUNC_EPILOGUE; FUNC_EPILOGUE; FUNC_EPILOGUE;

}

static __attribute__((noinline)) void color_project(w2c_spyro *vm,uint8_t *p){
    if(!matches_live(vm,p,16,(wasm_rt_function_ptr_t)wrap_w2c_spyro_DPCS)){
        command_live(vm,7864336u);return;
    }
    FUNC_PROLOGUE; FUNC_PROLOGUE; FUNC_PROLOGUE;
    shade_project(p);
    FUNC_EPILOGUE; FUNC_EPILOGUE; FUNC_EPILOGUE;
}
