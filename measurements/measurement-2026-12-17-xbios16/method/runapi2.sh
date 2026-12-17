#!/bin/bash
# runapi2.sh <kernel> <card> <tag> "<append>" <outdir>
K=$1; C=$2; T=$3; AP=$4; O=$5; mkdir -p $O
cp -c $C $O/api-$T.img; : > $O/api-$T.log
qemu-system-aarch64 -M raspi4b -no-reboot -display none -append "$AP" -kernel $K -drive file=$O/api-$T.img,if=sd,format=raw -serial file:$O/api-$T.log &
P=$!
for i in $(seq 1 300); do grep -q "TOTAL" $O/api-$T.log && break; kill -0 $P 2>/dev/null || break; sleep 1; done
sleep 4; kill $P 2>/dev/null; sleep 1; kill -9 $P 2>/dev/null; wait $P 2>/dev/null
echo "== $T [$AP]"; grep -E "TOTAL" $O/api-$T.log | head -3; echo "EXC/PANIC/hook: $(grep -cE '\[EXC\]|PANIC|panicked|hook\] warning' $O/api-$T.log)"
rm -f $O/api-$T.img
