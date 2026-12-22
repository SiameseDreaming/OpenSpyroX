#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
export ASAN_OPTIONS=detect_leaks=0 PYTHONDONTWRITEBYTECODE=1
bash upstream/checkout.sh
mkdir -p host-build
flags=(-Wall -Werror -O1 -fsanitize=address,undefined -fno-sanitize-recover=all)
cc "${flags[@]}" -pthread tests/queue.c -o host-build/queue
host-build/queue
host-build/queue fail
host-build/queue transient delay
cc "${flags[@]}" -I. tests/sky.c -o host-build/sky
host-build/sky
bash -e tests/audio.sh
for unit in test ui_test; do
    cc "${flags[@]}" "disc/$unit.c" -o "host-build/${unit}"
    "host-build/${unit}"
done
cc -I. -Isoundtrack soundtrack/input_test.c -Wall -Werror -O2 -o host-build/input
host-build/input
python3 tests/test_results.py
cc "${flags[@]}" -Wno-unused-function tests/profile.c -o host-build/profile
python3 - <<'PY'
from pathlib import Path
import subprocess
import tempfile
with tempfile.TemporaryDirectory() as work:
    subprocess.run([Path('host-build/profile').resolve()], cwd=work, check=True)
PY
python3 tests/test_disc.py
cc "${flags[@]}" tests/startup.c -o host-build/startup
host-build/startup
cc "${flags[@]}" -DOPENSPYROX_DEV tests/startup.c -o host-build/startup-dev
host-build/startup-dev
