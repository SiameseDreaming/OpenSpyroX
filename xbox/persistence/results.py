"""Validate complete console exports, retaining the audio and journal checks."""
import csv
import sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root))
from checks.results import fields,check,require,validate as base

def validate(folder):
    summary=base(folder)
    with (folder/'Campaign.csv').open() as f:
        ticks=int(next(csv.DictReader(f))['ticks'])
    lines=(folder/'Checks.txt').read_text().splitlines()
    require(len(lines)==38,'incomplete memory report')
    info=fields(lines[1])
    check(info,timeouts=31,retries=31,memory_errors=0)
    require(info['elapsed_ms']>0,'missing elapsed time')
    extra=fields(lines[-1])
    check(extra,revisits=17,restores=2)
    require(extra['pickup']>0 and extra['snapshots']>0 and 0<=extra['previous_mask']<=3,'missing pickup or storage evidence')
    require(min(extra[k] for k in ('slow_disk','max_disk_ms','refills'))>=0,'missing timing evidence')
    from trace import read_trace
    expected=max(read_trace(folder/f'Trace{k}.csv')['seq'] for k in 'AB')
    check(extra,snapshots=expected)
    samples=[]
    for i,line in enumerate(lines[2:-1]):
        m=fields(line)
        check(m,level=(1+i//6)*10+i%6)
        require(m['samples']>0 and 0<m['low_tick']<=ticks and
                0<=m['low_kb']<=min(m['first_kb'],m['last_kb']),'invalid memory sample')
        samples.append((m['low_kb'],m['level'],m['low_tick']))
    low,level,tick=min(samples)
    print(f"17 revisits, pickup {extra['pickup']}, two restores, prior profile mask {extra['previous_mask']}. "
          f"Journal peak {extra['max_disk_ms']} ms, slow writes {extra['slow_disk']}, early refills {extra['refills']}.")
    return (summary+f" Five timeout/retry pairs. {info['elapsed_ms']/1000:.1f}s. "
            f"Minimum sampled free memory {low} KiB at level {level}, tick {tick}.")

if __name__=='__main__':
    try:
        print(validate(Path(sys.argv[1]) if len(sys.argv)>1 else root/'game/bin'))
    except (OSError,KeyError,ValueError,TypeError,csv.Error) as e:
        sys.exit(f'INCOMPLETE OR FAILED: {e}')
