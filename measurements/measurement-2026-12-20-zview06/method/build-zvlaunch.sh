#!/usr/bin/env bash
# build-zvlaunch.sh <out.NAP> -- builds the launcher test helper of
# measurements/measurement-2026-10-06-zview-m4/method/zvlaunch.c (unchanged,
# read in place) with that run's build-zvlaunch.sh flags against the main
# tree's SDK (gemlib + libc). Objects go beside <out.NAP> (agent directory).
set -euo pipefail
OUT=$1
WS=/Volumes/Daten/Development/PiRusTOS; SDK="$WS/sdk"
SRC="$WS/measurements/measurement-2026-10-06-zview-m4/method/zvlaunch.c"
T="$(dirname "$OUT")/zvl.obj"; mkdir -p "$T"
RES="$(clang -print-resource-dir)/include"
BIN="$(rustc --print sysroot)/lib/rustlib/$(rustc -vV | sed -n 's/host: //p')/bin"
CF=(-target aarch64-unknown-none-elf -ffreestanding -nostdlib -Os -fomit-frame-pointer -fPIE
    -fno-builtin -nostdinc -funsigned-char -D__NEWTOS__ -Wno-macro-redefined)
INC=(-I"$SDK/gemlib/gemlib-0.44.0" -I"$SDK/libc/mintlib/include" -isystem "$RES")
clang "${CF[@]}" "${INC[@]}" -c "$SRC" -o "$T/zvlaunch.o"
clang "${CF[@]}" -I"$SDK/include" -I"$SDK/libc/mintlib/include" -c "$SDK/libc/crt0.S" -o "$T/crt0.o"
"$BIN/rust-lld" -flavor gnu -T "$SDK/newtos.ld" -pie --no-dynamic-linker -z text -z max-page-size=0x1000 \
  --build-id=none "$T/crt0.o" "$T/zvlaunch.o" --start-group "$SDK/gemlib/gemlib.a" "$SDK/libc/libc.a" --end-group -o "$OUT"
rm -rf "$T"
echo "ZVLAUNCH.NAP: $(wc -c < "$OUT" | tr -d ' ') bytes, undefined: $("$BIN/llvm-nm" -u "$OUT" | grep -c . || true)"
