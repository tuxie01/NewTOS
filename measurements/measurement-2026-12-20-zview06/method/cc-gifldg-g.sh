#!/bin/bash
# Recompile the shipped gifldg.c (main tree build/tree) with -g added, same flags
# as sdk/zview/build-zview.sh cc codec; output to $1.
set -e
SDK=/Volumes/Daten/Development/PiRusTOS/sdk
ZD=$SDK/zview; TREE=$ZD/build/tree; PL=$TREE/zview/plugins
MINT=$SDK/libc/mintlib/include; GEMTOP=$SDK/gemlib/gemlib-0.44.0; LIBM=$SDK/libm; LIBMTOP=$LIBM/openlibm-0.8.8
GIFTOP="$(ls -d "$SDK"/giflib/giflib-*/ | head -1)"; GIFTOP="${GIFTOP%/}"
ZLIBTOP="$(ls -d "$SDK"/zlib/zlib-*/ | head -1)"; ZLIBTOP="${ZLIBTOP%/}"
PNGTOP="$(ls -d "$SDK"/libpng/libpng-*/ | head -1)"; PNGTOP="${PNGTOP%/}"
JPEGTOP="$(ls -d "$SDK"/libjpeg/jpeg-*/ | head -1)"; JPEGTOP="${JPEGTOP%/}"
EXIFTOP="$(ls -d "$SDK"/libexif/libexif-*/ | head -1)"; EXIFTOP="${EXIFTOP%/}"
SHARETOP=$SDK/libshare/libshare-0.1.1
RES="$(clang -print-resource-dir)/include"
clang -target aarch64-unknown-none-elf -ffreestanding -nostdlib -O2 -fPIE \
  -fno-builtin -nostdinc -fsigned-char -fgnu89-inline -D__NEWTOS__ \
  -DHAVE_INTS_DEFINED -include $ZD/include/zview-ints.h -Wno-macro-redefined \
  -Wall -Wno-pointer-sign \
  -I$TREE/common -I$PL/common -I$SHARETOP -I$SDK/ldg/ldg-r133/include \
  -I$PNGTOP -I$ZLIBTOP -I$JPEGTOP -I$GIFTOP -I$EXIFTOP \
  -I$GEMTOP -I$MINT -I$LIBM/include -I$LIBMTOP/include -isystem $RES \
  -g ${2:-} -c $PL/gif/gifldg.c -o "$1"
