#!/usr/bin/env bash
B=$(cd "$(dirname "$0")/.." && pwd); cd $B
TRIG=desktop=e EXTRA="CMDLINE.TXT=$B/m/INIT.TXT ACC/SYSACC.NAC=$B/run/SYSACC.NAC" bash m/go.sh e EMU.INF 420
