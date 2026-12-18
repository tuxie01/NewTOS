#!/bin/bash
# newtos-runs.sh <wt> <scratch>: bios-sysvars-hw-r1.tsv on NewTOS (QEMU
# raspi4b, cargo xtask tosdump, kernel rpi4 release of the tree, no features)
# against its two references; and bios-sysvars-r1.tsv against its own as the
# regression bar (0 of 54 differ, measurements/measurement-2026-11-20-bios21).
# Text outputs are copied into runs/newtos-<table>/.
# (Adapted from measurements/measurement-2026-11-20-bios21/method/newtos-runs.sh.)
set -u
WT=$1; S=$2
RUN=$(cd "$(dirname "$0")/.." && pwd)/runs
REF=$WT/tosdump/reference/EMUTOS-1a7484ab
cd "$WT" || exit 1
for p in "bios-sysvars-hw-r1 BIOS-sysvars-hw" "bios-sysvars-r1 BIOS-sysvars"; do
  set -- $p
  echo "=== $1"
  cargo xtask tosdump bios tosdump/cases/$1.tsv --out "$S/newtos-$1" \
    --reference $REF-$2.BIN --reference $REF-$2-falcontc.BIN \
    --scratch "$S/scratch" > "$S/newtos-$1.out" 2>&1
  echo "exit $?"
  mkdir -p "$RUN/newtos-$1"
  cp "$S/newtos-$1.out" "$RUN/newtos-$1/xtask-tosdump.out"
  for f in BIOS.LOG BOOT-SERIAL.txt card.img.manifest tosdump-run.txt tosdiff-validate.txt qemu-stderr.txt; do
    [ -f "$S/newtos-$1/$f" ] && cp "$S/newtos-$1/$f" "$RUN/newtos-$1/"
  done
  cp "$S/newtos-$1"/tosdiff-*.txt "$RUN/newtos-$1/"
  python3 -I "$(dirname "$0")/decode-peek.py" "$S/newtos-$1/BIOS.BIN" tosdump/cases/$1.tsv > "$RUN/newtos-$1/decoded.txt"
  shasum -a 256 "$S/newtos-$1/BIOS.BIN" "$S/newtos-$1/DUMPBIOS.NAP" | sed "s|$S/||" >> "$RUN/newtos-bin.sha256"
done
