from pathlib import Path
import os, subprocess as sp
os.chdir(Path(__file__).resolve().parents[1])
src=Path('play_test.c').read_text().split('int main(void)')[0]
src=src.replace('assert(submitted==3);','assert(submitted>=3);')
src=src.replace('assert(n==sizeof dma_live', 'assert((n==sizeof dma_live || n==4096)').replace(
    'return alloc_error?NULL:dma_live;', '''if(n==sizeof dma_live)return alloc_error?NULL:dma_live;
    if(alloc_error==1 && pages==2)return NULL;
    return dma_live+4096*pages++;''').replace('static Uint8 dma_live', '''static unsigned pages;
static void MmFreeContiguousMemory(void *p){assert(p && pages);--pages;}
static Uint8 dma_live''')
src+=r'''
unsigned audioConnected_audio=1;
#define fopen(path,mode) tmpfile()
#include "game/snapshot.inc"
#undef fopen
int main(int argc,char **argv){
    alloc_error=1;open_live();assert(audio_live.device_error && !device_live);
    assert(!pages && !irq_live);
    if(argc==3){alloc_error=0;audioConnected_audio=0;audio_live.device_error=0;open_live();
        assert(audio_live.device_error==2 && !device_live && !submitted);
        puts("PASS disconnected IRQ blocks playback");return 0;}
    alloc_error=argc==2?2:0;audio_live.device_error=0;
    open_live();
    for(tick=0;tick<11200;tick++)pump_live();
    assert(!out_live.live && !started_travel && !ring_live.callbacks);
    enabled_live=1;
    pump_live();
    assert(out_live.live && started_travel && queued_live(&ring_live)==6400);
    beforePark_qa();assert(!rescues_qa);
    for(unsigned j=0;j<3;j++){tick+=22;irq_live(NULL,NULL);}
    assert(queued_live(&ring_live)==3328);beforePark_qa();
    assert(rescues_qa==1 && queued_live(&ring_live)>=TARGET_live && !ring_live.missing);
    for(unsigned j=0;j<4;j++){tick+=22;irq_live(NULL,NULL);}
    assert(!ring_live.missing);pump_live();
    unsigned start=tick;
    snapshotAudio_audio();assert(!paused && out_live.live);
    for(unsigned t=1;t<=454300;t++){
        tick=start+t;
        if(t%17==0)pump_live();
        if(t*48/1024!=(t-1)*48/1024)irq_live(NULL,NULL);
    }
    assert(!ring_live.missing && !ring_live.underruns && !failed_travel && !stalls_travel);
    assert(completed_live>21700000 && audio_live.nonzero);
    printf("PASS simulated 454.3 seconds, %u frames, %u callbacks, no underruns\n",completed_live,ring_live.callbacks);
    pump_live();tick+=300;pump_live();assert(stalls_travel==1 && !failed_travel);
    tick+=22;irq_live(NULL,NULL);pump_live();
    assert(resumes_travel==1 && !failed_travel);
    tick+=300;pump_live();tick+=300;pump_live();
    assert(stalls_travel==2 && failed_travel);
    tick+=400;pump_live();assert(stalls_travel==2);
    report_live();assert(paused && !out_live.live);
    puts("PASS delayed start, single resume, persistent stall detection and shutdown");
}
'''
sp.run(['cc','-O1','-fsanitize=address,undefined','-fno-sanitize-recover=all','-Igame','-I.','-I../build/native-tools/wasm2c-runtime','-x','c','-','-o','host-build/audio_test'],input=src,text=True,check=True)
sp.run(['host-build/audio_test'],env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'),check=True)
sp.run(['host-build/audio_test','split'],env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'),check=True)
sp.run(['host-build/audio_test','irq','failed'],env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'),check=True)
