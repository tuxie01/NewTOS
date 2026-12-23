#!/bin/bash
# One BIOS, XBIOS, GEMDOS and VDI table on NewTOS. $1 = tree, $2 = output dir, $3 = scratch.
cd "$1" || exit 1
run() { n=$1; dumper=$2; table=$3; ref=$4; shift 4
  cargo xtask tosdump $dumper tosdump/cases/$table.tsv --out "$OUT/$n" --scratch "$SCR/$n" \
    --reference tosdump/reference/EMUTOS-1a7484ab-$ref.BIN "$@" > "$OUT/$n.stdout" 2>&1
  echo "$n rc=$?"; }
OUT=$2; SCR=$3
run BIOS    bios bios-r1          BIOS
run XBIOS   bios xbios-system-r1  XBIOS-system
run GEMDOS  bios gemdos-mc-paths  BIOS-mc-paths-disk --disk
run VDI     vdi  vdi-r2           VDI-r2
