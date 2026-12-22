from pathlib import Path
def write(path,s):
    p=Path(path)
    if not p.exists() or p.read_text()!=s:p.write_text(s)
def edit(a,b):
    global s
    assert s.count(a)==1,a
    s=s.replace(a,b)
s=Path('precision_project.h').read_text()
edit('static const uint8_t *world_rom_live;', '''/* Near-plane reciprocals can exceed 16 bits. Keep these separate so
 * the common table fits in the same cache footprint as before. */
static uint32_t near_geometry[MIN_Z_live];
static const uint8_t *world_rom_live;''')
edit('        ready=1;', '''        for(unsigned z=171;z<MIN_Z_live;z++){
            unsigned flags=0;
            near_geometry[z]=divide_live(reference,FOCAL_live,z,&flags);
        }
        ready=1;''')
edit('static inline unsigned terrain_ratio_live', '''static inline unsigned ratio_geometry(const uint16_t *ratios,unsigned z){
    if(!ratios || z>=LIMIT_Z_live)return 0;
    return z<MIN_Z_live?near_geometry[z]:ratios[z-MIN_Z_live];
}
static inline unsigned terrain_ratio_live''')
edit('''    if(b->ratios && z-MIN_Z_live<LIMIT_Z_live-MIN_Z_live){
        unsigned q=b->ratios[z-MIN_Z_live];
        if(q)return q;
    }''','''    unsigned q=ratio_geometry(b->ratios,z);
    if(q)return q;''')
edit('/* Preserve wasm call-depth limits', '''#include "host-build/geometry.inc"
/* Preserve wasm call-depth limits''')
edit('bound_geometry_live(b->gte,b->divide,1572865u,0)', 'geometry_geometry(b->gte,b->divide,1572865u,0,2,b->ratios)')
write('host-build/base/project.h',s)
s=Path('host-build/vectors.inc').read_text()
edit('geometry250(uint8_t *p,const uint8_t *table,unsigned cmd,unsigned kind,unsigned scaled)', 'geometry_geometry(uint8_t *p,const uint8_t *table,unsigned cmd,unsigned kind,unsigned scaled,const uint16_t *ratios)')
edit('''            const uint16_t *ratios=sz-MIN_Z_live<LIMIT_Z_live-MIN_Z_live?terrain_table_live(table,h):NULL;
            div=ratios?ratios[sz-MIN_Z_live]:0;''','''            div=ratio_geometry(ratios,sz);''')
edit('''            unsigned xy250=0;
            for(int j=0;j<2;j++){
                int x=(int32_t)((unsigned)s32g_live(p+192+4*j)+(unsigned)(((int64_t)div*ir[j])>>16));''','''            unsigned xy250=0,frac[2];
            /* The reciprocal has at most 17 bits. Its low half times
             * signed IR fits int32, and bit 16 contributes one IR. */
            for(int j=0;j<2;j++){
                int mul=(int)(div&65535)*ir[j];
                int high=(mul>>16)+(div>65535?ir[j]:0);
                frac[j]=(unsigned)mul;
                int x=(int32_t)((unsigned)s32g_live(p+192+4*j)+(unsigned)high);''')
edit('                put16g_live(p+38+i*4+j*2,coord);','')
edit('            if(precision_live.collect && sz', '''            put32g_live(p+38+i*4,xy250);
            /* Batch callers record their own scale and sample. */
            if(scaled!=2 && precision_live.collect && sz''')
edit('remember_z_audio(xy250,div*(unsigned)ir[0],div*(unsigned)ir[1],','remember_z_audio(xy250,frac[0],frac[1],')
write('host-build/geometry.inc','#pragma once\n'+s)
s=Path('vectors/world.h').read_text().replace('vectors.inc','geometry.inc')
edit('geometry250(p,p-78496+4976,1572865u,0,scaled);','''const uint8_t *rom=p-78496+4976;
    geometry_geometry(p,rom,1572865u,0,scaled,terrain_table_live(rom,(uint16_t)s16g_live(p+200)));''')
write('host-build/base/world.h',s)
s=Path('host-build/guest_vectors_timed.c').read_text()
edit('#include "precision_project.h"','#include "host-build/base/project.h"')
edit('#include "vectors/world.h"','#include "host-build/base/world.h"')
write('host-build/guest_base_timed.c',s)
