#!/usr/bin/env bash
# arm.sh NAME TRIGGER=ACTIONS... : ACTIONS.actions -> injector kernel bin/NAME.img (tree inj/, reset afterwards)
set -euo pipefail
B=$(cd "$(dirname "$0")/.." && pwd); N=$1; shift; ARMS=()
for t in "$@"; do f=${t#*=}; python3 "$B/m/gen.py" "$B/m/$f.actions" > "$B/m/$f.script"; ARMS+=("${t%%=*}=$B/m/$f.script"); done
cd "$B/inj"; git checkout -q -- kernel
python3 "$B/m/probe.py" "$B/inj"
python3 tools/inject-arm.py "$B/inj" "${ARMS[@]}" | tail -1
cargo xtask build --board rpi4 --release > "$B/log/inj-$N.log" 2>&1
cp target/aarch64-unknown-none-softfloat/release/kernel8.img "$B/bin/$N.img"
git checkout -q -- kernel
