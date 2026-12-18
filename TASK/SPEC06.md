# SPEC06 — `DEVIATIONS.md`: index the sanctioned deviations of `COMPATIBILITY.md`

Status: OPEN (2026-11-11) | Priority: P3

Type: doc (mechanical). From the inventory snapshot docs/analysis/inventory-2026-11-11.md, gap G15 (T13).

## Facts

- `docs/DEVIATIONS.md:15` says the list is incomplete; it has 28 rows against 69 title paragraphs in `docs/COMPATIBILITY.md:66-1852` (90 bold-led, 69 after dropping continuation labels).
- Two deviations of `docs/MEASUREMENT-COVERAGE.md` are in neither file: `v_get_pixel` after `v_clrwk` (0xFFDF versus 0xFFFF, parked 2026-09-06) and `D-VDI-25` (`vro_cpyfm` oversized destination; `docs/api/vdi/_discrepancies.md:44`).

## Work

1. Add a row per sanctioned deviation (trigger, both sides, basis, status link).
2. Add the two missing ones.

## Acceptance

- Every paragraph title of the section has a row or a stated reason; `cargo xtask doc-check docs/DEVIATIONS.md` clean.

## Added from V70 (owner, 2026-12-17)

The V70 audit (`docs/audits/2026-12-17-v70-vdprobe-classification.md`) found two `docs/DEVIATIONS.md` items; they are
part of this ticket's work:

3. VDPROBE-002: add the rows for K5D (`v_fillarea` with 1024 or more vertices, decision C) and TXZ (fonts of an ended
   program); both are sanctioned in `docs/COMPATIBILITY.md`, so step 1 covers them; name them in the receipt.
4. VDPROBE-003: correct the row of [V42](V42.md) (says "open", the ticket is PARKED) and the row of [V45](V45.md) (says
   "likely done"; measured 2026-12-17: ZG012 equal, ZG013 still 98 px off, now on the acceptance of [V41](V41.md)).

Acceptance also: the four rows match the ticket states and the V70 measurement
(`measurements/measurement-2026-12-17-v70/RUNINFO.TXT`).

## Landed (2026-12-17)

`edbce6d5b` (researcher `6ade0b209`, `533dde7a6`): every title paragraph of `docs/COMPATIBILITY.md` has a
`docs/DEVIATIONS.md` row or a stated reason; the two MEASUREMENT-COVERAGE deviations, K5D, TXZ, the corrected V42 and
V45 rows and an A76 row are in. Three rows without a sanction or a live ticket went to TASK/SPEC05.md. The
`v_get_pixel` after `v_clrwk` row is the state of 2026-09-06, not re-measured. Documentation-only ticket: stays OPEN
until the owner closes it.

## Added from V41 (2026-12-18)

Two "read" findings of the V41 developer receipt (`TASK/V41-STATUS-UNFINISHED.MD`, section "Proposed rows") are covered by
`docs/COMPATIBILITY.md` but have no `docs/DEVIATIONS.md` row yet: the `vst_load_fonts` scratch buffer with plain scaled
or rotated text, and a font effect cell wider than 1024 px. Add a row for each, or state why none is needed.

V45 is OBSOLETE since 2026-12-18 (fixed by V41): its `docs/DEVIATIONS.md` row goes.
