#!/usr/bin/env bash
#
# build-vdibench.sh -- build VDIBENCH 3.2, the owner's GEM VDI benchmark from
# the TT4X project, as native NewTOS/AArch64 GEM applications (TASK/TOOL78,
# docs/sdk/18-vdibench.md).
#
# WHAT IS BUILT  (sdk/apps/vdibench/build/)
#   VDIBENCH.NAP   the program: menu, test run, save/load/compare .VBR files,
#                  as on the TT
#   VDIBAUTO.NAP   the same source with -DVB_AUTORUN (patch 0006): one
#                  unattended run that saves, reads back, compares, writes
#                  VDIBAUTO.LOG and exits with a verdict code -- for QEMU
#                  raspi4b (no input there) and an unattended run on the Pi
#
# LAYOUT
#   sdk/apps/vdibench/upstream/    the original files, tracked UNCHANGED
#                                  (vdibench.c 3.2, outname.c/h of TT4X);
#                                  provenance + sha256: sdk/apps/vdibench-sources.sha256
#   sdk/overlays/vdibench/*.patch  the NewTOS patches, applied in name order;
#                                  each one's header says why it exists
#   sdk/apps/vdibench/build/src/   the patched copy that is compiled
#
# FLAGS
#   The 68k Makefile (TT4X tools/tests/vdibench/Makefile) compiles with
#   -O2 -Wall -Wextra, links -lgem -lm, and sets BUILD_INFO to the compiler
#   version and the flags only, so two builds are identical. Here: the same
#   flags through sdk/bin/newtos-cc (-nap implies -lgem), BUILD_INFO =
#   "clang <version> -O2 -Wall -Wextra, NewTOS AArch64" -- it is printed in
#   the About box (first 30 characters) and in the "program:" line of every
#   .VBR, which marks a NewTOS result file. Two builds from the same checkout
#   and compiler give byte-identical .NAP files (newtos-cc links with
#   --build-id=none; no date or path is compiled in).
#
# Usage:  sdk/apps/build-vdibench.sh
set -euo pipefail

SDK="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
UP="$SDK/apps/vdibench/upstream"
PAT="$SDK/overlays/vdibench"
BUILD="$SDK/apps/vdibench/build"
SRC="$BUILD/src"
CC="$SDK/bin/newtos-cc"
CLANG="${CLANG:-clang}"

# 1. the originals must be the recorded ones
(cd "$UP" && grep -v '^#' "$SDK/apps/vdibench-sources.sha256" | shasum -a 256 -c --quiet) || {
    echo "error: $UP differs from sdk/apps/vdibench-sources.sha256" >&2; exit 1; }

# 2. patched copy: every patch must apply exactly (no fuzz, no offset)
rm -rf "$BUILD"
mkdir -p "$SRC"
cp "$UP/vdibench.c" "$UP/outname.c" "$UP/outname.h" "$SRC/"
n=0
for p in "$PAT"/[0-9][0-9][0-9][0-9]-*.patch; do
    out="$(patch -p1 -F0 -N -d "$SRC" -i "$p" 2>&1)" || { echo "$out" >&2; echo "error: $p does not apply" >&2; exit 1; }
    if printf '%s\n' "$out" | grep -qiE 'offset|fuzz|reject'; then
        echo "$out" >&2; echo "error: $p applies only inexactly" >&2; exit 1
    fi
    n=$((n + 1))
done
echo "applied $n patches from sdk/overlays/vdibench"

# 3. compile both programs
VER="$("$CLANG" -dumpversion)"
FLAGS="-O2 -Wall -Wextra"
INFO="clang $VER $FLAGS, NewTOS AArch64"
cd "$SRC"
"$CC" -nap -lm $FLAGS -DBUILD_INFO="\"$INFO\"" -o "$BUILD/VDIBENCH.NAP" vdibench.c outname.c
"$CC" -nap -lm $FLAGS -DVB_AUTORUN -DBUILD_INFO="\"$INFO\"" -o "$BUILD/VDIBAUTO.NAP" vdibench.c outname.c
cd "$BUILD"
shasum -a 256 VDIBENCH.NAP VDIBAUTO.NAP
