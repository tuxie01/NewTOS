#!/bin/bash
# run-tables.sh <tree> <outdir> <newref-tt-bin> <newref-falcontc-bin>: retest tables on NewTOS against both pinned references
WT=$1; S=$2; cd "$WT" || exit 1; mkdir -p "$S"
REF=$WT/tosdump/reference/EMUTOS-1a7484ab
for p in "bios-r1 BIOS" "bios-core-r1 BIOS-core" "xbios-chardev-r1 XBIOS-chardev" "xbios-system-r1 XBIOS-system" "bios-sysvars-r1 BIOS-sysvars"; do
  set -- $p
  cargo xtask tosdump bios "tosdump/cases/$1.tsv" --out "$S/newtos-$1" \
    --reference "$REF-$2.BIN" --reference "$REF-$2-falcontc.BIN" \
    --scratch "$S/scratch-$1" > "$S/newtos-$1.out" 2>&1
  echo "table $1 exit $?"
done
if [ -n "$3" ]; then
  cargo xtask tosdump bios "tosdump/cases/bios-bconvec-r1.tsv" --out "$S/newtos-bios-bconvec-r1" \
    --reference "$3" --reference "$4" --scratch "$S/scratch-bconvec" > "$S/newtos-bios-bconvec-r1.out" 2>&1
  echo "table bios-bconvec-r1 exit $?"
fi
