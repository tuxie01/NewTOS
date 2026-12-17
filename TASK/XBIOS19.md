# XBIOS19 — `Bioskeys` returns a pointer to the default structure, not to the current one

Status: IMPLEMENTED (2026-12-17) | Priority: P3 | Commit: self | Missing: tester run of bkprobe P1-P7 on oracle tt, falcontc and NewTOS raspi4b, retest of xbios-chardev-r1.tsv and bios-sysvars-r1.tsv

Migrated (owner batch 12, 2026-11-11), evidence: TASK/XBIOS19.md status line: GEPARKT 2026-10-31 (Anwender, Vor-Start-Pruefung: kein Programm ruft Bioskeys)

Line 3 before the migration:
Status: **GEPARKT** 2026-10-31 (Anwender, Vor-Start-Pruefung: kein Programm ruft Bioskeys) · Prioritaet: **P3** · Typ: Developer — Anwenderentscheidung 2026-10-29 („wenn es in EmuTOS so ist“), Nachlauf aus [XBIOS02](XBIOS02.md)


## Facts

- EmuTOS: `bioskeys` is `void`; `d0` keeps the value of `get_keytbl()`, the address of the country's **unchanging**
  default structure, not `&current_keytbl` (`references/emutos/bios/ikbd.c:136-140`; oracle `0x00E06E8C`, ROM). On
  the oracle the return of `Bioskeys()` therefore **differs** from that of `Keytbl(-1,-1,-1)`.
- NewTOS since XBIOS02: the address of the current structure it has just reset, so **equal** to `Keytbl(-1,-1,-1)`
  (`docs/api/xbios/18-bioskeys.md`, "Return value").

## Work

1. An own default structure in the caller's address space, read-only for programs; `Bioskeys` returns its address.
   Adapt the spec's "Return value".
2. A case on both sides: the `Bioskeys()` return differs from `Keytbl(-1,-1,-1)`, and the three pointers behind it
   point at the default tables (probe K07/K11).

## Acceptance

- The probe as above equal to the oracle (pointer relation, not pointer value); `cargo xtask test` green; STATUS in
  the same commit.

[Common rules](README.md) apply.

## Reopened (owner, 2026-11-20 and 2026-12-17)

TASK/BIOS23.md: EmuTOS is the yardstick, "no program calls it" no longer keeps a difference parked. The review
`docs/analysis/bios-parked-review-2026-11-20.md` (section XBIOS19) classes it (a): spec ready for the behaviour
(`docs/api/xbios/18-bioskeys.md` states EmuTOS's value and the NewTOS difference); the fix needs a second, read-only
copy of the power-up `struct keytbl` and its three tables in the caller's address space, which touches the page-0
layout of `tos-api/src/bdos/process/loader.rs` (the risk); the probe K07-K11 lives only in an immutable run
(`measurements/measurement-2026-10-28-xbios-chardev-audit/method/xcprobe.c`), so a permanent probe under
`tosdump/probes/` is needed (CLAUDE.md "Testing"). Started 2026-12-17 after TASK/XBIOS16.md.

Order:

1. Researcher: spec gate for `Bioskeys` (`docs/api/xbios/18-bioskeys.md`) and for where the default copy lives in the
   caller's address space (page-0 layout, `KEYTBL_AREA_VA`, `RESERVED_LOW_END`); what the probe must show on the
   oracle (tt, falcontc). Questions to the owner with recommendations.
2. Developer: permanent probe, the fix as specified, mapping rows.

## Localization (lead, 2026-12-17)

`cargo xtask deps bioskeys --down`: `get_keytbl`, `get_kbd_index`, `get_country_record` (mapped,
`kernel/src/keymap.rs@restore_default`, `@init_from_disk`, `@select_builtin`); `get_current_country_input` and
`get_default_country` are unmapped (`bios/country.c`). `--up`: `kbd_init` (mapped, `kernel/src/keymap.rs@init_from_disk`),
`xbiostrap` through `xbios_vecs[0x18]` (mapped, `tos-api/src/xbios/mod.rs@dispatch`), `biostrap`; `bios_init` and
`biosmain` (boot code, no TOS-visible caller) are unmapped.

- NewTOS functions: `tos-api/src/xbios/keytbl.rs@bioskeys` (and its `publish`, the default image),
  `tos-api/src/bdos/process/loader.rs@KEYTBL_AREA_VA` (page-0 area).
- Retest: the new permanent probe on the oracle (tt, falcontc) and NewTOS; `xbios-chardev-r1.tsv` (`Keytbl`),
  `bios-sysvars-r1.tsv` (page-0 layout); `mapping.tsv` rows for `get_current_country_input` and
  `get_default_country` or their reason.

## Spec gate returned GAPS (2026-12-17); open with the owner

Researcher commit `7f9bba8aa` on branch `worktree-agent-ad9bdd6ff50ea6961` (not landed): `docs/api/xbios/18-bioskeys.md`
("To build", "Placement options", the probe cases P1-P7, Open points Q1-Q4) and `docs/api/xbios/10-keytbl.md`. The
lead applies the standing rules: Q2 (pointer identity after `Bioskeys`, as the oracle copies the struct) and Q4
(build it) follow from "EmuTOS is the yardstick" and the queue order of 2026-11-20; Q3 (one new permanent probe
`bkprobe.c` under `tosdump/probes/`, P1-P7, no key strokes) is craft. Open with the owner: Q1, where the read-only default copy
lives: A (page 0 at `0x9A0`, per process, writable only in super state like every system variable; small change,
lead's recommendation) or C (a shared page, read-only always, global address like ROM; touches the MEM12 mapping
code). P3, P4 and P6 are measured by the developer's first oracle run of the new probe. The two unmapped functions
(`get_current_country_input`, `get_default_country`) get `mapping.tsv` rows with the reason "no counterpart by
design: no OS-header country and no NVRAM on the Pi".

## Decisions (2026-12-17)

- **Q1: option A.** The lead named A as the default unless the owner preferred C; the owner said to continue
  ("weitergeht"). The read-only default copy lives in page 0 at `0x9A0` (size `0x238`, end `0xBD8`), per process,
  writable only in super state like every system variable. No program writes a ROM key table, so the residual
  difference to ROM has no program-visible effect.
- **Q2, Q3, Q4 (lead, standing rules):** pointer identity after `Bioskeys` as the oracle; one new permanent probe
  `bkprobe.c` under `tosdump/probes/`, cases P1-P7; build it.

Order: the spec branch is landed as it is; the developer (1) writes the probe and runs it on the oracle (tt,
falcontc) for P3, P4, P6, reports before the fix if a value disagrees with the spec, (2) builds the fix, records the
decisions under "Open points" of `docs/api/xbios/18-bioskeys.md`, adds the `mapping.tsv` rows.

## Status history

- 2026-12-17: reopened (was "Status: PARKED (2026-11-11) | Priority: P3 | Reason: owner pre-start check 2026-10-31: no program calls Bioskeys | Reopen: a program calls Bioskeys"): owner 2026-11-20 (TASK/BIOS23.md queue order, after XBIOS16) and 2026-12-17: started
