#!/usr/bin/env bash
# probecard.sh OUT.img : the package card plus C:\AUTO\MXPROBE.NCP (the boot probe)
set -euo pipefail
A=$(cd "$(dirname "$0")/.." && pwd); K=$A/cmp/new/NewTOS-0.7.2/KARTE
args=(); while IFS= read -r f; do args+=("${f#./}=$K/${f#./}"); done < <(cd $K && find . -type f ! -name NEWDESK.INF | sort)
args+=("AUTO/MXPROBE.NCP=$A/clone/sdk/libc/build/MXPROBE.NCP")
MKCARD_DIRS="CLIPBRD ACC APPS GEMSYS GEMSYS/RSC AUTO" "$A/inj/tools/mkcard.sh" "$1" "$K/NEWDESK.INF" "${args[@]}"
