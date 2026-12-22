import struct
from pathlib import Path
vram=struct.unpack('<524288H',Path('vram.bin').read_bytes())
def pixel(x,y):
    return vram[y*1024+x]
def spread(x):
    return sum(((x>>i)&1)<<(2*i) for i in range(8))
atlas=[0]*65536
def tile(u,v,k):
    for y in range(v,v+32):
        for x in range(u,u+32):
            idx=pixel(960+x//4,256+y)>>((x%4)*4)&15
            val=pixel((k&63)*16+idx,k>>6)
            color=((val&31)<<10)|(val&992)|(val>>10&31)
            # This solid character surface needs opaque black even at palette zero.
            atlas[y*256+x]=0 if (u,v)==(32,64) and not val else 0x8000|color
