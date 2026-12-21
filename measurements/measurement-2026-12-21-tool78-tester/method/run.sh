#!/usr/bin/env bash
# run.sh <planes> <max seconds>  -- one QEMU raspi4b run of VDIBAUTO.NAP (TASK/TOOL78).
# A fresh card from tools/mkcard.sh (the call below is the only card recipe of
# this run) with C:\VDIBAUTO.NAP and NEWDESK.INF #Z = C:\VDIBAUTO.NAP; boot
# arguments "serial=on vdiplanes=<planes>". The end marker is the shell's
# "sh_ldapp: 'C:\VDIBAUTO.NAP' exited with rc=<n>" line in the serial log (or a
# crash/panic line); no fixed sleep. A QMP screendump is taken once, 120 s
# after the program started (the bench window mid-run). After the end the
# card's VDIBENCH.VBR and VDIBAUTO.LOG are copied out with mtools (C: at
# LBA 63), the card's sha256 after the run is printed, the card is deleted.
set -uo pipefail
PL=$1; SECS=$2; T=vdiplanes$PL
WS=/Volumes/Daten/Development/PiRusTOS
WT=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a1f2773b5ecb2529e/wt
A=$WS/target-agents/agent-a1f2773b5ecb2529e
R=$WS/measurements/measurement-2026-12-21-tool78-tester
KIMG=$WT/target/aarch64-unknown-none-softfloat/release/kernel8.img
NAP=$WT/sdk/apps/vdibench/build/VDIBAUTO.NAP
mkdir -p $A/run; CARD=$A/run/card-$T.img
( cd $WT && tools/mkcard.sh $CARD $R/method/NEWDESK.INF VDIBAUTO.NAP=$NAP ) > $A/run/mkcard-$T.log 2>&1 || { cat $A/run/mkcard-$T.log; exit 1; }
cp $CARD.manifest $R/method/card-$T.manifest
echo "kernel8.img $(shasum -a 256 $KIMG | cut -d' ' -f1)"
echo "VDIBAUTO.NAP $(shasum -a 256 $NAP | cut -d' ' -f1)"
LOG=$R/serial/$T.log; SOCK=$A/run/q-$T.sock; rm -f $LOG $SOCK
qemu-system-aarch64 -M raspi4b -no-reboot -display none -append "serial=on vdiplanes=$PL" -kernel $KIMG \
  -drive file=$CARD,if=sd,format=raw -serial file:$LOG -qmp unix:$SOCK,server=on,wait=off &
P=$!
t=0; started=-1; shot=0; end=timeout
while [ $t -lt $SECS ]; do
  sleep 5; t=$((t+5))
  kill -0 $P 2>/dev/null || { end="qemu exited"; break; }
  if [ $started -lt 0 ] && grep -q "starting C:.VDIBAUTO.NAP" $LOG 2>/dev/null; then started=$t; fi
  if [ $started -ge 0 ] && [ $shot = 0 ] && [ $((t - started)) -ge 120 ]; then
    python3 -I $R/method/qmp.py $SOCK "{\"execute\":\"screendump\",\"arguments\":{\"filename\":\"$R/screendumps/$T-midrun.png\",\"format\":\"png\"}}" >/dev/null
    shot=1
  fi
  if grep -Eq "VDIBAUTO.NAP' exited with rc=" $LOG 2>/dev/null; then end="exit line"; break; fi
  if grep -Eq '^\[PANIC\]|^\[EXC\]|^\[crash\] slot' $LOG 2>/dev/null; then end="abnormal"; sleep 5; break; fi
done
echo "end: $end after ~${t}s (program started at ~${started}s)"
grep -a "VDIBAUTO.NAP' exited with rc=" $LOG
kill $P 2>/dev/null; sleep 1; kill -9 $P 2>/dev/null; wait $P 2>/dev/null
echo "card $T after: $(shasum -a 256 $CARD | cut -d' ' -f1)"
mdir -i $CARD@@32256 ::/
for f in VDIBENCH.VBR VDIBAUTO.LOG; do mcopy -n -i $CARD@@32256 ::/$f $R/results/$T-$f 2>/dev/null || echo "missing on the card: $f"; done
rm -f $CARD $CARD.manifest $SOCK
