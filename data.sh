#!/bin/sh
# 3D models -> rendered frames -> tile streams -> ROM banks
set -e
# LITE=1 makes the data for the 1 MB cartridge: 15 fps road, simpler scenery, shorter courses
if [ -n "$LITE" ]; then W="-DLITE -DSTRIDE=2 -DPER=8 -DLENPCT=${LENPCT:-66}"
  V="ham=5 hamr=8 minor=6 minor3=20 th0=110 th1=80 capt=${CAPT:-19} capc=${CAPC:-94}"
else W=; V="ham=3 hamr=5 minor=4 minor3=14 th0=90 th1=60 capt=25 capc=128"; fi
cd "$(dirname "$0")"; mkdir -p gen
O="-O3 -march=native -ffast-math -w"
python3 -c "
import sys;sys.path.insert(0,'tools');from pal import P
open('gen/pal.bin','wb').write(bytes(v for p in P for c in p for v in c))"
gcc $O $W tools/world.c -o tools/world -lm; gcc $O tools/cars.c -o tools/cars -lm; gcc $O tools/ending.c -o tools/ending -lm; g++ -O3 -march=native -w tools/enc.cpp -o tools/enc
bash tools/render.sh; tools/cars; [ -n "$LITE" ] || tools/ending
[ -n "$LITE" ] && export STAGES=0123456
E="$V $ENC"
tools/enc $E >/dev/null; cp gen/combos.txt gen/combos1.txt; DUMP=1 FIXC=1 tools/enc $E | tail -3; python3 tools/pack.py
