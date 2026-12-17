#!/usr/bin/env bash
#
# compare.sh -- the evaluation of the six runs of run-all.sh (TASK/XBIOS16):
#   runs/repro.txt        run 1 vs run 2 per side (HKPROBE.LOG, NewTOS
#                         BOOT-SERIAL.txt byte for byte; run.txt, hatari.log
#                         and card.img.manifest as a diff)
#   runs/partm.txt        the Part M lines (M01-M07) of every run against the
#                         same side's log of measurements/measurement-2026-10-29-bios15
#   runs/compare.txt      the run-2 logs of the three sides side by side
#   runs/trace-check-N.txt  method/trace-check.py on NewTOS run N
#
# Usage: method/compare.sh   (from the repository root)
set -uo pipefail
RD=measurements/measurement-2026-11-27-xbios16-probe
R=$RD/runs
OLD=measurements/measurement-2026-10-29-bios15/hkprobe
SIDES="EMUTOS-tt EMUTOS-falcontc NEWTOS-raspi4b-trace"

{
    for s in $SIDES; do
        echo "== $s: HKPROBE.LOG run 1 vs run 2"
        cmp "$R/HKPROBE-$s-1/HKPROBE.LOG" "$R/HKPROBE-$s-2/HKPROBE.LOG" && echo identical
    done
    echo "== NEWTOS-raspi4b-trace: BOOT-SERIAL.txt run 1 vs run 2"
    cmp "$R/HKPROBE-NEWTOS-raspi4b-trace-1/BOOT-SERIAL.txt" "$R/HKPROBE-NEWTOS-raspi4b-trace-2/BOOT-SERIAL.txt" && echo identical
    for s in $SIDES; do
        for f in run.txt hatari.log card.img.manifest; do
            [ -f "$R/HKPROBE-$s-1/$f" ] || continue
            echo "== $s: $f run 1 vs run 2"
            diff "$R/HKPROBE-$s-1/$f" "$R/HKPROBE-$s-2/$f" && echo identical
        done
    done
} > "$R/repro.txt" 2>&1

{
    for s in $SIDES; do
        case $s in
            EMUTOS-tt) old=$OLD/EMUTOS-tt ;;
            EMUTOS-falcontc) old=$OLD/EMUTOS-falcontc ;;
            NEWTOS-raspi4b-trace) old=$OLD/NEWTOS-after ;;
        esac
        for n in 1 2; do
            echo "== $s run $n: M01-M07 vs $old/HKPROBE.LOG"
            diff <(grep '^M0' "$old/HKPROBE.LOG") <(grep '^M0' "$R/HKPROBE-$s-$n/HKPROBE.LOG") &&
                echo "identical ($(grep -c '^M0' "$R/HKPROBE-$s-$n/HKPROBE.LOG") lines)"
        done
    done
} > "$R/partm.txt" 2>&1

paste -d '|' "$R/HKPROBE-EMUTOS-tt-2/HKPROBE.LOG" "$R/HKPROBE-EMUTOS-falcontc-2/HKPROBE.LOG" \
    "$R/HKPROBE-NEWTOS-raspi4b-trace-2/HKPROBE.LOG" | tr -d '\r' |
    awk -F'|' 'BEGIN { print "tt | falcontc | NewTOS (run 2 of each)" }
               { printf "%s\n    | %s\n    | %s\n", $1, $2, $3 }' > "$R/compare.txt"

for n in 1 2; do
    python3 "$RD/method/trace-check.py" "$R/HKPROBE-NEWTOS-raspi4b-trace-$n/HKPROBE.LOG" \
        "$R/HKPROBE-NEWTOS-raspi4b-trace-$n/BOOT-SERIAL.txt" > "$R/trace-check-$n.txt"
    echo "trace-check $n: exit $?"
done
