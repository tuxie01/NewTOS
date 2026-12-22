#!/usr/bin/env bash
# card.sh OUT.img NEWDESK.INF : the one card of all runs, via tools/mkcard.sh of the tested tree
set -euo pipefail
B=$(cd "$(dirname "$0")/.." && pwd); S=$B/wt/sdk; A=/Volumes/Daten/Development/PiRusTOS/sdk/apps
MKCARD_DIRS=ACC "$B/wt/tools/mkcard.sh" "$1" "$2" ACC/CPANEL.NAC=$S/cpanel/CPANEL.NAC ACC/SYSACC.NAC=$B/run/SYSACC.NAC \
  CPSPAWN.NAP=$B/run/CPSPAWN.NAP HELLO.NAP=$S/templates/gem-hello/HELLO.NAP TERADESK.INF=$B/m/TERADESK.INF \
  TD/DESKTOP.NAP=$A/teradesk/build/dist/DESKTOP.NAP TD/desktop.rsc=$A/teradesk/build/dist/desktop.rsc \
  TD/icons.rsc=$A/teradesk/build/dist/icons.rsc TD/cicons.rsc=$A/teradesk/build/dist/cicons.rsc TD/TERADESK.INF=$B/m/TERADESK.INF \
  QED/QED.NAP=$A/qed/build/QED.NAP QED/qed.rsc=$A/qed/build/qed.rsc ${EXTRA:-}
