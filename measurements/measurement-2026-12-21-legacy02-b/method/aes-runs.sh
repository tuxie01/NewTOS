#!/bin/sh
# LEGACY02 part B: the seven AES case tables with a pinned reference, on NewTOS at the
# frozen tree (c1e3c6e8b), QEMU raspi4b, tosdiff against EMUTOS-1a7484ab-AES*.
# Run from the main repository root. $1 = frozen tree, $2 = run dir, $3 = scratch.
set -u
F=$1; RUN=$2; S=$3
run() { name=$1; table=$2; ref=$3
  cargo xtask tosdump aes tosdump/cases/$table --tree "$F" --out "$RUN/runs/$name" \
    --reference tosdump/reference/$ref.BIN --scratch "$S/$name" > "$RUN/runs/$name.stdout" 2>&1
  echo "$name rc=$?"; }
run AES-r1    aes-r1.tsv            EMUTOS-1a7484ab-AES
run AES-r2wind aes-r2-wind.tsv      EMUTOS-1a7484ab-AES-r2wind
run AES-r2brlist aes-r2b-rlist.tsv  EMUTOS-1a7484ab-AES-r2brlist
run AES-r3    aes-r3-wind-state.tsv EMUTOS-1a7484ab-AES-r3
run AES-m05   aes-m05-addrin.tsv    EMUTOS-1a7484ab-AES-m05
run AES-m06   aes-m06-sysvar.tsv    EMUTOS-1a7484ab-AES-m06
run AES-m07   aes-m07-parameter.tsv EMUTOS-1a7484ab-AES-m07
# A08: the same r1 table with the 32-plane device (boot argument vdiplanes=32, TASK/V62):
# ap_planes (global[10]) must follow the backend, not a constant.
cargo xtask tosdump aes tosdump/cases/aes-r1.tsv --tree "$F" --out "$RUN/runs/AES-r1-vdiplanes32" \
  --reference tosdump/reference/EMUTOS-1a7484ab-AES.BIN --bootargs vdiplanes=32 --scratch "$S/AES-r1-32" \
  > "$RUN/runs/AES-r1-vdiplanes32.stdout" 2>&1; echo "AES-r1-vdiplanes32 rc=$?"
