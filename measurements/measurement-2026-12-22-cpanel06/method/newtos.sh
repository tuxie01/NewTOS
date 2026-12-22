#!/usr/bin/env bash
# newtos.sh NAME INF: the same injector kernel and card, once with the accessory of cd016df11 and once with 86a5821b3
B=$(cd "$(dirname "$0")/.." && pwd); N=$1; INF=$2
specs=$(awk '$2=="shot"{print $1":"$3}' $B/m/$N.actions | tr '\n' ' ')
for v in old new; do
  [ $v = old ] && NAC=$B/base/sdk/cpanel/CPANEL.NAC || NAC=$B/wt/sdk/cpanel/CPANEL.NAC
  mkdir -p $B/run/$N-$v
  NAC=$NAC EXTRA="$QEDX CMDLINE.TXT=$B/m/INIT.TXT CONFIG.TXT=$B/m/CONFIG.TXT START4.ELF=$B/m/START4.ELF KERNEL8.IMG=$B/m/KERNEL8.IMG" bash $B/m/card.sh $B/run/$N-$v.sd $B/m/$INF > $B/log/card-$N-$v.log 2>&1 || { echo CARD FAIL $N $v; continue; }
  bash $B/m/run.sh $B/bin/$N.img $B/run/$N-$v.sd $B/run/$N-$v $N 400 $specs > $B/log/run-$N-$v.log 2>&1 &
done; wait
for v in old new; do echo "$N $v: $(grep -v "'return'" $B/log/run-$N-$v.log | tail -2 | tr '\n' ' ') exc=$(grep -cE 'EXC|PANIC' $B/run/$N-$v/$N-serial.log)"; done
s=0; d=0; for f in $B/run/$N-old/*.png; do if cmp -s $f $B/run/$N-new/$(basename $f); then s=$((s+1)); else d=$((d+1)); echo DIFF $(basename $f); fi; done; echo "$N same=$s diff=$d"
