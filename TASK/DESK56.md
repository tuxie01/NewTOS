# DESK56 — Two drop paths in `dir.rs` discard the return value of `do_aopen_drop`

Status: OBSOLETE (2026-12-21) | Priority: P3 | Reason: owner 2026-12-21 (LEGACY02): overtaken, docs/audits/2026-12-21-legacy02-part-a.md | Target: DESK62

Migrated (owner batch 20, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: 526ad8ac0 (docs(task): close six open tickets per the open-list review) added the receipt TASK/DESK56-STATUS-DONE.MD itself, the report of this research or measurement ticket (16 files), bookkeeping or bulk commit, not accepted as evidence

Line 3 before the migration:
Status: **ERLEDIGT** 2026-10-17 ([Quittung](DESK56-STATUS-DONE.MD)) · Prioritaet: **P3** · Typ: Abweichung von EmuTOS — Nebenfund aus [DESK50](DESK50.md)

Dependencies: [DESK50](DESK50.md) (`do_wopen`/`do_diropen`, `w_obid`)

## Facts

In EmuTOS the return value of `do_aopen`, on a drop onto a program icon, sets `exit_desktop` (`references/emutos/desk/deskfun.c:1034`, `:1249`). Two paths in `desk::dir` (the kernel's former `desk` module) discard it. Check the effect: does the desktop correctly leave its loop after a drop start?

The finding comes from the DESK50 work ([status file](DESK50-STATUS-DONE.MD),
section *Offen*, "open") and is **not verified**. First step: read the
EmuTOS place and hold our code against it before anything is changed.

## Work

1. Read the EmuTOS place, check or extend the spec in `docs/api/desktop/`.
2. Show the deviation (source + QEMU run) or close as conformant.
3. Align 1:1 (ADR-022), without a workaround.

Acceptance: behaviour as EmuTOS, evidence under `measurements/`, baselines kept.

## Status history

- 2026-12-21: set to OBSOLETE by `cargo xtask set-status` (was "Status: PARKED (2026-11-11) | Priority: P3 | Reason: legacy, evidence unverified; receipt DESK56-STATUS-DONE.MD exists | Reopen: a per-ticket reading identifies the commit that carries the work and the owner confirms it")
