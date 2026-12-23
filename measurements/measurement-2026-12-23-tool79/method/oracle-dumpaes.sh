#!/bin/bash
# Oracle side: the DUMPAES.PRG built at the tested commit runs the seven tables on the
# pinned EmuTOS ROM (profile tt) and is compared with the committed reference.
# $1 = tree at the tested commit, $2 = output dir (absolute), run from anywhere.
cd "$1" || exit 1
while read -r name table ref; do
  timeout 180 tools/hatari-oracle.sh tt tosdump/build/DUMPAES.PRG tosdump/cases/$table.tsv "$2/$name" > "$2/$name.stdout" 2>&1
  echo "$name oracle rc=$?"
  tosdump/host/build/tosdiff tosdump/cases/$table.tsv tosdump/reference/EMUTOS-1a7484ab-$ref.BIN "$2/$name/AES.BIN" > "$2/$name.tosdiff" 2>&1
  echo "$name tosdiff rc=$?"
  grep -E "cases differ|device cell" "$2/$name.tosdiff"
done < "$(dirname "$0")/aes-tables.txt"
