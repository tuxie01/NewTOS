#!/usr/bin/env bash
# card.sh OUT.img NEWDESK.INF : card of the drives, via tools/mkcard.sh of the tested tree; EXTRA = more dest=file
set -euo pipefail
B=$(cd "$(dirname "$0")/.." && pwd)
MKCARD_DIRS=ACC "$B/wt/tools/mkcard.sh" "$1" "$2" ACC/CPANEL.NAC=$B/wt/sdk/cpanel/CPANEL.NAC ${EXTRA:-}
