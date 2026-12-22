"""Validate a full campaign run. Never infer completion from partial checkpoints."""
import csv
import re
import sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'campaign'))
from trace import read_trace, checkpoints

def require(ok, message):
    if not ok:
        raise ValueError(message)

def fields(text):
    result={}
    for name,value in re.findall(r'(\w+)=(-?\d+)\b',text):
        result.setdefault(name,int(value))
    return result

def check(values, **expected):
    for key,value in expected.items():
        require(values.get(key)==value,f'{key} expected {value}, got {values.get(key)}')

def validate(folder):
    def read(name):
        data=(folder/name).read_text(encoding='ascii')
        require(data.endswith('\n'),name+' truncated')
        return data
    rows=list(csv.DictReader(read(f'Campaign.csv').splitlines()))
    require(len(rows)==35,'missing level rows')
    run=int(rows[0]['run'])
    ticks=int(rows[0]['ticks'])
    require(run>0 and ticks>0,'missing run or ticks')
    for i,row in enumerate(rows):
        check({k:int(v) for k,v in row.items()},run=run,assisted=1,level=10*(1+i//6)+i%6,
              visited=1,returned=int(i%6!=0),rides=5,flights=5,bosses=6,endings=2,credits=2,
              ticks=ticks,last_level=10,state=0,save_enabled=0,commits=0,done=1,error_line=0)
    check(fields(read(f'Checks.txt')),run=run,step=17,route_error=0,hits=20,respawns=4,
          game_over=1,recovered=1,gpu_errors=0,write_errors=0)
    traces=sorted((read_trace(folder/f'Trace{x}.csv') for x in 'AB'),key=lambda r:r['seq'])
    for trace in traces:
        check(trace,run=run,late=0,invalid=0,overflow=0,alloc_fail=0)
    check(traces[1],seq=traces[0]['seq']+1,tick=ticks,level=10,state=0,visited=35,returns=29)
    native=read(f'Native.txt').splitlines()
    require(len(native)==3 and native[0]==f'run={run} credits_mask=fffff','credits coverage')
    notes=[]
    for kind,line in zip(('level','balloon'),native[1:]):
        m=fields(line)
        require(line.startswith(kind+' ') and m['attempted']==m['accepted']+m['fallback']
                and m['accepted']>0 and 0<m['mid']<=m['draws'] and m['fallback']>=0,kind+' coverage')
        notes.append(f"{kind} fallback {m['fallback']}/{m['attempted']}")
    start=fields(read(f'AudioStart.txt'))
    check(start,run=run,irq_connected=1,device_error=0,enabled=1,started=1,invalid=0,stalls=0,stalled=0)
    audio=read(f'Audio.txt')
    a=fields(audio)
    check(a,run_id=run,audio_end=run,started=1,stalls=0,stalled=0,device_error=0,invalid=0,
          cd_error=0,pack_missing=0,asset_damage=0,prefetch_damage=0)
    require(audio.endswith(f'audio_end={run}\n') and a['completed_pcm']>start['completed_pcm']>0
            and a['completions']>start['callbacks']>0 and a['nonzero_samples']>0,'audio progress')
    for name in ('underruns','missing_frames','history_mismatch','gaps_ge_32ms'):
        if a[name]: notes.append(f'REVIEW {name}={a[name]}')
    return f'Run {run} assisted checks passed. '+', '.join(notes)

if __name__=='__main__':
    import argparse
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path,nargs='?',default=Path(__file__).resolve().parents[1]/'game/bin')
    parser.add_argument('--trace',action='store_true')
    args=parser.parse_args()
    if args.trace:
        latest=checkpoints([args.folder/f'Trace{x}.csv' for x in 'AB'])
        if not latest:sys.exit('No intact checkpoint')
        for path,row in latest.values():print('Checkpoint only',path.name,row)
        sys.exit(0)
    try:
        print(validate(args.folder))
    except (OSError, ValueError, TypeError, KeyError, csv.Error) as error:
        sys.exit(f'INCOMPLETE OR FAILED: {error}')
