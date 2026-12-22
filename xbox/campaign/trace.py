"""Read the last intact checkpoint from one run. A trace is never a completion pass."""
import argparse
import csv
from pathlib import Path

FIELDS='run late seq tick level next state phase stream visited returns free_kb vertices invalid overflow alloc_fail underruns'.split()

def read_trace(path):
    data=path.read_bytes()
    if not data.endswith(b'\n'):
        raise ValueError('truncated row')
    table=list(csv.reader(data.decode('ascii').splitlines()))
    if not table or table[0]!=FIELDS or not 2<=len(table)<=17:
        raise ValueError('bad header or row count')
    rows=[]
    for line in table[1:]:
        if len(line)!=len(FIELDS):
            raise ValueError('bad column count')
        row=dict(zip(FIELDS,map(int,line)))
        if not row['run'] or row['late'] not in (0,1) or row['seq']<1 or row['tick']<1:
            raise ValueError('invalid run metadata')
        if rows and (row['run']!=rows[0]['run'] or row['late']!=rows[0]['late'] or
                     row['seq']!=rows[-1]['seq']+1 or row['tick']<=rows[-1]['tick']):
            raise ValueError('mixed or out-of-order rows')
        rows.append(row)
    if min(16,rows[-1]['seq'])!=len(rows):
        raise ValueError('incomplete history')
    return rows[-1]

def checkpoints(paths):
    # Keep a previous run separate if the console stopped before replacing
    # both files. Run IDs are not chronological timestamps.
    best={}
    for path in paths:
        try:
            row=read_trace(path)
        except (OSError,ValueError,csv.Error) as e:
            print(f'{path.name} unavailable ({e})')
            continue
        key=(row['run'],row['late'])
        if key not in best or row['seq']>best[key][1]['seq']:
            best[key]=path,row
    return best

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory',type=Path)
    folder=parser.parse_args().directory
    results=checkpoints([folder/f'Trace{x}.csv' for x in 'AB'])
    if not results:raise SystemExit('No intact checkpoint')
    for path,row in results.values():
        print(path.name,' '.join(f'{k}={v}' for k,v in row.items()))
