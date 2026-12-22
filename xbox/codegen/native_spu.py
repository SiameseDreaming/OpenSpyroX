import sys
"""Build the native probe from the same local PsyZ source without its platform shims."""
from pathlib import Path
root=Path(sys.argv[1])
src=root/'psyz/src/psyz'
reg=(root/'decomp/src/libspu/libspu_private.h').read_text()
voice=(src/'spu_voice.h').read_text()
mix=(src/'psyz_spu.c').read_text()
def part(s,a,b):
    return s[s.index(a):s.index(b,s.index(a))]
text='''/* Generated from PsyZ. No CD device or pointer into live guest state. */
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef struct {short left,right;} SpuVolume;
#define PSYZ_SPU_RAM_SIZE 524288
#define PSYZ_SPU_NUM_VOICES 24
#define NUM_VOICES 24
#define LOG_ONCE(...) ((void)0)
'''
text+='\n'.join(l for l in reg.splitlines() if l.startswith(('#define SPU_CTRL_MASK_CD_AUDIO_ENABLE ', '#define SPU_CTRL_MASK_MUTE_SPU ', '#define SPU_CTRL_MASK_REVERB_MASTER_ENABLE ')))+'\n'
text+=part(reg,'typedef struct tagSpuVoiceRegister','#ifndef __psyz')
text+='static union SpuUnion bank_live;\nstatic union SpuUnion *_spu_RXX=&bank_live;\n'
text+=(src/'spu_gauss.h').read_text()+'\n'
text+=part(voice,'// One ADPCM block','static inline unsigned spu_voice_envelope_fire')
text+=part(mix,'#define N_CHANNELS','u8* Psyz_SpuGetRam')
text+=mix[mix.index('static void write_capture'):].replace('void Psyz_SpuPullSamples','static void mix_live')
text=text.replace("(((prev * f0) >> 5) + ((prev2 * f1) >> 5) >> 1)", "((((prev * f0) >> 5) + ((prev2 * f1) >> 5)) >> 1)")
text=text.replace("*(short*)&spu.ram[addr] = val;", "memcpy(&spu.ram[addr], &val, 2);")
text=text.replace('} spu;', """} shadow_live;
#ifdef X_live_MIX_TEST
static __typeof__(shadow_live) *state_live=&shadow_live;
#else
static __typeof__(shadow_live) *state_live;
#endif
#define spu (*state_live)""")
# Only key-on can activate a voice, and it runs on the parked worker.
# Check deactivation within each sample and keep ascending mixing order.
tick=text.index('static void spu_tick(short* out)')
ref=text[tick:]
text=text[:tick]+ref.replace('spu_tick(short* out)', 'spu_tick(short* out,const unsigned char *indices,unsigned count)').replace(
    'for (int v = 0; v < PSYZ_SPU_NUM_VOICES; v++) {',
    'for(unsigned j=0;j<count;j++){ int v=indices[j];').replace(
    'for (int i = 0; i < num_frames; i++) {',
    'unsigned char indices[24];unsigned count=0;for(unsigned v=0;v<24;v++)if(spu.voice[v].active)indices[count++]=v;\n    for (int i = 0; i < num_frames; i++) {').replace(
    'spu_tick(&out[i * 2]);','spu_tick(&out[i * 2],indices,count);')
assert text.count('indices[count++]')==1 and text.count('int v=indices[j]')==1
out=Path('host-build/native_spu.inc')
if not out.exists() or out.read_text()!=text:out.write_text(text)
