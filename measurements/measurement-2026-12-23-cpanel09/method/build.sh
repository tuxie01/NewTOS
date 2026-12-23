#!/usr/bin/env bash
# build.sh: every build of the run, in the clone wt/ (order of docs/sdk/06-image-and-testing.md).
# QED, TeraDesk, CoreMark: the main tree's prebuilt files through worktree-setup's links, not rebuilt.
B=$(cd "$(dirname "$0")/.." && pwd); cd $B/wt
step(){ n=$1; shift; "$@" > $B/log/$n.log 2>&1; echo "$n exit $?"; }
step libc sdk/libc/build-libc.sh
step argvtest sdk/libc/build-libc.sh sdk/examples/argvtest.c sdk/libc/build/argvtest.NAP
step clocktest sdk/libc/build-libc.sh sdk/libc/tests/clocktest.c
step setjmp sdk/libc/build-libc.sh sdk/examples/setjmptst.c sdk/libc/build/setjmptst.NCP
step mxprobe sdk/libc/build-libc.sh sdk/libc/tests/mxprobe.c sdk/libc/build/MXPROBE.NCP
step libm sdk/libm/build-libm.sh
step ldg sdk/ldg/build-ldg-demo.sh
step gemlib sdk/gemlib/build-gemlib.sh
step compiler-rt sdk/compiler-rt/build-compiler-rt.sh
step libshare sdk/libshare/build-libshare.sh
step zview sdk/zview/build-zview.sh
step dumpvdi make -C tosdump dumpvdi-newtos
step vdidraw tosdump/build-vdidraw-newtos.sh
step present sdk/apps/present/build-present.sh
step cpanel make -C sdk/cpanel clean newtos m68k m5475
step host-tests sdk/run-host-tests.sh
step xtask-test cargo xtask test
step build-virt cargo xtask build --board qemu-virt --release
cp target/aarch64-unknown-none-softfloat/release/kernel $B/bin/kernel-virt.elf
step build-rpi4 cargo xtask build --board rpi4 --release
cp target/aarch64-unknown-none-softfloat/release/kernel8.img $B/bin/kernel8.img
step image tools/make-sd-image.sh $B/run/std.sd 64
mkdir -p $B/base && git -C $B/wt archive ee92ce6cf sdk/cpanel | tar -x -C $B/base
step base-cpanel make -C $B/base/sdk/cpanel newtos NEWTOS_SDK=$B/wt/sdk
