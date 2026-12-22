#!/bin/sh
B=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a3855848ac14b0f53; S="QED/QED.APP=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a3855848ac14b0f53/qed-m68k/QED.APP QED/QED.RSC=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a3855848ac14b0f53/qed-m68k/QED.RSC QED/ICONS.RSC=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a3855848ac14b0f53/qed-m68k/ICONS.RSC QED/QED.CFG=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a3855848ac14b0f53/qed-m68k/QED.CFG"; cd $B/hat
STAGE="CPANEL.ACC=$B/wt/sdk/cpanel/build/m68k/CPANEL.ACC" python3 $B/m/hat.py tt $B/m/tt.act --machine tt --tos-res ttmed --monitor vga &
STAGE="$S CPANEL.ACC=$B/wt/sdk/cpanel/build/m68k/CPANEL.ACC" python3 $B/m/hat.py qed $B/m/qed.act --machine tt --tos-res ttmed --monitor vga --auto 'C:\QED\QED.APP' &
STAGE="CPANEL.ACC=$B/wt/sdk/cpanel/build/m68k/CPANEL.ACC" python3 $B/m/hat.py mono $B/m/mono.act --machine st --ttram 0 --cpulevel 0 --monitor mono &
wait
