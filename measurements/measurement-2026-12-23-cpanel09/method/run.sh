#!/usr/bin/env bash
# run.sh KERNEL8 IMG OUTDIR TAG TIMEOUT_S SPEC...
set -uo pipefail
HERE=$(cd "$(dirname "$0")" && pwd)
KERNEL8="$1"; IMG="$2"; OUTDIR="$3"; TAG="$4"; TMO="$5"; shift 5
mkdir -p "$OUTDIR"; export IMG; LOG="$OUTDIR/$TAG-serial.log"; SOCK="$TAG.sock"; cd "$OUTDIR"
rm -f "$LOG" "$SOCK"
qemu-system-aarch64 -M raspi4b -no-reboot -display none -serial file:"$LOG" -kernel "$KERNEL8" -append "${APPEND:-serial=on}" \
  ${GLOB:-} -drive file="$IMG",if=sd,format=raw -qmp unix:"$SOCK",server,nowait &
QPID=$!
python3 "$HERE/shots.py" "$SOCK" "$LOG" "$OUTDIR" "$TMO" "$@"; RC=$?
sleep 1; kill -9 $QPID 2>/dev/null; wait $QPID 2>/dev/null; rm -f "$SOCK"; echo "rc=$RC"
