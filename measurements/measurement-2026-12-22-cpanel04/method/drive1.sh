#!/usr/bin/env bash
B=$(cd "$(dirname "$0")/.." && pwd); cd $B
TRIG=desktop=n bash m/go.sh n EMU.INF 200
TRIG=desktop=l EXTRA="CMDLINE.TXT=$B/m/BIG.TXT" bash m/go.sh l EMU.INF 200
TRIG=desktop=f EXTRA="CMDLINE.TXT=$B/m/RO.TXT" POST="mattrib -i $B/run/f.sd@@32256 +r ::CMDLINE.TXT" bash m/go.sh f EMU.INF 200
for i in 1 2 3 4; do cp m/rb.actions m/rb$i.actions
  APPEND="$(tr -d '\r\n' < m/RB$i.TXT)" TRIG=desktop=rb$i EXTRA="CMDLINE.TXT=$B/m/RB$i.TXT" bash m/go.sh rb$i EMU.INF 200; done
echo DRIVE1-DONE
