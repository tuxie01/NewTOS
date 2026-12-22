#!/usr/bin/env bash
# boot.sh virt|rpi4 : unmodified build, 70 s bounded boot
set -m
B=$(cd "$(dirname "$0")/.." && pwd)
if [ "$1" = virt ]; then cd $B/wt; cargo xtask run --board qemu-virt --headless --release > $B/log/boot-virt.log 2>&1 &
else bash $B/m/card.sh $B/run/boot.sd $B/m/EMU.INF > $B/log/card-boot.log 2>&1
  qemu-system-aarch64 -M raspi4b -no-reboot -display none -serial file:$B/log/boot-rpi4.log -kernel $B/bin/kernel8.img -append serial=on -drive file=$B/run/boot.sd,if=sd,format=raw & fi
p=$!; sleep 70; kill -- -$p; wait $p 2>/dev/null; true
