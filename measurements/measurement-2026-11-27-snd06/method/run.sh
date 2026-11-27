#!/bin/bash
# run.sh <wt> <scratch>: the SND06 developer runs.
#   1. tosdump/probes/run-psprobe.sh on the pinned oracle (tt, falcontc) and on
#      NewTOS (QEMU raspi4b, the tree's rpi4 release kernel8.img);
#   2. the four retest tables on NewTOS (cargo xtask tosdump bios, each against
#      both pinned references).
# Outputs are copied into the run directory beside method/.
set -u
WT=$1; S=$2
RUN=$(cd "$(dirname "$0")/.." && pwd)
cd "$WT" || exit 1
export PSPROBE_SCRATCH="$S/psprobe"
mkdir -p "$PSPROBE_SCRATCH"
for prof in tt falcontc; do
  rm -rf "$S/oracle-$prof"
  tosdump/probes/run-psprobe.sh emutos "$prof" "$S/oracle-$prof" > "$S/oracle-$prof.stdout" 2>&1
  echo "oracle $prof exit $?"
  mkdir -p "$RUN/oracle-$prof"
  cp "$S/oracle-$prof/PSPROBE.LOG" "$S/oracle-$prof/run.txt" "$S/oracle-$prof/hatari.log" "$RUN/oracle-$prof/"
done
rm -rf "$S/newtos"
tosdump/probes/run-psprobe.sh newtos "$S/newtos" target/aarch64-unknown-none-softfloat/release/kernel8.img \
  > "$S/newtos.stdout" 2>&1
echo "newtos exit $?"
mkdir -p "$RUN/newtos"
cp "$S/newtos/PSPROBE.LOG" "$S/newtos/run.txt" "$S/newtos/BOOT-SERIAL.txt" "$S/newtos/card.img.manifest" "$RUN/newtos/"
REF=$WT/tosdump/reference/EMUTOS-1a7484ab
for p in "bios-r1 BIOS" "bios-core-r1 BIOS-core" "xbios-chardev-r1 XBIOS-chardev" "xbios-system-r1 XBIOS-system"; do
  set -- $p
  rm -rf "$S/tables/newtos-$1"
  mkdir -p "$S/tables"
  cargo xtask tosdump bios "tosdump/cases/$1.tsv" --out "$S/tables/newtos-$1" \
    --reference "$REF-$2.BIN" --reference "$REF-$2-falcontc.BIN" \
    --scratch "$S/tables/scratch-$1" > "$S/tables/newtos-$1.out" 2>&1
  echo "table $1 exit $?"
  mkdir -p "$RUN/tables/newtos-$1"
  cp "$S/tables/newtos-$1.out" "$RUN/tables/newtos-$1/xtask-tosdump.out"
  for f in BIOS.LOG card.img.manifest tosdump-run.txt tosdiff-validate.txt; do
    [ -f "$S/tables/newtos-$1/$f" ] && cp "$S/tables/newtos-$1/$f" "$RUN/tables/newtos-$1/"
  done
  cp "$S/tables/newtos-$1"/tosdiff-*.txt "$RUN/tables/newtos-$1/"
  shasum -a 256 "$S/tables/newtos-$1/BIOS.BIN" "$S/tables/newtos-$1/DUMPBIOS.NAP" | sed "s|$S/||" >> "$RUN/tables/bin.sha256"
done
