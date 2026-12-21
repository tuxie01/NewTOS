#!/usr/bin/env bash
# arm.sh NAME : NAME.actions -> NAME.script -> injector kernel bin/NAME.img (tree inj/, reset afterwards)
set -euo pipefail
A=$(cd "$(dirname "$0")/.." && pwd)
python3 "$A/m/gen.py" "$A/m/$1.actions" > "$A/m/$1.script"
cd "$A/inj"; git checkout -q -- kernel
python3 tools/inject-arm.py "$A/inj" "desktop=$A/m/$1.script" | tail -1
cargo xtask build --board rpi4 --release > "$A/run/build-$1.log" 2>&1
cp target/aarch64-unknown-none-softfloat/release/kernel8.img "$A/bin/$1.img"
git checkout -q -- kernel
