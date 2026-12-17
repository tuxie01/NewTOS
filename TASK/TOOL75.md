# TOOL75 — `vdprobe`: read the screen back on the oracle profile tt

Status: OPEN (2026-12-17) | Priority: P3

Type: researcher (instrument, `tosdump/probes/`), then tester. From TASK/V70.md, VDPROBE-001; owner decision
2026-12-17. A tool ticket behind the product work: no fix waits for it.

## Facts

- On the oracle profile tt, 793 of 986 `vdprobe` cases hold only the probe's fill word `0x5A5A`
  (`measurements/measurement-2026-12-17-v70/RUNINFO.TXT`). The probe reads the screen back with `vro_cpyfm` into a
  16-plane memory MFDB (`tosdump/probes/vdprobe.c:151@grab`); EmuTOS returns before copying when the plane counts
  differ (`references/emutos/vdi/vdi_raster.c:1360-1361`; tt screen 4 planes). So on tt the probe sees only the 193
  memory-form cases.
- Not a NewTOS defect: falcontc is the colour reference (ADR-024), tt the geometry reference; today the probe gives no
  tt evidence about drawing.

## Work

1. A tt variant of `grab` that reads into a memory form with `vq_extnd(1)` `INTOUT[4]` planes and compares by pen
   (`vdprobe-compare.py` maps pens per side from `CAL`).
2. Run `vdprobe` on the oracle tt and falcontc and on NewTOS; classify any new tt difference like V70 did.

## Acceptance

- On tt the screen cases carry drawn pixels, not the fill word; falcontc results unchanged; run directory committed.
- Any new tt difference is classified (decided, covered by a ticket, or new) in the run's `RUNINFO.TXT`.
