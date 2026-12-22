"""Synthetic fixtures only. No real console output is written or required."""
from tempfile import TemporaryDirectory
from pathlib import Path
if __package__:
    from .results import validate
else:
    from results import validate
from trace import FIELDS

files={
'Campaign.csv':'run,assisted,level,visited,returned,rides,flights,bosses,endings,credits,ticks,last_level,state,save_enabled,commits,done,error_line\n'+''.join(
    f'999,1,{10*(1+i//6)+i%6},1,{int(i%6!=0)},5,5,6,2,2,30000,10,0,0,0,1,0\n' for i in range(35)),
'Checks.txt':'run=999 step=17 route_error=0 hits=20 respawns=4 game_over=1 recovered=1 gpu_errors=0 write_errors=0\n',
'Native.txt':'run=999 credits_mask=fffff\n'+''.join(f'{k} attempted=9 accepted=8 fallback=1 draws=16 mid=8\n' for k in ('level','balloon')),
'AudioStart.txt':'run=999 irq_connected=1 device_error=0 enabled=1 started=1 invalid=0 completed_pcm=2 callbacks=1 stalls=0 stalled=0\n',
'Audio.txt':'started=1 stalls=0 stalled=0 completed_pcm=8 completions=4 run_id=999 device_error=0 invalid=0 cd_error=0 pack_missing=0 asset_damage=0 prefetch_damage=0 nonzero_samples=4 underruns=1 missing_frames=1 history_mismatch=0 gaps_ge_32ms=0\naudio_end=999\n'}
for n,k in enumerate('AB'):
    files[f'Trace{k}.csv']=','.join(FIELDS)+'\n'+''.join(
        f'999,0,{j},{29998+j},10,10,0,1,-1,35,29,4096,123,0,0,0,0\n' for j in range(1,n+2))
with TemporaryDirectory() as tmp:
    folder=Path(tmp)
    for file,data in files.items():(folder/file).write_text(data)
    assert 'REVIEW underruns=1' in validate(folder)
    def reject(file,bad):
        path=folder/file
        path.write_text(bad)
        try:validate(folder)
        except ValueError:pass
        else:raise AssertionError(file)
        path.write_text(files[file])
    for file,data in files.items():
        reject(file,data[:-1])
        reject(file,data.replace('999','998'))
    for file,old,new in [('Checks.txt','hits=20','hits=19'),('Checks.txt','gpu_errors=0','gpu_errors=1'),
            ('Campaign.csv',',64,',',63,'),('Audio.txt','stalls=0','stalls=1'),
            ('Native.txt','fffff','ffffe'),('Campaign.csv',',0,0,1,0\n',',0,1,1,0\n')]:
        reject(file,files[file].replace(old,new))
print('PASS synthetic full report and 20 malformed, mixed-run or failed reports')
