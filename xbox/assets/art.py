"""Retarget the original model using the cinematic control tracks."""
import cv2
from pathlib import Path
import numpy as np
import mesh
import atlas
from atlas import spread

tracks = Path(__file__).parent/'animation'
def track(name, shape):
    values = np.loadtxt(tracks/(name+'.txt'), dtype=int)
    if values.shape != shape:
        raise ValueError(name)
    return values

def emit(f,ctype,name,values):
    low, high = {'signed char':(-128,127),'unsigned char':(0,255),'unsigned short':(0,65535)}[ctype]
    if values.min()<low or values.max()>high:
        raise ValueError(name)
    print(f'static const {ctype} {name}[][{values.shape[1]}]={{',file=f)
    for row in values:
        print('{'+','.join(map(str,row))+'},',file=f)
    print('};',file=f)

with open('face.inc','w') as f:
    emit(f,'signed char','blink_film',mesh.blink)
    emit(f,'signed char','face_film',track('face',(5678,14)))
with open('lamps.inc','w') as f:
    emit(f,'unsigned short','tubes313w',track('tubes',(12,4)))
    emit(f,'unsigned short','dots313w',track('dots',(6,2)))
    emit(f,'unsigned char','lamps313w',track('lamps',(5678,89)))
for file,name,width in [('camera','camera313p',4),('motion','motion_film',11)]:
    with open(file+'.inc','w') as f:
        emit(f,'unsigned char',name,track(file,(5678,width)))

for row in range(64):
    for col in range(64):
        u=max(0,min(31,col-16))
        v=max(0,min(31,row-16))
        src=v
        if 8<=u<=23 and 7<=v<=27:
            src=v+6 if v<=21 else 31-v+6
        dest=(128+row)*256+col
        assert not atlas.atlas[dest]
        atlas.atlas[dest]=atlas.atlas[(192+src)*256+96+u]
pixels=atlas.atlas
def eye(x,y):
    return pixels[(144+y)*256+16+x]

# Keep the outer contour and move the iris and catchlight together. Reuse
# the white edge where a pupil moved away and remove the reflected lower row.
for side,shift in enumerate((-2,2)):
    for y in range(-16,48):
        for x in range(-16,48):
            dest=(144+y)*256+80+side*64+x
            assert not pixels[dest]
            src=x
            if 7<=y<=24 and 6<=x<=25:
                src=max(7,min(24,x-shift))
            if y in (28,29) and 11<=x<=20:
                src=10
            pixels[dest]=eye(src,y)

b,g,r=cv2.imread("font.bmp").astype(int).transpose(2,0,1)
a=np.array(pixels,dtype=np.uint16).reshape(256,256)
assert not a[:32,16:224].any()
letter=0
for y in (104,139,158):
    ink=((r>b+32)&(r>g-8))[y:y+13,160:355]
    bounds=np.where(np.diff(np.r_[False,ink.any(0),False]))[0].reshape(-1,2)
    assert len(bounds)==(8 if y==104 else 9)
    for left,right in bounds:
        mask=ink[:,left:right]
        assert 30<mask.sum()<190
        w=min(14,right-left)
        mask=cv2.resize(mask.astype('uint8'),(w,13),interpolation=cv2.INTER_NEAREST)
        x=16+16*(letter%13)+(16-w)//2
        row=1+16*(letter//13)
        a[row:row+13,x:x+w]=mask*65535
        letter+=1

assert not a[68:122,100:250].any()
a[68:122,100:250]=32768+track('diffusion',(54,150))*1057
swizzled=[0]*65536
for i,c in enumerate(a.flat):
    swizzled[spread(i%256)+2*spread(i//256)]=c
with open('atlas.inc','w') as f:
    for i,c in enumerate(swizzled):
        print(str(c)+',',file=f,end='\n' if i%16==15 else ' ')
