#!/usr/bin/env bash
#
# run-all.sh -- the six probe runs of this measurement (TASK/XBIOS16, step 1):
# tosdump/probes/run-hkprobe.sh twice per side, oracle tt, oracle falcontc,
# NewTOS raspi4b with a kernel built by
#   cargo xtask build --board rpi4 --release --features bios-arg-trace
# (copied to the scratch first; its sha256 is in each NewTOS run.txt).
#
# Usage: HKPROBE_SCRATCH=<scratch dir> method/run-all.sh <kernel8.img>
# Run from the repository root; writes runs/HKPROBE-* of this run directory.
set -euo pipefail
KERNEL=$1
RUN=measurements/measurement-2026-11-27-xbios16-probe/runs
for n in 1 2; do
    tosdump/probes/run-hkprobe.sh emutos tt       "$RUN/HKPROBE-EMUTOS-tt-$n"
    tosdump/probes/run-hkprobe.sh emutos falcontc "$RUN/HKPROBE-EMUTOS-falcontc-$n"
    tosdump/probes/run-hkprobe.sh newtos          "$RUN/HKPROBE-NEWTOS-raspi4b-trace-$n" "$KERNEL"
done
