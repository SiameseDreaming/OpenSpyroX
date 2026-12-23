"""Developer packaging only. Remove disc-dependent arrays from a verified local XBE."""
import hashlib
from pathlib import Path
import re
import struct
import sys

root = Path(__file__).resolve().parents[1]
generated = root/'xbox/host-build'
out = root/'build'/('web-xemu' if '--xemu' in sys.argv[3:] else 'web')
out.mkdir(parents=True, exist_ok=True)
image = bytearray(Path(sys.argv[1]).read_bytes())
if image[:4] != b'XBEH' or b'Surprise.pcm' in image:
    sys.exit('Expected the CD-only alpha XBE')
sys.path.insert(0, str(root/'xbox/input'))
from verify_build import check_image
check_image(image)
# Cached nxdk objects can retain absolute __FILE__ strings. Preserve every
# address, including suffix pointers produced by string pooling.
for match in re.finditer(rb'/home/[^\0\r\n]{1,220}?/(?=nxdk/lib/)', image):
    image[match.start():match.end()] = b'/' * len(match.group())
if b'/home/' in image or b'/tmp/' in image:
    sys.exit('Local paths in the Xbox image. Rebuild nxdk with mapped source paths.')
expected = bytearray(image)
header = []

def numbers(text):
    return list(map(int, re.findall(r'-?\d+', text)))

def array(file, name, kind='B'):
    data = (generated/(file+'.inc')).read_text().split(name+'[]')[1]
    values = numbers(data.split('={',1)[1].split('};',1)[0])
    if name=='runs_live':
        return struct.pack('<'+'I40B'*(len(values)//41), *values)
    return struct.pack('<'+str(len(values))+kind, *values)

def remove(name, blob):
    start = image.index(blob)
    if image.count(blob) != 1:
        raise ValueError('Non-unique '+name)
    header.append(f'enum {{ {name}_OFFSET={start}, {name}_SIZE={len(blob)} }};')
    image[start:start+len(blob)] = bytes(len(blob))
    return start

remove('MODEL', array('mesh','model_film','h'))
remove('CORNERS', array('mesh','corners_film'))
remove('BLINK', array('face','blink_film','b'))
remove('RUNS', array('asset_index','runs_live'))
pixels = numbers((generated/'atlas.inc').read_text())
skin = remove('SKIN', struct.pack('<65536H', *pixels))

def spread(x):
    return sum(((x>>i)&1)<<(2*i) for i in range(8))

def put(x,y,c):
    struct.pack_into('<H',expected,skin+2*(spread(x)+2*spread(y)),c)

# Replace the captured font with independently drawn lettering. Only the
# lettering and the project's lighting mask are retained in the template.
letters = (Path(__file__).parent/'letters.txt').read_text().splitlines()
if len(letters)!=26:
    raise ValueError('Expected A-Z')
for y in range(32):
    for x in range(16,224):
        put(x,y,0)
for i,letter in enumerate(letters):
    for y,bits in enumerate(bytes.fromhex(letter)):
        for x in range(5):
            if bits & (16>>x):
                for dx in range(2):
                    for dy in range(2):
                        put(19+16*(i%13)+2*x+dx,1+16*(i//13)+2*y+dy,65535)
for y in range(256):
    for x in range(256):
        if (y<32 and 16<=x<224) or (68<=y<122 and 100<=x<250):
            pos=skin+2*(spread(x)+2*spread(y))
            image[pos:pos+2]=expected[pos:pos+2]

# The guest's trigonometry and vertex decoding tables come from open-spyro.
lut = image.index(bytes.fromhex('0010ff0ffb0ff50fec0fe10fd40fc40fb10f9c0f'))
header.append(f'enum {{ TABLE_OFFSET={lut-(0x6cc78-0x6bbd4)}, IMAGE_SIZE={len(image)} }};')
for row in (root/'xbox/tests/packs.sha256').read_text().splitlines():
    digest, name = row.split()
    if name.endswith('.json'): continue
    if name.endswith(".cue"): name="Cue"
    header.append(f'#define HASH_{name.split(".")[0]} "{digest}"')
header.append('#define HASH_XBE "'+hashlib.sha256(expected).hexdigest()+'"')
check_image(expected)
(out/'layout.h').write_text('\n'.join(header)+'\n')
(out/'template.dat').write_bytes(image)
(out/'reference.xbe').write_bytes(expected)

# Share the offline decoder with the host build. Collect the coordinates
# directly instead of writing the pose to stdout.
source = Path(sys.argv[2])/'src/native/handasm/ha_RasterizeSpyroModel.c'
body = source.read_text().split('void RasterizeSpyroModel(')[0]
with (out/'pose.inc').open('w') as dst:
    for line in body.splitlines():
        if line.startswith('#include'):
            continue
        if 'HA_SW(fp - 4u, ' in line:
            print('  record_vertex((fp-4)&4095, xyz);',file=dst)
        print(line,file=dst)
        if line.startswith('L_80024C94:'):
            print('  return;',file=dst)
