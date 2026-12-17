# TOOL74 — Move the `hkprobe` and `bkprobe` cases to tosdiff

Status: OPEN (2026-12-17) | Priority: P3

Type: developer (tosdump), then tester. Follow-up of TASK/XBIOS16.md and TASK/XBIOS19.md under the rule for fixes
accepted by a probe (CLAUDE.md, "Testing"); created by the lead, the rule requires it.

## Facts

- TASK/XBIOS16.md (`a43033ea4`) was accepted with the permanent probe `tosdump/probes/hkprobe.c` (Parts M, J and I:
  `Mfpint`/`Xbtimer`, `Jdisint`/`Jenabint`, `Initmous` `d0` and `mousevec`), run on the oracle tt and falcontc and on
  NewTOS (`measurements/measurement-2026-12-17-xbios16/RUNINFO.TXT`).
- TASK/XBIOS19.md (`d09b817ac`) was accepted with the permanent probe `tosdump/probes/bkprobe.c` (P1-P7: pointer
  relations and table CRCs of `Bioskeys` and `Keytbl`; `measurements/measurement-2026-12-17-xbios19/RUNINFO.TXT`).
- The round-1 call tables cannot express these cases today: they need a write with restore (`Mfpint`, `Jdisint`,
  `Initmous` with a marker handler), a `Supexec` read-back of the MFP mask image, and the comparison of two returns
  (`Bioskeys()` against `Keytbl(-1,-1,-1)`) or of bytes behind a pointer. TASK/TOOL71.md and TASK/TOOL72.md need
  related case kinds; the design may be shared.

## Work

1. Design the case kinds in `docs/TOS-REFERENCE-DUMPER.md` (with TOOL71/TOOL72 where they overlap), implement them.
2. Move the probe cases into tables with oracle references for tt and falcontc.

## Acceptance

- The cases are in tables with oracle dumps and equal NewTOS results, or the reason a case cannot be expressed is
  recorded in `docs/TOS-REFERENCE-DUMPER.md` and that case stays in its probe with a documented run command.
- Existing tables and frozen references unchanged; `cargo xtask test` green.
