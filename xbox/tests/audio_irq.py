"""Exercise the actual driver interrupt handler with simulated AC97 status bytes."""
from pathlib import Path
import subprocess
import tempfile

driver = Path('game/audio.c').read_text()
state = driver[driver.index('static volatile unsigned int analogBufferCount;'):
               driver.index('static KINTERRUPT')]
handler = driver[driver.index('static BOOLEAN __stdcall ISR'):driver.index('void XDumpAudioStatus')]
test = r'''
#include <stdbool.h>
#include <assert.h>
#define __stdcall
#define TRUE 1
typedef int BOOLEAN, PKINTERRUPT, PVOID;
typedef struct { unsigned char *mmio; } AC97_DEVICE;
static unsigned char regs[512];
static AC97_DEVICE ac97Device = {regs};
static int callbacks;
#define KeInsertQueueDpc(a,b,c) (++callbacks)
''' + state + handler + r'''
static void interrupt(unsigned pcm, unsigned spdif) {
    regs[0x116] = pcm;
    regs[0x176] = spdif;
    ISR(0, 0);
}
int main(void) {
    analogBufferCount = 3;
#ifndef OPENSPYROX_XEMU
    digitalBufferCount = 3;
#endif
    interrupt(0, 0);
    assert(callbacks == 0);
    for (int n = 0; n < 3; n++) interrupt(8, 0);
#ifndef OPENSPYROX_XEMU
    assert(callbacks == 0);
    for (int n = 0; n < 3; n++) interrupt(0, 8);
#endif
    assert(callbacks == 3);
    interrupt(8, 8);
    assert(callbacks == 3);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / 'irq'
    for mode, flags in [('Xbox', []), ('xemu', ['-DOPENSPYROX_XEMU'])]:
        subprocess.run(['cc', '-Wall', '-Werror', *flags, '-xc', '-', '-o', exe],
                       input=test, text=True, check=True)
        subprocess.run([exe], check=True)
        print('PASS', mode, 'AC97 completion handling')
