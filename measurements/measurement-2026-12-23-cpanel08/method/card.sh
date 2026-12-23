#!/usr/bin/env bash
# card.sh OUT.img [SYSACC.NAC] : card holding the whole KARTE/ tree of the trial package
# (through the tree's tools/mkcard.sh); with a second argument also C:\ACC\SYSACC.NAC.
set -euo pipefail
A=$(cd "$(dirname "$0")/.." && pwd); K=$A/cmp/new/NewTOS-0.7.2/KARTE
args=(); while IFS= read -r f; do args+=("${f#./}=$K/${f#./}"); done < <(cd $K && find . -type f ! -name NEWDESK.INF | sort)
[ $# -lt 2 ] || args+=("ACC/SYSACC.NAC=$2")
MKCARD_DIRS="CLIPBRD ACC APPS GEMSYS GEMSYS/RSC" "$A/inj/tools/mkcard.sh" "$1" "$K/NEWDESK.INF" "${args[@]}"
