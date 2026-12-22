"""Generate only the 257 guest. Keep 255 reproducible for A/B checks."""
from pathlib import Path
def write(name,s):
    p=Path(name)
    if not p.exists() or p.read_text()!=s:p.write_text(s)
def replace(s,a,b,n=1):
    assert s.count(a)==n,a
    return s.replace(a,b)

s=Path('host-build/base/project.h').read_text()
s=replace(s,'LIMIT_Z_live=16384','LIMIT_Z_live=32768')
s=replace(s,'host-build/geometry.inc','host-build/fast/fast.h')
s=replace(s,'geometry_geometry(b->gte,b->divide,1572865u,0,2,b->ratios)','project_project(b->gte,b->divide,2,b->ratios)')
s=replace(s,'''    return 1;
}
static inline __attribute__((always_inline)) void project_stream_live''','''    /* Pure yaw/pitch world batches use a zero X/Y cross term
     * and zero translation. The command loop only modifies data
     * registers, so this proof lasts for the entire vector batch. */
    return (s16g_live(p+98)|s32g_live(p+116)|s32g_live(p+120)|s32g_live(p+124))?1:2;
}
static inline __attribute__((always_inline)) void project_stream_live''')
s=replace(s,'''    #pragma GCC unroll 3
    for(unsigned j=0;j<3;j++){
        const uint8_t *m=p+96+6*j;''','''    if(compact==2){
        v[0]=(s16g_live(p+96)*a+s16g_live(p+100)*d)>>12;
        v[1]=(s16g_live(p+102)*a+s16g_live(p+104)*c+s16g_live(p+106)*d)>>12;
        v[2]=(s16g_live(p+108)*a+s16g_live(p+110)*c+s16g_live(p+112)*d)>>12;
    }else for(unsigned j=0;j<3;j++){
        const uint8_t *m=p+96+6*j;''')
write('host-build/fast/project.h',s)
write('host-build/ratios.inc',s[s.index('enum { FOCAL_live='):s.index('static inline unsigned terrain_ratio_live')])
s=Path('host-build/base/world.h').read_text()
s=replace(s,'host-build/geometry.inc','host-build/fast/fast.h')
s=replace(s,'geometry_geometry(p,rom,1572865u,0,scaled,','project_project(p,rom,scaled,')
s+="""
static __attribute__((noinline)) void color_project(w2c_spyro *vm,uint8_t *p){
    if(!matches_live(vm,p,16,(wasm_rt_function_ptr_t)wrap_w2c_spyro_DPCS)){
        command_live(vm,7864336u);return;
    }
    FUNC_PROLOGUE; FUNC_PROLOGUE; FUNC_PROLOGUE;
    shade_project(p);
    FUNC_EPILOGUE; FUNC_EPILOGUE; FUNC_EPILOGUE;
}
"""
write('host-build/fast/world.h',s)
s=Path('host-build/guest_base_timed.c').read_text()
s=replace(s,'host-build/base/project.h','host-build/fast/project.h')
s=replace(s,'host-build/base/world.h','host-build/fast/world.h')
a=s.index('static void x_wait_world(w2c_spyro* instance')
b=s.index('\n}',a)
body=replace(s[a:b],'run216_DPCS(instance, bound216);','color_project(instance, bound216);',10)
write('host-build/guest_projection_timed.c',s[:a]+body+s[b:])
