#!/usr/bin/env bash
# go.sh NAME INF TIMEOUT_S ; env TRIG = trigger=actions list, APPEND = kernel command line.
# The screendumps are the "<tick> shot <name>" lines of the actions files; each is also a fed
# packet, so the injector logs that tick and the dump is taken right after it.
B=$(cd "$(dirname "$0")/.." && pwd); N=$1; INF=$2; T=$3
files=(); for t in $TRIG; do files+=("$B/m/${t#*=}.actions"); done
specs=$(awk '$2=="shot"{print $1":"$3}' "${files[@]}" | tr '\n' ' ')
mkdir -p $B/run/$N
bash $B/m/card.sh $B/run/$N.sd $B/m/$INF >$B/log/card-$N.log 2>&1 || { echo CARD FAIL; cat $B/log/card-$N.log; exit 1; }
eval "${POST:-true}"
bash $B/m/arm.sh $N $TRIG || exit 1
bash $B/m/run.sh $B/bin/$N.img $B/run/$N.sd $B/run/$N $N $T $specs 2>&1 | grep -v return
echo "exc: $(grep -cE 'EXC|PANIC' $B/run/$N/$N-serial.log)"
