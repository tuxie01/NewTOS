# BIOS25 — Oracle read cases for the hardware-class system variables; code cites to the old `_boot-init.md` §7

Status: IMPLEMENTED (2026-12-18) | Priority: P3 | Commit: self | Missing: tester run of the table on both oracle profiles and NewTOS; DEVIATIONS rows 90-93 set to measured (lead)

Type: developer (tosdump table, comment cites), then tester. Follow-up of TASK/SPEC08.md; at the end of the queue.

## Facts

- TASK/SPEC08.md added `docs/DEVIATIONS.md` rows for `_nflops`, `_seekrate` with `_fverify`, `_sshiftmod` and
  `_longframe` (class "hardware" of `docs/api/bios/_sysvars-contract.md`). Their EmuTOS values are read from source
  only; `tosdump/cases/bios-sysvars-r1.tsv` covers only the served rows. The rows are marked "read" until measured.
- `docs/api/bios/_boot-init.md` section 7 is now a pointer to `docs/api/bios/_sysvars-contract.md`; code comments
  still cite section 7 as the table: `tos-api/src/bdos/process/loader.rs` (`§7`, `§7c`) and
  `sdk/libc/tests/sysvars-layout.c` (line 6).

## Work

1. Add `peek` cases for the five variables to a system-variable table, with oracle references for tt and falcontc;
   run them on NewTOS. Existing frozen references unchanged.
2. Point the code comments at `docs/api/bios/_sysvars-contract.md`.

## Acceptance

- The five values are measured on both oracle profiles and on NewTOS; each `docs/DEVIATIONS.md` row is "measured"
  with the run cited, or the row is corrected where the measurement disagrees (the lead brings that to the owner).
- No comment cites `_boot-init.md` §7 as the system-variable table; `cargo xtask test` green.
