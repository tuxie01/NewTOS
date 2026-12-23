#!/usr/bin/env bash
# boot.sh virt|rpi4 : unmodified release build, 70 s bounded boot (rpi4: a clone of the standard image)
set -m
B=$(cd "$(dirname "$0")/.." && pwd)
if [ "$1" = virt ]; then cd $B/wt; cargo xtask run --board qemu-virt --headless --release > $B/log/boot-virt.log 2>&1 &
else cp -c $B/run/std.sd $B/run/boot.sd
  qemu-system-aarch64 -M raspi4b -no-reboot -display none -serial file:$B/log/boot-rpi4.log -kernel $B/bin/kernel8.img -append serial=on -drive file=$B/run/boot.sd,if=sd,format=raw & fi
p=$!; sleep 70; kill -- -$p; wait $p 2>/dev/null; true
