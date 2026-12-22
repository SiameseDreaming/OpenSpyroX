#!/usr/bin/env bash
set -euo pipefail
A=$(cd "$(dirname "$0")" && pwd)
python3 "$A/capture.py" "$1" "$2"
sed '/^#include/d; /void RasterizeSpyroModel(/,$d; /HA_SW(fp - 4u, /i\  printf("%x %d %d %d\\n",fp-4,xyz[0],xyz[1],xyz[2]);
/^L_80024C94:/a\  exit(0);
' "$1/src/native/handasm"/ha_RasterizeSpyroModel.c >pose.inc
cc -O2 -ffunction-sections -Wl,--gc-sections -I. -I"$1/src/native/handasm" "$A/model.c" -o pose
"${ASSET_PYTHON:-python3}" "$A/art.py"
cp {atlas,camera,face,lamps,mesh,motion}.inc "$3/"
