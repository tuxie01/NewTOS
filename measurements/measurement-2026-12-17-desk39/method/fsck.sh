#!/usr/bin/env bash
# fsck.sh IMG... : dd the FAT partition (from the MBR) to a file, fsck_msdos -n it
for IMG in "$@"; do
  read S N < <(python3 -c "import struct,sys;d=open('$IMG','rb').read(512);s,n=struct.unpack('<II',d[446+8:446+16]);print(s,n)")
  dd if="$IMG" of="$IMG.part" bs=512 skip=$S count=$N 2>/dev/null
  echo "== $IMG (start $S, $N sectors)"; fsck_msdos -n "$IMG.part" 2>&1 | sed 's/^/   /'; rm -f "$IMG.part"
done
