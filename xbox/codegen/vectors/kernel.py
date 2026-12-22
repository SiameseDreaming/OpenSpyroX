"""Specialize the existing bit-exact geometry code, keeping flags and FIFO writes."""
from pathlib import Path
def generated():
    g=Path('precision_geometry.h').read_text()
    g=g[g.index('static inline __attribute__((always_inline)) unsigned bound_geometry_live'):g.index('static inline int geometry216(')]
    def edit(a,b):
        nonlocal g
        assert g.count(a)==1,a
        g=g.replace(a,b)
    edit('bound_geometry_live(uint8_t *p,const uint8_t *table,unsigned cmd,unsigned kind)', 'geometry250(uint8_t *p,const uint8_t *table,unsigned cmd,unsigned kind,unsigned scaled)')
    edit('div=divide_live(table,h,sz,&f);','''const uint16_t *ratios=sz-MIN_Z_live<LIMIT_Z_live-MIN_Z_live?terrain_table_live(table,h):NULL;
            div=ratios?ratios[sz-MIN_Z_live]:0;
            if(!div)div=divide_live(table,h,sz,&f);
            unsigned xy250=0;''')
    edit('put16g_live(p+38+i*4+j*2,satg_live(x,-1024,1023,16384u>>j,&f));','''unsigned coord=(uint16_t)satg_live(x,-1024,1023,16384u>>j,&f);
                put16g_live(p+38+i*4+j*2,coord);
                xy250|=coord<<(16*j);''')
    edit('        }\n#ifdef X_live_SUBPIXEL','''            if(precision_live.collect && sz && sz<65535 && h && div<131071){
                remember_z_audio(xy250,div*(unsigned)ir[0],div*(unsigned)ir[1],scaled?sz>>4:sz);
                ++precision_live.extra_sync;
            }
        }
#ifdef X_live_SUBPIXEL''')
    return g
