#!/bin/bash
# buildall.sh <worktree> <outdir> -- 4 kernels (rpi4/qemu-virt x release/dev) as raw binaries + sha256, feature off
set -u
W=$1; O=$2; mkdir -p "$O"; cd "$W"

OC=$(rustc --print sysroot)/lib/rustlib/aarch64-apple-darwin/bin/llvm-objcopy
for b in rpi4 qemu-virt; do for p in release dev; do
  R=(); [ $p = release ] && R=(--release)
  cargo xtask build --board $b ${R[@]+"${R[@]}"} > "$O/build-$b-$p.log" 2>&1 || { echo "BUILD FAIL $b $p"; tail -20 "$O/build-$b-$p.log"; exit 1; }
  d=$([ $p = release ] && echo release || echo debug)
  "$OC" -O binary target/aarch64-unknown-none-softfloat/$d/kernel "$O/$b-$p.bin"
  echo "$b $p warnings: $(grep -c '^warning' "$O/build-$b-$p.log")" >> "$O/warnings.txt"
done; done
(cd "$O" && shasum -a 256 *.bin)
