#!/usr/bin/env bash
# go.sh NAME INF TIMEOUT_S ; env TRIG=trigger=actions, APPEND=kernel command line, W/H screen size,
# STD=image (boot a clone of it instead of a mkcard card), EXTRA=more dest=file on the card.
B=$(cd "$(dirname "$0")/.." && pwd); N=$1; INF=$2; T=$3
files=(); for t in $TRIG; do files+=("$B/m/${t#*=}.actions"); done
specs=$(awk '$2=="shot"{print $1":"$3}' "${files[@]}" | tr '\n' ' ')
mkdir -p $B/run/$N
if [ -n "${STD:-}" ]; then cp -c "$STD" $B/run/$N.sd; else
bash $B/m/card.sh $B/run/$N.sd $B/m/$INF >$B/log/card-$N.log 2>&1 || { echo CARD FAIL; cat $B/log/card-$N.log; exit 1; }; fi
bash $B/m/arm.sh $N $TRIG || exit 1
GLOB=""; [ "${W:-640}" = 640 ] || GLOB="-global bcm2835-fb.xres=$W -global bcm2835-fb.yres=$H"
GLOB="$GLOB" bash $B/m/run.sh $B/bin/$N.img $B/run/$N.sd $B/run/$N $N $T $specs 2>&1 | grep -v "'return'"
echo "exc: $(grep -cE 'EXC|PANIC' $B/run/$N/$N-serial.log)"
