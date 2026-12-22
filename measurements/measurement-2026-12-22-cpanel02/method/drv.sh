#!/usr/bin/env bash
# drv.sh NAME : run the prepared card and injector kernel; env W H APPEND
B=$(cd "$(dirname "$0")/.." && pwd); N=$1; export W=${W:-640} H=${H:-480}
specs=$(awk '$2=="shot"{print $1":"$3}' $B/m/$N.actions | tr '\n' ' ')
mkdir -p $B/run/$N
GLOB=""; [ "$W" = 640 ] || GLOB="-global bcm2835-fb.xres=$W -global bcm2835-fb.yres=$H"
GLOB="$GLOB" bash $B/m/run.sh $B/bin/$N.img $B/run/$N.sd $B/run/$N $N 600 $specs > $B/log/drv-$N.log 2>&1
echo "$N $(grep -v "'return'" $B/log/drv-$N.log | tail -2 | tr '\n' ' ') exc=$(grep -cE 'EXC|PANIC' $B/run/$N/$N-serial.log)"
