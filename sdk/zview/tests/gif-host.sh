#!/usr/bin/env bash
#
# gif-host.sh -- build and run the host harness for zView's GIF codec
# (TASK/ZVIEW06): gif-host.c #includes the gifldg.c under test unchanged and
# links the SDK's pinned giflib (sdk/giflib/giflib-*, the library GIF.NLD
# links), both built for the host with AddressSanitizer + UBSan. The scratch
# tree gives zview.h's Atari headers as one-line files that include
# gif-host-stubs.h, and uses the int prelude of build-zview.sh
# (sdk/zview/include/zview-ints.h).
#
# Default gifldg.c: the patch sdk/zview/overlay/zview/plugins/gif/gifldg.c.
# ZVIEW_GIF_SRC=<file> builds that file instead -- for the counter-check
# against the extracted z-tools tree's zview/plugins/gif/gifldg.c (ASan
# reports its double free on the first file whose data ends early).
#
# Exit status: the number of failed checks (0 = all passed); 77 = skipped
# (z-tools tree or giflib source absent); 1 = did not build.
set -uo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"          # .../sdk/zview/tests
ZV="$(cd "$HERE/.." && pwd)"                                   # .../sdk/zview
SDK="$(cd "$ZV/.." && pwd)"                                    # .../sdk
SRC="${ZVIEW_GIF_SRC:-$ZV/overlay/zview/plugins/gif/gifldg.c}"
ZT="$ZV/z-tools-04805b7"
GIFTOP="$(ls -d "$SDK"/giflib/giflib-*/ 2>/dev/null | head -1)"; GIFTOP="${GIFTOP%/}"

CC="${CC:-cc}"
command -v "$CC" >/dev/null 2>&1 || { echo "error: $CC not found" >&2; exit 1; }
[ -f "$SRC" ] || { echo "gif-host: skipped -- $SRC absent"; exit 77; }
[ -f "$ZT/zview/plugins/common/zview.h" ] || {
  echo "gif-host: skipped -- $ZT absent (run sdk/zview/build-zview.sh for the z-tools tree)"; exit 77; }
[ -n "$GIFTOP" ] && [ -f "$GIFTOP/dgif_lib.c" ] || {
  echo "gif-host: skipped -- sdk/giflib/giflib-* absent (run sdk/zview/build-zview.sh, it builds giflib)"; exit 77; }
SRC="$(cd "$(dirname "$SRC")" && pwd)/$(basename "$SRC")"
echo "gifldg.c under test: $SRC"
echo "giflib: $GIFTOP"

W="$(mktemp -d)"
trap 'rm -rf "$W"' EXIT
mkdir -p "$W/inc/mint" "$W/files"
for h in osbind.h mintbind.h mint/falcon.h mint/cookie.h mt_gem.h ldg.h libshare.h; do
  printf '#include "%s"\n' "$HERE/gif-host-stubs.h" > "$W/inc/$h"
done

"$CC" -O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all \
  -fsigned-char -Wall -Wno-unused-function -Wno-pointer-sign \
  -DHAVE_INTS_DEFINED -I"$W/inc" -I"$ZT/common" -I"$ZT/zview/plugins/common" -I"$GIFTOP" \
  -DZVIEW_INTS_H="\"$ZV/include/zview-ints.h\"" \
  -DZVIEW_GIFLDG_C="\"$SRC\"" \
  "$HERE/gif-host.c" \
  "$GIFTOP/dgif_lib.c" "$GIFTOP/egif_lib.c" "$GIFTOP/gif_err.c" "$GIFTOP/gifalloc.c" \
  "$GIFTOP/gif_hash.c" "$GIFTOP/openbsd-reallocarray.c" \
  -o "$W/gif-host" 2> "$W/cc.err" || { cat "$W/cc.err" >&2; exit 1; }

# reader_init() keeps &img (a local of reader_init) in info->_priv_ptr_more
# and reader_read() reads it after the return -- upstream, works on the 68k
# and here (docs/sdk/13-zview.md section 3); ASan's fake stack would turn it
# into a report, so it stays off.
ASAN_OPTIONS="detect_stack_use_after_return=0:detect_leaks=0" "$W/gif-host" "$W/files"
