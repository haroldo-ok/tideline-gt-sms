#!/bin/sh
# builds TidelineGT.sms from gen/ + src/  (LITE=1: TidelineGT_1MB.sms, after LITE=1 sh data.sh)
set -e
D=${DEVKITSMS:-$HOME/.devkitsms}; cd "$(dirname "$0")"; mkdir -p obj
sdasz80 -g -o -Igen obj/video.rel src/video.s
[ -n "$LITE" ] && { L=-DLITE; OUT=TidelineGT_1MB.sms; } || { L=; OUT=TidelineGT.sms; }
F="-c $L -mz80 -I$D/include -Igen --peep-file $D/include/peep-rules.txt --max-allocs-per-node 50000"
sdcc $F src/main.c -o obj/main.rel; sdcc $F gen/data.c -o obj/data.rel
sdcc -o obj/game.ihx -mz80 --no-std-crt0 --data-loc 0xC000 $D/lib/crt0_sms.rel obj/main.rel obj/video.rel obj/data.rel $D/lib/SMSlib.lib
$D/bin/ihx2sms obj/game.ihx obj/code.sms
python3 tools/mkrom.py obj/code.sms gen/data.bin $OUT
