# XBIOS16 — `Jdisint`/`Jenabint`: measure the return value against the oracle

Status: IMPLEMENTED (2026-12-17) | Priority: P3 | Commit: self | Missing: tester run of hkprobe (I06-I09r new) on NewTOS (bios-arg-trace) against the oracle tt/falcontc and the xbios-system-r1, xbios-chardev-r1, bios-r1 retest

Migrated (owner batch 12, 2026-11-11), evidence: TASK/XBIOS16.md status line: GEPARKT 2026-10-31 (Anwender, Vor-Start-Pruefung: kein Programm ruft Jdisint/Jenabint/Mfpint)

Line 3 before the migration:
Status: **GEPARKT** 2026-10-31 (Anwender, Vor-Start-Pruefung: kein Programm ruft Jdisint/Jenabint/Mfpint) · Prioritaet: **P3** · Typ: Developer (Messung zuerst) — Anwenderentscheidung 2026-10-29, Nebenbefund aus [BIOS15](BIOS15.md)

## Facts

- `Jdisint` (XBIOS 0x1A) and `Jenabint` (0x1B) return their function number on NewTOS
  (`tos-api/src/xbios/mod.rs@dispatch`, catch-all arm). After `Mfpint`/`Xbtimer`, EmuTOS leaves the MFP mask register
  in `d0` (measured in BIOS15: IMRB 0x60, IMRA 0x14; `docs/api/xbios/0d-mfpint.md`); whether `Jdisint`/`Jenabint`
  also leave something defined in `d0` is not measured.

## Work

0. Localization (lead, before the start) per CLAUDE.md "Testing" (below).
1. Measure on the oracle (tt, falcontc) with the probe `tosdump/probes/hkprobe.c` or an extension: `Jdisint(n)`,
   `Jenabint(n)` for interrupts in IMRA and IMRB, the return in `d0`.
2. After the measurement: NewTOS returns the same from the mask image of `tos-api/src/xbios/mfp.rs`; ADR-031 stays
   (handler not served).

## Acceptance

- Probe equal on both sides; no new difference; host tests green; doc-check 0 failures.

## Reopened (owner, 2026-11-20 and 2026-11-27)

TASK/BIOS23.md: EmuTOS is the yardstick, "no program calls it" no longer keeps a difference parked. The review
`docs/analysis/bios-parked-review-2026-11-20.md` (section XBIOS16) classes it (a) after a measurement: spec not ready,
there is no `1a`/`1b` spec file, `docs/api/xbios/0d-mfpint.md` lists both under "Open". Owner decision 2026-11-20,
items 2 and 3: XBIOS16 starts with a measurement on the pinned oracle and a spec file; the same oracle run also
measures the `d0` of `Initmous` (XBIOS 0x00) after the call, and the `Mfpint`/`Xbtimer` returns already measured by
`hkprobe` Part M become a table case or are accepted with the probe as the case (from TASK/XBIOS20.md). Started
2026-11-27 after TASK/XBIOS06.md.

Order:

1. Developer, step 1 (probe and measurement only, no product code): extend `tosdump/probes/hkprobe.c` with
   `Jdisint(n)`/`Jenabint(n)` for one interrupt in IMRA and one in IMRB (mask registers read back in a `Supexec`
   callback, state restored) and with `Initmous` (`d0` after the call, mouse state restored); run on the oracle tt
   and falcontc and on NewTOS with `bios-arg-trace`. Report before the fix.
2. Researcher: spec files for `Jdisint` and `Jenabint` (and the `Initmous` return) from the measurement and the
   EmuTOS source; class of the `Initmous` residue ((a) or (b), TASK/XBIOS20.md).
3. Developer, step 2: the fix as specified; mapping rows.

## Localization (lead, 2026-11-27)

`cargo xtask deps jdisint --down` / `jenabint --down`: `disable_mfp_interrupt`, `enable_mfp_interrupt` (layer bios,
class design: no MFP, ADR-031). `--up`: `mfpint` (mapped, `tos-api/src/xbios/mfp.rs@mfpint`) and `xbiostrap` through
`xbios_vecs[0x1a]`/`[0x1b]` (mapped, `tos-api/src/xbios/mod.rs@dispatch`); `calibrate_delay` and `bios_init` (boot
code, no TOS-visible caller) are unmapped. `initmous` is no node of `docs/analysis/deps/edges.tsv`.

- NewTOS functions: `tos-api/src/xbios/mod.rs@dispatch` (two new arms, `Initmous` arm), `tos-api/src/xbios/mfp.rs`
  (`IMR_AT_RUN`, `enable`, a new `disable`).
- Retest: probe `hkprobe` (Parts M and the new part), `xbios-system-r1.tsv`, `xbios-chardev-r1.tsv`, `bios-r1.tsv`;
  `mapping.tsv` rows for `jdisint`, `jenabint` (today class design) and `initmous`.

## Owner decisions 2026-12-17 (`Initmous`)

On the two open points of `docs/api/xbios/00-initmous.md` (branch `xbios16`, `d1ed4d731`), the owner followed both
recommendations ("ja für beides"):

1. **The `d0` residue is modelled:** `Initmous` returns `2` on every path where EmuTOS sends at least one IKBD byte
   (type 0; types 1, 2, 4 with `param != NULL`) and `0` where it sends none, as measured on the oracle (I02-I05r). The
   other status bits a real ACIA could leave are not contract.
2. **`mousevec` becomes `just_rts` on type 0 and on an invalid type** (e.g. 3), as `bios/mouse.c:118-120`; the cell
   gets the same stub the slot holds by default. ADR-031 is unchanged: the handler a program installs is still not
   called.

The spec's open points record these decisions in the developer's step 2 (spec correction to EmuTOS, then code).

Second round, after the developer's report (`dd666597b`): the owner said yes to both of the lead's recommendations
("ja beides ja"):

3. **`newvec` is written into `mousevec` on the success path** when it is not `NULL`, as `bios/mouse.c:116-117`.
   This is value only: the handler is not called (ADR-031 unchanged, the `[hook]` warning stays).
4. **The reset is shown by measurement, not only by a host test.** `tosdump/probes/hkprobe.c` gets a case that first
   installs a marker handler of the probe's own through `Initmous(1, …, marker)`, then calls type 0 and type 3, and
   reads `mousevec` after each call. Expected on both sides: `marker` after the install, `just_rts` after the reset.
   The probe is measured on the oracle (tt, falcontc) and on NewTOS. Why the old cases cannot show it: on EmuTOS the
   VDI installs its own handler through `Initmous` at `v_opnwk` (`vdi/vdi_mouse.c:605`). The NewTOS VDI is native, is
   fed by the USB driver directly and never calls `Initmous`, so the slot starts as `just_rts`. The start value of
   `mousevec` (I01 and the `mousevec` labels of I04/I05) therefore stays different and is not part of the
   acceptance. Everything else in the probe must be equal.

## Status history

- 2026-11-27: reopened (was "Status: PARKED (2026-11-11) | Priority: P3 | Reason: owner pre-start check 2026-10-31: no program calls Jdisint/Jenabint/Mfpint | Reopen: a program calls one of them"): owner 2026-11-20 (TASK/BIOS23.md queue order) and 2026-11-27: started
