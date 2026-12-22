#!/usr/bin/env bash
B=$(cd "$(dirname "$0")/.." && pwd); cd $B/wt
step(){ n=$1; shift; "$@" > $B/log/$n.log 2>&1; echo "$n exit $?"; }
for s in gemlib/build-gemlib.sh libm/build-libm.sh compiler-rt/build-compiler-rt.sh libshare/build-libshare.sh zview/build-zview.sh; do step $(basename $s .sh) sdk/$s; done
step host-tests sdk/run-host-tests.sh
step xtask-test cargo xtask test
step build-virt cargo xtask build --board qemu-virt --release
cp target/aarch64-unknown-none-softfloat/release/kernel $B/bin/kernel-virt.elf 2>/dev/null
step build-rpi4 cargo xtask build --board rpi4 --release
cp target/aarch64-unknown-none-softfloat/release/kernel8.img $B/bin/kernel8.img
step cpanel make -C sdk/cpanel clean newtos
step hello make -C sdk/templates/gem-hello
step cpspawn sdk/bin/newtos-cc -nap -Os -Wall -Wextra -o $B/run/CPSPAWN.NAP sdk/cpanel/tests/cpspawn.c
