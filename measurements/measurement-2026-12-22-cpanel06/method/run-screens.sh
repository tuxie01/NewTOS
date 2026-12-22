#!/bin/sh
B=$(cd "$(dirname "$0")/.." && pwd); ACC=$B/wt/sdk/cpanel/build/m68k/CPANEL.ACC; cd $B/hat
STAGE="CPANEL.ACC=$ACC EMUDESK.INF=$B/m/tc.inf" python3 $B/m/hat.py tc $B/m/tc.act --machine falcon --monitor vga &
STAGE="CPANEL.ACC=$ACC" python3 $B/m/hat.py mono $B/m/mono.act --machine st --ttram 0 --cpulevel 0 --monitor mono &
STAGE="CPANEL.ACC=$ACC" python3 $B/m/hat.py stmed $B/m/small.act --machine st --ttram 0 --cpulevel 0 --monitor rgb --tos-res med &
STAGE="CPANEL.ACC=$ACC" python3 $B/m/hat.py stlow $B/m/small.act --machine st --ttram 0 --cpulevel 0 --monitor rgb --tos-res low &
wait
