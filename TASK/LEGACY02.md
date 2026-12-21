# LEGACY02 — the 72 legacy-parked VDI, AES and desktop tickets: done at main, still open, or overtaken

Status: OBSOLETE (2026-12-21) | Priority: P2 | Reason: owner 2026-12-21: sweep complete, 65 DONE and 7 OBSOLETE (audits c1e3c6e8b, 0d588e815); findings in TOOL79 and LEGACY03 | Target: LEGACY03

Type: audit (read-only, no product change). Owner decision 2026-12-21: before the remaining VDI/AES/desktop work is
planned, every legacy ticket of these groups parked at the migration of 2026-11-11 with "legacy, evidence unverified"
gets a verdict. Their `Reopen` condition is exactly this: "a per-ticket reading identifies the commit that carries the
work and the owner confirms it".

## Scope

Part A (desktop and VDI, 28 tickets): DESK01 DESK02 DESK03 DESK04 DESK05 DESK06 DESK10 DESK11 DESK12 DESK21 DESK22
DESK28 DESK30 DESK32 DESK34 DESK35 DESK36 DESK37 DESK38 DESK41 DESK42 DESK44 DESK45 DESK50 DESK56, V03 V12 V16.

Part B (AES, 44 tickets): A05 A06 A07 A08 A09 A10 A11 A12 A13 A14 A15 A16 A22 A23 A24 A26 A27 A28 A29 A32 A33 A34 A36
A38 A48 A62 A64 A67 A71 A72 A73 A76 A79 A82 A91 A93 A95 A97 A98 A100 A103 A105 A107 A109.

Not in scope: the tickets the owner parked with a reason of their own (2026-11-11 and later); they are known
deviations, decided separately.

## Work

For each ticket one verdict, with the evidence it rests on:

- **DONE AT MAIN**: the behaviour the ticket asks for is on `main`; name the commit that carries the work and the
  evidence (code `path:line@symbol` against the EmuTOS cite, a host test, a tosdiff case or a run directory).
- **STILL OPEN**: what is missing at `main`, against EmuTOS (`file:line`), and whether a card program shows it.
- **OVERTAKEN**: superseded by a later ticket or design (ADR, DESK43 rebuild); name it.
- **UNCLEAR**: what would decide it.

A verdict rests on measurement where the claim is behaviour and a measurement is cheap (existing tosdiff tables, host
tests, a QEMU screendump); otherwise it is marked "read". Order: part A first, part B in a second run.

## Acceptance

- Two audit reports in docs/audits/ (part A, part B, dated by their run): one row per ticket, the
  counts per verdict.
- The owner decides per verdict; the lead then sets the states (`DONE` only through a tester's `accept`).

## Owner decision 2026-12-21

Both parts audited: docs/audits/2026-12-21-legacy02-part-a.md (landed c1e3c6e8b) and
docs/audits/2026-12-21-legacy02-part-b.md (landed 0d588e815). 65 DONE AT MAIN, 7 OVERTAKEN, none still open.

- The 65 DONE AT MAIN are closed as A127 was: a developer records line 3 `IMPLEMENTED` with the commit that carries
  the work (the audit's commit column), a tester accepts against the audit's evidence. The developer translates
  each ticket to English in the same commit (CLAUDE.md, translate on touch).
- The 7 OVERTAKEN go to `OBSOLETE` with their target: DESK22, DESK35, DESK37 and A28 → DESK43; DESK28 → PROC04;
  DESK56 → DESK62; A06 → A56. The developer translates them first; the lead sets the state afterwards.
- The findings become [TOOL79](TOOL79.md) (LEGACY02B-001, P2) and [LEGACY03](LEGACY03.md) (LEGACY02A-001,
  LEGACY02B-002, LEGACY02B-003, P4).
- Batches: part A (28 tickets); part B in two halves (A05 to A29, A32 to A109).

## Status history

- 2026-12-21: set to OBSOLETE by `cargo xtask set-status` (was "Status: OPEN (2026-12-21) | Priority: P2")
