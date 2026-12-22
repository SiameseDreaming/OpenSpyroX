import struct, subprocess
from pathlib import Path
import numpy as np
import atlas
r=Path('model.bin').read_bytes()
def word(i):
    return struct.unpack_from('<I',r,i&0x1fffff)[0]
def pose(anim,frame):
    # The final projection in each group retires at a different instruction.
    # Address by scratchpad slot, discarding the pipeline priming writes.
    s=subprocess.check_output(['./pose',str(anim),str(frame)],input=r,timeout=3)
    pts={int(a,16)%4096//4:tuple(map(int,b)) for a,*b in (l.split() for l in s.splitlines())}
    return np.array([pts[i] for i in range(238)])
p=word(word(0x76378)+56)
base=pose(0,0)
opened=pose(15,26)
# Remove the recorded head turn from the open-mouth pose.
anchors=[107,127,147,176,184,172,192,206]
x,y=base[anchors],opened[anchors]
u,_,h=np.linalg.svd((y-y.mean(0)).T@(x-x.mean(0)))
assert np.linalg.det(u@h)>0
delta=np.rint((opened-y.mean(0))@u@h+x.mean(0)-base).astype(int)
delta[:100]=0
delta[222:]=0
delta[np.linalg.norm(delta,axis=1)<12]=0
j=word(p+20)
end=j+4+word(j)
j+=4
tiles={}
tri=[]
while j<end:
    a,b,c=map(word,[j,j+4,j+8])
    ids=[a>>22&511,a>>13&511,a>>4&511,c>>2&511]
    colors=[b>>19&511,b>>10&511,b>>1&511,c>>11&511]
    uv=j+8+4*(a>>31)
    k=word(uv)>>16
    assert word(uv+4)>>16==31
    row=[]
    for i in range(3+(a>>31)):
        t=word(uv+min(i,2)*4)>>(16 if i==3 else 0)
        tile=t&224,t>>8&224
        assert tiles.setdefault(tile,k)==k and colors[i]<123
        color=word(word(p+24)+4*colors[i])
        row.append([ids[i],t&255,t>>8&255,color&255,color>>8&255,color>>16&255])
    tri+=row[:3]
    if len(row)==4:tri+=row[1:]
    j=uv+12
assert j==end and len(tiles)==17 and max(v[0] for v in tri)==237
for tile,k in tiles.items():atlas.tile(*tile,k)
atlas.atlas[0]=atlas.atlas[1]=atlas.atlas[256]=atlas.atlas[257]=0xffff

with open('mesh.inc','w') as out:
    for name,items in [('short model_film',np.hstack((base,delta))),('unsigned char corners_film',tri)]:
        print('static const '+name+'[][6]={',file=out)
        for row in items:print('{'+','.join(map(str,row))+'},',file=out)
        print('};',file=out)
print('Original model:',len(tri)//3,'triangles,',len(tiles),'tiles')

# Register the original blink pose to the idle skull, excluding the brows.
anchor=[147,176,184,172,192,206,141,156,200,198]
closed=pose(1,2)
x,y=base[anchor],closed[anchor]
u,_,h=np.linalg.svd((y-y.mean(0)).T@(x-x.mean(0)))
assert np.linalg.det(u@h)>0
delta=np.rint((closed-y.mean(0))@u@h+x.mean(0)-base).astype(int)
blink=np.zeros_like(delta)
for k in [100,101,104,105,106,107,108,109,125,126,127,128,130,138,158,*range(159,169),214,215,218,219,220,221]:
    blink[k]=delta[k]
assert abs(blink).max()<128
