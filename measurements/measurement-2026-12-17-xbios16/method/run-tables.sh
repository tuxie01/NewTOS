#!/bin/bash
# run-tables.sh <tree> <outdir>: four tables on raspi4b against both frozen references, one QEMU at a time
WT=$1; S=$2; cd "$WT" || exit 1; mkdir -p "$S"
REF=$WT/tosdump/reference/EMUTOS-1a7484ab
for p in "bios-r1 BIOS" "bios-core-r1 BIOS-core" "xbios-chardev-r1 XBIOS-chardev" "xbios-system-r1 XBIOS-system"; do
  set -- $p
  cargo xtask tosdump bios "tosdump/cases/$1.tsv" --out "$S/newtos-$1" \
    --reference "$REF-$2.BIN" --reference "$REF-$2-falcontc.BIN" \
    --scratch "$S/scratch-$1" > "$S/newtos-$1.out" 2>&1
  echo "table $1 exit $?"
done
