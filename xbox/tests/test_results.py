from pathlib import Path
from tempfile import TemporaryDirectory
from results import validate
from checks.test_results import files

with TemporaryDirectory() as tmp:
    folder=Path(tmp)
    for name,data in files.items():
        (folder/name).write_text(data)
    with (folder/'Checks.txt').open('a') as f:
        print('timeouts=31 retries=31 memory_errors=0 elapsed_ms=1024',file=f)
        for i in range(35):
            print(f'level={(1+i//6)*10+i%6} samples=3 first_kb=4000 last_kb=5000 low_kb=3500 low_tick=2',file=f)
        print('revisits=17 pickup=1 restores=2 previous_mask=0 snapshots=2 slow_disk=0 max_disk_ms=50 refills=0',file=f)
    audio=folder/'Audio.txt'
    sky=folder/'Native.txt'
    counters='disabled=1 mismatch=0 unavailable=0 busy=0 address=0 rotation=0'
    sky.write_text(sky.read_text().replace('fallback=1','fallback=1 '+counters))
    audio.write_text(audio.read_text().replace('underruns=1 missing_frames=1','underruns=0 missing_frames=0'))
    assert '3500 KiB' in validate(folder)
    for path,old,new in [(audio,'underruns=0','underruns=1'),(audio,'missing_frames=0','missing_frames=5'),
                         (sky,counters,''),(sky,'disabled=1','disabled=2')]:
        original=path.read_text()
        path.write_text(original.replace(old,new))
        try:
            validate(folder)
        except ValueError:
            path.write_text(original)
        else:
            raise AssertionError(old)
print('PASS synthetic alpha exports, missing or inconsistent reasons and starvation rejected')
