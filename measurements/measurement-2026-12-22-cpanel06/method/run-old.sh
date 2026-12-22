#!/bin/sh
B=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a3855848ac14b0f53; cd $B/hat
STAGE="CPANEL.ACC=$B/wt/sdk/cpanel/build/m68k/CPANEL.ACC" python3 $B/m/hat.py tt2 $B/m/tt2.act --machine tt --tos-res ttmed --monitor vga &
for v in NEW OLD; do STAGE="CPANEL.ACC=$B/noowner/$v.ACC" python3 $B/m/hat.py noown-$v $B/m/tt2.act --machine tt --tos-res ttmed --monitor vga & done
wait
