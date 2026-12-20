#!/usr/bin/env bash
# prepare.sh -- inputs of run.sh in $AGENT_DIR (TASK/ZVIEW06):
#   out/kernel8-rpi4.img  `cargo xtask build --board rpi4 --release` of this tree
#   out/ZVLAUNCH.NAP      the cause run's launcher (build-zvlaunch.sh there)
#   card-in/FROGH199.GIF  control image (the cause run's mk-control.py)
#   synth/TI.GIF, synth/TICUT.GIF  interlaced GIF, intact and cut inside its
#                         LZW data (mk-interlaced.py, needs Python + Pillow)
# The reporter's three GIFs must already be in card-in/ (RUNINFO.TXT: where
# from, sha256); this script checks them. zView itself: sdk/zview/build-zview.sh.
set -euo pipefail
: "${AGENT_DIR:?set AGENT_DIR to the worker scratch directory}"
A=$AGENT_DIR; M=$(cd "$(dirname "$0")" && pwd); WT=$(cd "$M/../../.." && pwd)
RM=$WT/measurements/measurement-2026-12-20-zview06/method
mkdir -p "$A/out" "$A/synth" "$A/card-in"
( cd "$WT" && cargo xtask build --board rpi4 --release ) | tail -1
cp "$WT/target/aarch64-unknown-none-softfloat/release/kernel8.img" "$A/out/kernel8-rpi4.img"
bash "$RM/build-zvlaunch.sh" "$A/out/ZVLAUNCH.NAP"
( cd "$A/card-in" && shasum -a 256 -c - ) <<'SUMS'
ac6cc305eaec14b7d76740d079a74a71d5770d041a076be3464b04ad09143d2b  FROG.GIF
d80a8d4fb5d9f22dc65c2ba42ce261d797f90ce255dd46ee64dcbc9adc9af0d0  ENLWFIS.GIF
77e25f9b4f904421a090e4f9b5af6ae50efa51aad96d274cee3c8b3cc482643b  ENLWOFIS.GIF
SUMS
python3 -I "$RM/mk-control.py" "$A/card-in/FROG.GIF" "$A/card-in/FROGH199.GIF"
python3 "$M/mk-interlaced.py" "$A/synth"
shasum -a 256 "$A"/out/* "$A"/card-in/* "$A"/synth/*
