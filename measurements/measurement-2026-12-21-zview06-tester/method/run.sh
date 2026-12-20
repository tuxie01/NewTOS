#!/usr/bin/env bash
# run.sh <tag> <TOS path of the image> <bootargs> [<max seconds>]
#
# One QEMU raspi4b run of zView on one image (TASK/ZVIEW06). A fresh card
# from tools/mkcard.sh (the call below is the only card recipe of this run):
# C:\ZVLAUNCH.NAP + C:\ZVARG.TXT (= <TOS path>), C:\ZVIEW\ (the worktree's
# zView build + its sample images as C:\ZVIEW\SAMPLES\), C:\IMAGES\ (the GIFs
# of $AGENT_DIR/card-in and $AGENT_DIR/synth). NEWDESK.INF #Z starts
# ZVLAUNCH.NAP, which starts C:\ZVIEW\ZVIEW.NAP with the image via shel_write
# (measurements/measurement-2026-10-06-zview-m4/method/zvlaunch.c).
#
# End marker (no fixed wait): zView loads its ten codecs (ten "[exec]
# launching" lines after "starting C:\ZVIEW\ZVIEW.NAP" on the serial line),
# then opens the picture window or its alert. Nothing on the serial line
# marks that, so after the last codec start the screen is sampled every 2 s
# (QMP screendump) and the run ends when three samples in a row are
# identical; the last sample is the run's screendump. A crash report ends the
# run at once (plus memory dumps, as in the cause run). <max seconds>
# (default 120) is only a safety net.
#
# Environment: AGENT_DIR = the worker's scratch directory (gitignored),
# holding out/kernel8-rpi4.img, out/ZVLAUNCH.NAP, card-in/*.GIF, synth/*.GIF
# (method/prepare.sh fills out/ and synth/; card-in/ is downloaded by hand,
# see RUNINFO.TXT). Results: <run dir>/serial/<tag>.log,
# <run dir>/screendumps/<tag>.png, method/card-<tag>.manifest.
set -uo pipefail
T=$1; ARG=$2; APP=$3; SECS=${4:-120}
: "${AGENT_DIR:?set AGENT_DIR to the worker scratch directory}"
A=$AGENT_DIR
R=$(cd "$(dirname "$0")/.." && pwd)                 # this run directory
WT=$(cd "$R/../.." && pwd)                          # the repository (worktree)
RM=$WT/measurements/measurement-2026-12-20-zview06  # NEWDESK.INF, qmp.py of the cause run
ZV=$WT/sdk/zview/build/dist/ZVIEW
SMP=$WT/sdk/zview/build/samples/IMAGES
mkdir -p "$A/run" "$R/serial" "$R/screendumps"
CARD=$A/run/card-$T.img
printf '%s\r\n' "$ARG" > "$A/run/ZVARG-$T.TXT"
pairs=(ZVLAUNCH.NAP=$A/out/ZVLAUNCH.NAP ZVARG.TXT=$A/run/ZVARG-$T.TXT
       ZVIEW/ZVIEW.NAP=$ZV/ZVIEW.NAP ZVIEW/ZVIEW.RSC=$ZV/ZVIEW.RSC)
for f in "$ZV"/CODECS/*.NLD; do pairs+=(ZVIEW/CODECS/$(basename "$f")=$f); done
for f in "$ZV"/ICONS/*.GOD; do pairs+=(ZVIEW/ICONS/$(basename "$f")=$f); done
for f in "$SMP"/*; do pairs+=(ZVIEW/SAMPLES/$(basename "$f")=$f); done
for f in "$A"/card-in/*.GIF "$A"/synth/*.GIF; do pairs+=(IMAGES/$(basename "$f")=$f); done
( cd "$WT" && tools/mkcard.sh "$CARD" "$RM/method/NEWDESK.INF" "${pairs[@]}" ) > "$A/run/mkcard-$T.log" 2>&1 \
  || { cat "$A/run/mkcard-$T.log"; exit 1; }
cp "$CARD.manifest" "$R/method/card-$T.manifest"
LOG=$R/serial/$T.log; SOCK=$A/run/q-$T.sock; rm -f "$LOG" "$SOCK"
qemu-system-aarch64 -M raspi4b -no-reboot -display none -append "$APP" -kernel "$A/out/kernel8-rpi4.img" \
  -drive file="$CARD",if=sd,format=raw -serial file:"$LOG" -qmp unix:"$SOCK",server=on,wait=off &
P=$!
shot() { python3 -I "$RM/method/qmp.py" "$SOCK" \
  "{\"execute\":\"screendump\",\"arguments\":{\"filename\":\"$1\",\"format\":\"png\"}}" > /dev/null; }
codecs() { awk '/starting C:\\ZVIEW\\ZVIEW.NAP/{s=1} s && /\[exec\] launching/{n++} END{print n+0}' "$LOG" 2>/dev/null; }
NC=$(ls "$ZV"/CODECS/*.NLD | wc -l | tr -d ' ')
start=$SECONDS; why="safety net ${SECS}s"; last=""; same=0
while [ $((SECONDS - start)) -lt "$SECS" ]; do
  sleep 1
  kill -0 $P 2>/dev/null || { why="qemu exited"; break; }
  if grep -Eq 'Bus Error|\[crash\]|panic' "$LOG" 2>/dev/null; then sleep 2; why="crash report"; break; fi
  [ "$(codecs)" -ge "$NC" ] || continue
  sleep 1
  shot "$A/run/sample-$T.png"
  h=$(shasum -a 256 "$A/run/sample-$T.png" | cut -d' ' -f1)
  if [ "$h" = "$last" ]; then same=$((same + 1)); else same=1; last=$h; fi
  [ $same -ge 3 ] && { why="screen stable"; break; }
done
shot "$R/screendumps/$T.png"
CR=$(grep -m1 '^\[crash\]' "$LOG")
if [ -n "$CR" ]; then
  PC=$(printf '%s' "$CR" | sed -n 's/.* pc=\(0x[0-9a-f]*\).*/\1/p')
  FAR=$(printf '%s' "$CR" | sed -n 's/.*far=Some(\([0-9]*\)).*/\1/p')
  B=$(( (PC & ~0xffff) - 0x20000 )); FP=$(( (FAR & ~0xfff) - 0x2000 ))
  python3 -I "$RM/method/qmp.py" "$SOCK" \
    "{\"execute\":\"pmemsave\",\"arguments\":{\"val\":$B,\"size\":393216,\"filename\":\"$A/run/pcregion-$T.bin\"}}" \
    "{\"execute\":\"pmemsave\",\"arguments\":{\"val\":$FP,\"size\":16384,\"filename\":\"$A/run/faultpage-$T.bin\"}}" > /dev/null
  echo "crash pc=$PC far=$(printf 0x%x "$FAR"); memory dumps in $A/run/"
fi
kill $P 2>/dev/null; sleep 1; kill -9 $P 2>/dev/null
echo "card $T after: $(shasum -a 256 "$CARD" | cut -d' ' -f1)"
rm -f "$CARD" "$CARD.manifest" "$SOCK" "$A/run/sample-$T.png"
echo "end $T: $why after $((SECONDS - start))s, screendump $(shasum -a 256 "$R/screendumps/$T.png" | cut -d' ' -f1)"
