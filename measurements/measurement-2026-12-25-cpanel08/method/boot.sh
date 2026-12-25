#!/usr/bin/env bash
# usage, in a clone of afbf69702: bash boot.sh <out-dir>   (75 s per board, no SD card)
set -u; O=$1; T=target/aarch64-unknown-none-softfloat/debug
boot(){ log=$1; shift; qemu-system-aarch64 "$@" -display none -serial file:$log -no-reboot & p=$!; sleep 75; kill $p; wait $p
  echo "$log: desktop=$(grep -c 'desktop up' $log) exc=$(grep -cE 'EXC|PANIC|panic' $log)"; }
cargo xtask build --board rpi4 && cp -X $T/kernel8.img $O/rpi4-kernel8.img
boot $O/serial-rpi4.log -M raspi4b -kernel $O/rpi4-kernel8.img -append serial=on
cargo xtask build --board qemu-virt && cp -X $T/kernel $O/virt-kernel.elf
boot $O/serial-virt.log -M virt,gic-version=2 -cpu cortex-a72 -m 272M -device ramfb -device qemu-xhci -device usb-kbd -device usb-mouse -kernel $O/virt-kernel.elf
