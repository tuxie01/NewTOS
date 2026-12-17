#!/usr/bin/env bash
# card.sh <probe-bin-dir> <img> -- the F18 probe card through the project tool tools/mkcard.sh
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; WS="$(cd "$HERE/../../.." && pwd)"
MKCARD_LABEL=FS18PRB MKCARD_DIRS="SUB TMP" "$WS/tools/mkcard.sh" "$2" "$HERE/fs18.inf" AUTO/F18.NCP="$1/F18.NCP"
