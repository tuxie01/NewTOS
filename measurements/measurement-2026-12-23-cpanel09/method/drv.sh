#!/usr/bin/env bash
# drv.sh RUN KERNEL old|new : card (tools/mkcard.sh of the tested tree) and drive of bin/KERNEL.img.
# env: INF, CMDLINE, CONFIG (file or "none"), EXTRA (more card entries), W H, APPEND, TMO
B=$(cd "$(dirname "$0")/.." && pwd); N=$1; K=$2; V=$3
NAC=$B/wt/sdk/cpanel/CPANEL.NAC; [ $V = old ] && NAC=$B/base/sdk/cpanel/CPANEL.NAC
export W=${W:-640} H=${H:-480}; mkdir -p $B/run/$N
if [ -z "${IMGREADY:-}" ]; then
  CFG=${CONFIG:-$B/m/CONFIG.TXT}; C=""; [ $CFG = none ] || C="CONFIG.TXT=$CFG"
  NAC=$NAC EXTRA="CMDLINE.TXT=${CMDLINE:-$B/m/INIT.TXT} $C START4.ELF=$B/m/START4.ELF KERNEL8.IMG=$B/m/KERNEL8.IMG ${EXTRA:-}" \
    bash $B/m/card.sh $B/run/$N.sd ${INF:-$B/m/EMU.INF} > $B/log/card-$N.log 2>&1 || { echo CARD FAIL $N; exit 1; }
  [ -z "${DAMAGE:-}" ] || python3 $B/m/dmg.py $B/run/$N.sd "$DAMAGE"
fi
specs=$(awk '$2=="shot"{print $1":"$3}' $B/m/$K.actions | tr '\n' ' ')
GLOB=""; [ "$W$H" = 640480 ] || GLOB="-global bcm2835-fb.xres=$W -global bcm2835-fb.yres=$H"
GLOB="$GLOB" bash $B/m/run.sh $B/bin/$K.img $B/run/$N.sd $B/run/$N $N ${TMO:-500} $specs > $B/log/drv-$N.log 2>&1
echo "$N $(grep -v "'return'" $B/log/drv-$N.log | tail -2 | tr '\n' ' ') exc=$(grep -cE 'EXC|PANIC' $B/run/$N/$N-serial.log)"
