#!/bin/bash
# NewTOS side: the seven AES tables through cargo xtask tosdump (QEMU raspi4b) from
# the tree at the tested commit, against the committed references; r1 again at vdiplanes=32.
# $1 = tree, $2 = output dir (absolute), $3 = scratch.
M=$(cd "$(dirname "$0")" && pwd)
cd "$1" || exit 1
while read -r name table ref; do
  cargo xtask tosdump aes tosdump/cases/$table.tsv --out "$2/AES-$name" \
    --reference tosdump/reference/EMUTOS-1a7484ab-$ref.BIN --scratch "$3/$name" > "$2/AES-$name.stdout" 2>&1
  echo "AES-$name rc=$?"
done < "$M/aes-tables.txt"
cargo xtask tosdump aes tosdump/cases/aes-r1.tsv --out "$2/AES-r1-vdiplanes32" \
  --reference tosdump/reference/EMUTOS-1a7484ab-AES.BIN --bootargs vdiplanes=32 --scratch "$3/r1-32" \
  > "$2/AES-r1-vdiplanes32.stdout" 2>&1
echo "AES-r1-vdiplanes32 rc=$?"
