#!/usr/bin/env bash
# drive1.sh: runs a (done separately), b, c, d
B=$(cd "$(dirname "$0")/.." && pwd); cd $B
# b: the kernel booted with the nine tokens the panel saved in run a (32 planes), same file on the card
APPEND="$(tr -d '\r\n' < m/NINE.TXT)" TRIG=desktop=b EXTRA="CMDLINE.TXT=$B/m/NINE.TXT" bash m/go.sh b EMU.INF 420
W=1920 H=1080 TRIG=desktop=c EXTRA="CMDLINE.TXT=$B/m/INIT.TXT" bash m/go.sh c EMU.INF 400
W=1920 H=1080 APPEND="serial=on vdiplanes=32" TRIG=desktop=d EXTRA="CMDLINE.TXT=$B/m/INIT.TXT" bash m/go.sh d EMU.INF 400
