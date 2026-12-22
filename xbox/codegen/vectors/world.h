#pragma once
/* Only the verified RTPS dispatch uses the specialized command. */
#include "host-build/vectors.inc"
static __attribute__((noinline)) void world_sample(w2c_spyro *vm,uint8_t *p,unsigned scaled){
    if(!matches_live(vm,p,1,(wasm_rt_function_ptr_t)wrap_w2c_spyro_RTPS)){
        command_live(vm,1572865u);
        if(precision_live.collect)sample_sync(vm,scaled,~0u,0);
        return;
    }
    FUNC_PROLOGUE; FUNC_PROLOGUE; FUNC_PROLOGUE;
    geometry250(p,p-78496+4976,1572865u,0,scaled);
    FUNC_EPILOGUE; FUNC_EPILOGUE; FUNC_EPILOGUE;

}
