# BIOS22 — BIOS character calls dispatch through the `bcon*_vec` tables as on EmuTOS

Status: IMPLEMENTED (2026-11-27) | Priority: P2 | Commit: self | Missing: tester run: the probe bvprobe on the oracle (tt, falcontc) and on NewTOS with bios-arg-trace, the retest tables with the new bios-bconvec-r1.tsv, APITEST, both boards booted

Type: researcher (spec gate), developer, tester. Owner decision 2026-11-20 (EmuTOS is the yardstick), from finding
6.2 of `docs/api/bios/_sysvars-contract.md` (TASK/BIOS19.md).

## Facts

Read from source, not measured:

- EmuTOS dispatches `Bconstat`, `Bconin`, `Bcostat` and `Bconout` through four tables of eight longs each in the
  system variables, `_bconstat_vec`, `_bconin_vec`, `_bcostat_vec`, `_bconout_vec` (`$51E-$59D`;
  `references/emutos/bios/bios.c:932,976,1009,1161`). A program redirects a device by patching a slot.
- NewTOS does not write the tables and does not call through them; `PAGE0_HOOKS`
  (`tos-api/src/bdos/process/hooks.rs:283@PAGE0_HOOKS`) does not watch them, so a patched slot is neither served
  nor warned: a gap of ADR-031 rule 1 ("never silent").
- No program in the searched trees patches them; the gitignored `Applications/` tree was not searched.

## Work

1. Spec gate: the tables' layout, boot contents and the call convention of a slot from the EmuTOS source; what a
   slot holds on NewTOS (the m68k routine address has no counterpart), how a process's patched slot is called
   (upcall, as `kbdvec`) and what the per-process page 0 means for it. Choices go to the owner, an ADR-031
   amendment included.
2. Implement as decided.

## Acceptance

- A probe patches a `Bconout` slot and sees its routine called; the unpatched tables read as specified; the same
  probe on the pinned oracle.
- No case that was equal before in `bios-r1.tsv`, `bios-core-r1.tsv`, `xbios-chardev-r1.tsv`,
  `xbios-system-r1.tsv` differs newly; `cargo xtask test` green; both boards build; doc-check 0 failures.

## Owner decisions 2026-11-27 (spec gate, first part)

The researcher's spec gate (`fbae1ddb2`, file `_bcon-vec-contract.md` under `docs/api/bios/` on branch
`worktree-agent-a60dd285bae99a9ba`, not landed) returned GAPS with eight questions (§9). The owner followed the
lead's recommendations for the first two ("ok mit denen Empfehlungen"):

- **Q1 A:** one executable stub per distinct EmuTOS routine in the stub page; equal EmuTOS values stay equal, a
  program that chains to the old pointer reaches the native behaviour.
- **Q2 B:** every caller honours a patched slot as on EmuTOS: the BIOS trap and the GEMDOS, AES and kernel callers
  that EmuTOS routes through the trap (EmuCON's console I/O runs through these tables, `cli/cmd.h:83-85,194-196`).

Q3-Q8 go to the owner with the lead's recommendations. Open point 3 of the gate (slot 1 on the Falcon profile) is
answered by the BIOS21 read cases: slot 1 holds ROM routine addresses on both oracle profiles, different per
profile.

## Owner decisions 2026-11-27 (spec gate, second part)

The owner followed the lead's recommendations for Q3-Q8 ("ok machen wir so wie empfohlen"):

- **Q3** a patched routine runs with super on, restored at return (the `kbdvec`/`Supexec` rule); arguments in
  `x0`/`x1` zero-extended; the result is the low 32 bits sign-extended (the trap-argument rule; the BIOS returns a
  LONG).
- **Q4 A** the tables are per process (page 0 of the process); the kernel calls only the running process's own
  code. A patch by a resident program or an accessory does not reach other processes: a difference to EmuTOS that
  gets a row in `docs/DEVIATIONS.md`.
- **Q5 A** recursion as on EmuTOS: a routine that calls its own slot through the trap is called again, bounded by
  the existing upcall nesting limit (8, then `Pterm(-998)`); chaining to the old pointer reaches the native path.
- **Q6** slot 1 holds the stub of the AUX entry; the `MAPTAB` entries stay non-callable (XBIOS05) and are not part
  of this ticket.
- **Q7** ADR-031 and rule S10 (`docs/api/_super-state.md`) get amendments for the kernel reading these cells to call
  them; their wording goes to the owner before the developer starts.
- **Q8** one warning key per table (four per process), for a patched slot that is still not called (AES/VDI callers
  without a program frame, e.g. bell, VT52).

Next: the researcher works the decisions into the contract and drafts the two amendments; the lead lands it.

## Owner decisions 2026-11-27 (spec gate, third part)

The owner approved the remaining points of the contract `docs/api/bios/_bcon-vec-contract.md` ("freigabe erteilt"):

- **R2 (a)** the class K callers (AES form-dialog bell, VDI VT52 writer and `v_curtext`, VDI key polls) are not
  served in this ticket; a patched slot they pass natively is warned (Q8), and `docs/DEVIATIONS.md` gets the
  conditional second row of section 11. Serving them is TASK/BIOS24.md.
- **R1 A** a class G call reaches a patched slot through a resumable state machine per GEMDOS console function;
  unpatched cells keep the native path.
- **Amendments (Q7).** The ADR-031 amendment of section 10.1 is entered verbatim in `docs/MEMORY.md` (lead,
  b80eadd86). The developer enters S10 and S11 of section 10.2 in `docs/api/_super-state.md` verbatim, and both
  rows of section 11 in `docs/DEVIATIONS.md` (the second one because R2 (a) leaves class K unserved), in its
  `feat` commit.
- R3-R5 stay with the developer's defaults of section 13.
- The acceptance probe of section 12 gets its tosdiff follow-up, TASK/TOOL72.md.
