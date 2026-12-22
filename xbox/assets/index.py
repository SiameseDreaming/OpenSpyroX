"""Generate a small XA subheader index and PCM bank fingerprints from retail packs."""
from pathlib import Path
import hashlib
import mmap
import os
import struct

root=Path(__file__).resolve().parents[1]
assets=Path(os.getenv('XBOX_ASSETS') or root.parent/'build/local-assets')
out=root/'host-build'/'asset_index.inc'
out.parent.mkdir(exist_ok=True)
def verified(name,sha):
    with (assets/name).open('rb') as f:
        data=mmap.mmap(f.fileno(),0,access=mmap.ACCESS_READ)
    if hashlib.sha256(data).hexdigest()!=sha:
        raise ValueError(f'Unexpected retail pack: {name}')
    return data

lines=['/* Local build input for the verified SCUS-94228 packs. */',
       'static const struct { unsigned first; uint8_t lane[8][5]; } runs_live[]={']
with verified('Data.pak','07cab08b4d1ff89664bbac3c12cb4fc664786b67d46dfe6506f042c1a0131c7a') as data:
    # Resolve the two native ribbons independently. Only offsets and a
    # fingerprint go in the build. The console reads its own game pack.
    def sector(n):
        off=4096+(n//16)*37888+256+(n%16)*2048
        return data[off:off+2048]
    def ribbon(level):
        off,=struct.unpack_from('<I',data,2048+8*(10+2*level))
        start=37+off//2048
        tim,archive=struct.unpack_from('<I20xI',sector(start))
        cluv,tpuv=struct.unpack_from('<II',sector(start+archive//2048),120)
        assert cluv&65535==128 and tpuv==0x802d009f
        lba=start+tim//2048
        cl=cluv>>16
        palette=((cl>>6)*512+(cl&63)*16-512)*2
        pixels=b''.join(sector(lba+y//2)[704+(y%2)*1024:720+(y%2)*1024] for y in range(128))
        pal=sector(lba+palette//2048)[palette%2048:palette%2048+32]
        return lba,palette,pixels+pal
    lba,palette,tex=ribbon(14)
    assert len(tex)==2080 and tex==ribbon(27)[2]
    h=2166136261
    for word, in struct.iter_unpack('<I',tex):
        h=((h^word)*16777619)&0xffffffff
    lines.insert(1,f'#define FLAME_HASH_live {h}u\nenum {{FLAME_LBA_live={lba}, FLAME_PAL_live={palette}}};')
    print('PASS matching High Caves and Haunted Towers Superflame pixels and palette')
    # The credits pages are separate WADs. Match them to the full game
    # by shared geometry, not by title order or names in the text block.
    levels=[10,11,13,20,22,24,30,32,33,14,41,44,51,53,45,61,55,63,62,54]
    def chunk(slot):
        off,size=struct.unpack_from('<II',data,2048+slot*8)
        assert not (off%2048 or size%2048)
        lba=37+off//2048
        raw=b''.join(sector(lba+i) for i in range(size//2048))
        world,length,_,_,archive,span=struct.unpack_from('<6I',raw,8)
        return raw[world:world+length],raw[archive:archive+span],lba+archive//2048
    routes=[]
    for page,level in enumerate(levels):
        world,raw,lba=chunk(82+page)
        full=chunk(10+2*((level//10-1)*6+level%10))[0]
        # Sparse 16-byte samples from the geometry bundle.
        shared=sum(world[i:i+16] in full for i in range(0,len(world)-16,1024))
        assert shared>20,(level,shared)
        clock,end,n=struct.unpack_from('<III',raw)
        assert clock==0 and end==12+24*n<=len(raw) and n==(600 if page%10==9 else 450)
        digest=2166136261
        for word, in struct.iter_unpack('<I',raw[12:end]):
            digest=((digest^word)*16777619)&0xffffffff
        routes.append(f'{{{level},{lba},{n},{digest}u}}')
    lines.insert(1,'static const struct {unsigned level,sector,count,hash;} route_live[]={'+','.join(routes)+'};')
    print('PASS 20 credits tracks matched to gameplay worlds, 9300 camera keys')
    previous=None
    for lba in range(60000,263512,8):
        offset=4096+(lba//16)*37888+256+32768+(lba%16)*304+15
        lanes=[data[offset+i*304:offset+i*304+5] for i in range(8)]
        if lanes==previous:
            continue
        previous=lanes
        values=','.join('{'+','.join(map(str,lane))+'}' for lane in lanes)
        lines.append('    {%d,{%s}},'%(lba,values))
lines+=['};','static const uint32_t fingerprints_live[]={']
with verified('Audio.pak','b209f672f4f2156794b26a33f54ad3cdecc745fcbd634b9e2aa94671026759e2') as audio:
    for start in range(4096,len(audio),16*8192):
        h=2166136261
        for pos in range(start,min(len(audio),start+16*8192),8192):
            for word in struct.unpack_from('<III',audio,pos):
                h=((h^word)*16777619)&0xffffffff
        lines.append('    0x%08xu,'%h)
lines.append('};')
result='\n'.join(lines)+'\n'
if not out.exists() or out.read_text()!=result:
    out.write_text(result)
print('PASS retail pack digests, XA header index and PCM fingerprints')
