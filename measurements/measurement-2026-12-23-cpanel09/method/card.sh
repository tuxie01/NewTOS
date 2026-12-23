#!/usr/bin/env bash
# card.sh OUT.img NEWDESK.INF : card of the drives, via tools/mkcard.sh of the tested tree; NAC = the accessory
set -euo pipefail
B=$(cd "$(dirname "$0")/.." && pwd)
MKCARD_DIRS="ACC ${DIRS:-}" "$B/wt/tools/mkcard.sh" "$1" "$2" ACC/CPANEL.NAC=$NAC ${EXTRA:-}
