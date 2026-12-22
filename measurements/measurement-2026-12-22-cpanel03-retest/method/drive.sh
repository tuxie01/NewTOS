#!/usr/bin/env bash
B=$(cd "$(dirname "$0")/.." && pwd); cd $B
APPEND="serial=on" TRIG=desktop=a bash m/go.sh a16 EMU.INF 200; APPEND="serial=on vdiplanes=32" TRIG=desktop=a bash m/go.sh a32 EMU.INF 200; bash m/boot.sh rpi4
grep -cE 'EXC|PANIC' log/boot-rpi4.log; grep 'desktop up' log/boot-rpi4.log; echo DRIVE-END
