"""Require alpha reason counters and uninterrupted campaign audio."""
import sys
from pathlib import Path

sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from persistence.results import validate as campaign
from checks.results import fields, require

def validate(folder):
    summary = campaign(folder)
    reasons = ('disabled', 'mismatch', 'unavailable', 'busy', 'address', 'rotation')
    for row in (folder/'Native.txt').read_text().splitlines()[1:]:
        values = fields(row)
        require(all(values.get(k,-1)>=0 for k in reasons), 'missing alpha counters')
        require(sum(values[k] for k in reasons)==values['fallback'], 'fallback count mismatch')
    audio = fields((folder/'Audio.txt').read_text())
    require(audio['underruns']==audio['missing_frames']==0,
            f"Audio starvation, {audio['underruns']} underruns and {audio['missing_frames']} frames missing")
    return summary

if __name__=='__main__':
    if len(sys.argv)!=2:
        sys.exit('Usage: python3 tests/results.py /path/to/full/exports')
    try:
        print(validate(Path(sys.argv[1])))
    except (OSError,KeyError,ValueError,TypeError) as e:
        sys.exit(f'INCOMPLETE OR FAILED: {e}')
