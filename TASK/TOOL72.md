# TOOL72 — A tosdump table kind that patches a `bcon*_vec` slot, so the BIOS22 probe moves to tosdiff

Status: OPEN (2026-11-27) | Priority: P3

Type: developer (tosdump), then tester. Follow-up of TASK/BIOS22.md under the rule for fixes accepted by a probe
(CLAUDE.md, "Testing").

## Facts

- TASK/BIOS22.md will be accepted with the permanent probe its contract specifies
  (`docs/api/bios/_bcon-vec-contract.md`, section 12, cases B01-B14), run on the pinned oracle and on NewTOS.
- The round-1 call tables issue queries only. The probe's cases need a case kind that installs a routine in a
  page-0 cell from a `Supexec` callback, logs its calls (`dev`, `what`, count), makes the calls under test in user
  state, and restores the cell afterwards; one routine signature per side (m68k packed LONG, NewTOS `x0`/`x1`).

## Work

1. Design the case kind in `docs/TOS-REFERENCE-DUMPER.md` (what it may write, how the cell is restored on both sides,
   how the call log is printed), then implement it in the dumper.
2. Move the probe's cases into a table with oracle references for the profiles the probe ran on. Case B12 (child
   process) and B09b (NewTOS-only nesting bound) may stay in the probe if the table kind cannot express them.

## Acceptance

- The BIOS22 probe cases are in a table with oracle dumps and equal NewTOS results (B12 as the documented
  difference), or the reason why a case cannot be expressed is recorded in `docs/TOS-REFERENCE-DUMPER.md` and that
  case stays in the probe with a documented run command.
- Existing tables and frozen references unchanged; `cargo xtask test` green.
