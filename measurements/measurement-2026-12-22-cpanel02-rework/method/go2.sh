#!/usr/bin/env bash
# prep.sh NAME KIND : env W H CFG(file as CONFIG.TXT, "none"=no firmware files) STD(clone instead of mkcard) RO=1 INF
B=$(cd "$(dirname "$0")/.." && pwd); N=$1; K=$2
export W=${W:-640} H=${H:-480}
python3 $B/m/act2.py $N $W $H $K || exit 1
E="CMDLINE.TXT=$B/m/INIT.TXT"
[ "${CFG:-$B/wt/boot/rpi4/config.txt}" = none ] || E="$E CONFIG.TXT=${CFG:-$B/wt/boot/rpi4/config.txt} START4.ELF=$B/m/START4.ELF KERNEL8.IMG=$B/m/KERNEL8.IMG"
E="$E ${XTRA:-}"
if [ -n "${STD:-}" ]; then cp -c "$STD" $B/run/$N.sd; else
EXTRA="$E" bash $B/m/card.sh $B/run/$N.sd $B/m/EMU.INF >$B/log/card-$N.log 2>&1 || { echo CARD FAIL $N; exit 1; }; fi
[ -z "${RO:-}" ] || mattrib -i $B/run/$N.sd@@32256 +r ::CONFIG.TXT
bash $B/m/arm.sh $N desktop=$N >$B/log/arm-$N.log 2>&1 && echo armed $N || echo ARM FAIL $N
