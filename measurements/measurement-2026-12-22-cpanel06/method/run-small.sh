#!/bin/sh
B=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a3855848ac14b0f53; A=$B/wt/sdk/cpanel/build/m68k/CPANEL.ACC; cd $B/hat
for r in med low; do STAGE="CPANEL.ACC=$A" python3 $B/m/hat.py st$r $B/m/small.act --machine st --ttram 0 --cpulevel 0 --monitor rgb --tos-res $r & done
wait
