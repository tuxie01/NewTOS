#!/usr/bin/env bash
# run.sh <tag> <TOS path of the image> <bootargs> <max seconds>
# One QEMU raspi4b run: a fresh card from tools/mkcard.sh (the call below is
# the only card recipe of this run), NEWDESK.INF #Z = C:\ZVLAUNCH.NAP, which
# reads C:\ZVARG.TXT (= <TOS path>) and starts C:\ZVIEW\ZVIEW.NAP with it via
# shel_write (measurements/measurement-2026-10-06-zview-m4/method/zvlaunch.c).
# Stops 10 s after a crash report on the serial line or after <max seconds>,
# takes a QMP screendump, keeps the card manifest, deletes the card.
set -uo pipefail
T=$1; ARG=$2; APP=$3; SECS=$4
WS=/Volumes/Daten/Development/PiRusTOS
WT=$WS/.claude/worktrees/agent-a8ddb3a640e53615b
A=$WS/target-agents/agent-a8ddb3a640e53615b
R=$WT/measurements/measurement-2026-12-20-zview06
ZV=$WS/sdk/zview/build/dist/ZVIEW            # the shipped 0.7.1/0.7.2 zView build
mkdir -p $A/run; CARD=$A/run/card-$T.img
printf '%s\r\n' "$ARG" > $A/run/ZVARG-$T.TXT
pairs=(ZVLAUNCH.NAP=$A/out/ZVLAUNCH.NAP ZVARG.TXT=$A/run/ZVARG-$T.TXT
       ZVIEW/ZVIEW.NAP=$ZV/ZVIEW.NAP ZVIEW/ZVIEW.RSC=$ZV/ZVIEW.RSC)
for f in $ZV/CODECS/*.NLD; do pairs+=(ZVIEW/CODECS/$(basename $f)=$f); done
for f in $ZV/ICONS/*.GOD; do pairs+=(ZVIEW/ICONS/$(basename $f)=$f); done
for f in $A/card-in/*.GIF; do pairs+=(IMAGES/$(basename $f)=$f); done
( cd $WT && tools/mkcard.sh $CARD $R/method/NEWDESK.INF "${pairs[@]}" ) > $A/run/mkcard-$T.log 2>&1 || { cat $A/run/mkcard-$T.log; exit 1; }
cp $CARD.manifest $R/method/card-$T.manifest
LOG=$R/serial/$T.log; rm -f $LOG $A/run/q-$T.sock
qemu-system-aarch64 -M raspi4b -no-reboot -display none -append "$APP" -kernel $A/out/kernel8-rpi4.img \
  -drive file=$CARD,if=sd,format=raw -serial file:$LOG -qmp unix:$A/run/q-$T.sock,server=on,wait=off &
P=$!
t=0
while [ $t -lt $SECS ]; do
  sleep 5; t=$((t+5))
  kill -0 $P 2>/dev/null || { echo "qemu exited at ${t}s"; break; }
  if grep -Eq 'Bus Error|\[crash\]|panic' $LOG 2>/dev/null; then sleep 10; t=$((t+10)); echo "crash seen, stop at ~${t}s"; break; fi
done
python3 -I $R/method/qmp.py $A/run/q-$T.sock "{\"execute\":\"screendump\",\"arguments\":{\"filename\":\"$R/screendumps/$T.png\",\"format\":\"png\"}}"
# On a crash: two physical memory dumps (VA = PA in the user pools,
# [mm] line "pools mapped VA = PA"): 384 KiB around pc (the module that
# runs there is identified by matching every codec's .text against it,
# method/find-module.py) and 16 KiB from two pages below the fault page up (the libshare sbrk block, what a
# machine without memory protection would have read there).
CR=$(grep -m1 '^\[crash\]' $LOG)
if [ -n "$CR" ]; then
  PC=$(printf '%s' "$CR" | sed -n 's/.* pc=\(0x[0-9a-f]*\).*/\1/p')
  FAR=$(printf '%s' "$CR" | sed -n 's/.*far=Some(\([0-9]*\)).*/\1/p')
  B=$(( (PC & ~0xffff) - 0x20000 )); FP=$(( (FAR & ~0xfff) - 0x2000 ))
  echo "crash pc=$PC far=$(printf 0x%x $FAR); dump pc region 0x$(printf %x $B)+0x60000, fault region 0x$(printf %x $FP)+0x4000" | tee $A/run/dumps-$T.txt
  python3 -I $R/method/qmp.py $A/run/q-$T.sock \
    "{\"execute\":\"pmemsave\",\"arguments\":{\"val\":$B,\"size\":393216,\"filename\":\"$A/run/pcregion-$T.bin\"}}" \
    "{\"execute\":\"pmemsave\",\"arguments\":{\"val\":$FP,\"size\":16384,\"filename\":\"$A/run/faultpage-$T.bin\"}}"
  echo "pcregion_base=$B" >> $A/run/dumps-$T.txt
fi
kill $P 2>/dev/null; sleep 1; kill -9 $P 2>/dev/null
echo "card $T after: $(shasum -a 256 $CARD | cut -d' ' -f1)"
rm -f $CARD $CARD.manifest $A/run/q-$T.sock
echo "end $T after ~${t}s"
