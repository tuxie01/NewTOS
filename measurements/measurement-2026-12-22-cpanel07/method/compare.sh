#!/bin/sh
# Byte comparison of the card files before and after the Pi run; no card access.
cd "$(dirname "$0")" || exit 1
echo "== sha256 and size"
shasum -a 256 card-before/* card-after/*
wc -c card-before/* card-after/*
echo "== start-argument files, hex"
for f in card-before/CMDLINE.* card-after/CMDLINE.*; do echo "$f: $(xxd -p "$f")"; done
echo "== config.txt before vs CONFIG.BAK after"
cmp card-before/config.txt card-after/CONFIG.BAK && echo identical
echo "== config.txt before vs CONFIG.TXT after (cmp -l: offset, old octal, new octal)"
cmp -l card-before/config.txt card-after/CONFIG.TXT
diff card-before/config.txt card-after/CONFIG.TXT
echo "== NEWDESK.INF"
cmp card-before/NEWDESK.INF card-after/NEWDESK.INF && echo identical
