#!/usr/bin/env bash
# card.sh OUT.img CMDLINE-FILE : QEMU card via tools/mkcard.sh (run from the tested tree)
set -euo pipefail
A=$(cd "$(dirname "$0")/.." && pwd)
MKCARD_DIRS=ACC "$A/wt/tools/mkcard.sh" "$1" "$A/m/NEWDESK.INF" ACC/SYSACC.NAC="$A/SYSACC.NAC" SYSACC2.NAC="$A/SYSACC.NAC" CMDLINE.TXT="$2"
