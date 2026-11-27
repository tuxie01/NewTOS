# TOOL71 — A tosdump table kind that writes, passes a script and waits, so the PSG probe moves to tosdiff

Status: OPEN (2026-11-27) | Priority: P3

Type: developer (tosdump), then tester. Owner decision 2026-11-27. Follow-up of TASK/SND06.md under the rule for
fixes accepted by a probe (CLAUDE.md, "Testing").

## Facts

- TASK/SND06.md will be accepted with the permanent probe its spec names under `tosdump/probes/` (spec
  `docs/api/xbios/_psg-group.md`, section on the probe), run on the pinned oracle and on NewTOS.
- The round-1 call tables issue queries only; a `+` prelude exists only for disk-table `Rwabs` reads. The PSG cases
  need a case kind that issues `Giaccess` writes and `Ongibit`/`Offgibit`, supplies a script buffer to `Dosound`,
  waits in 50 Hz steps and writes `conterm`, and restores the state afterwards.

## Work

1. Design the case kind in `docs/TOS-REFERENCE-DUMPER.md` (what it may write, how the state is restored on both
   sides, how a wait is expressed), then implement it in the dumper.
2. Move the probe's cases into a table with oracle references for the profiles the probe ran on.

## Acceptance

- The PSG cases are in a table with oracle dumps and equal NewTOS results, or the reason why a case cannot be
  expressed is recorded in `docs/TOS-REFERENCE-DUMPER.md` and that case stays in the probe with a documented run
  command.
- Existing tables and frozen references unchanged; `cargo xtask test` green.
