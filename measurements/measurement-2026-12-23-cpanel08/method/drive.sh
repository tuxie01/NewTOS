#!/usr/bin/env bash
# drive.sh open|both : fresh clone of the card, injector kernel, screendump per "shot" line
set -uo pipefail
A=$(cd "$(dirname "$0")/.." && pwd); n=$1; cd $A/method
src=$A/run/pkg.sd; [ $n = both ] && src=$A/run/both.sd; rm -rf $A/run/$n; cp -c $src $A/run/$n-run.sd
specs=$(awk '$2=="shot"{print $1":"$3}' $n.actions | tr '\n' ' ')
bash run.sh $A/bin/inj-$n.img $A/run/$n-run.sd $A/run/$n $n 200 $specs | grep -v "'return'" | tail -3
echo "exc=$(grep -ciE 'EXC|PANIC' $A/run/$n/$n-serial.log)"
