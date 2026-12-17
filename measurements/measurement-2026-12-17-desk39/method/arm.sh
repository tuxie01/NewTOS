#!/usr/bin/env bash
# arm.sh SCRIPT TAG : reset the scratch injector tree, arm it with SCRIPT, build rpi4, copy kernel8.img to bin/TAG.img
set -e
A=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a39e9e8e41dce4687
cd $A/inj && git checkout -- kernel programs 2>/dev/null; python3 tools/inject-arm.py $PWD desktop=$1 | tail -1
cargo xtask build --board rpi4 2>&1 | tail -1 >/dev/null
cp target/aarch64-unknown-none-softfloat/debug/kernel8.img $A/bin/$2.img
git checkout -- kernel programs 2>/dev/null; true
