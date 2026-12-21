# DESK22 — A `.NCP` start leaves the mouse pointer on the text screen

Status: OBSOLETE (2026-12-21) | Priority: P3 | Reason: owner 2026-12-21 (LEGACY02): overtaken, docs/audits/2026-12-21-legacy02-part-a.md | Target: DESK43

Migrated (owner batch 19, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by b48703149 (fix(desk): AUTO launches start from the root again), named by body

Line 3 before the migration:
Status: **ERLEDIGT** (2026-09-24) · Prioritaet: **P3** · Typ: Defekt — Nebenbefund DESK06

Dependencies: [DESK06](DESK06.md) (done)

## Facts

DESK06 built the console path over EmuTOS's mode switch:
`sh_toalpha` (`references/emutos/aes/gemshlib.c:246-260`) takes the pointer
away (`gsx_mfset`/`ratexit`) and closes the workstation before the
text screen comes. The **existing** `.NCP` start path
(`desk::main::launch_native` of the kernel's former `desk` module) does not — it only calls
`fbcon::clear_and_home`, and the pointer stays on the text screen as a black spot.

Evidence: `measurements/measurement-2026-09-23-desk06/screendumps/redraw-C-program.png`,
spot at about (100, 197). The new EmuCON path does not have it
(`cli-C-console.png` is pointer-free).

## Work

Put `launch_native` on the same path DESK06 built
(`sh_toalpha`/`sh_tographic` through `shell_loop`), instead of only clearing the
screen. Screendump before/after.

## Working rule

[Common rules](README.md) apply.

---

## Completion (2026-09-24)

**Built.** `launch_native`'s `.NCP` arm now lies on the mode switch
DESK06 built, instead of only clearing the screen. New are
`crate::shell_loop::sh_alpha_enter` / `sh_alpha_leave` — one `sh_main` pass
for a character-oriented `NORMAL_APP`: both set `sh_isgem` the way
`shel_write(SHW_EXEC, isgraf, …)` would (`aes/gemshlib.c:173`), and then call
the real `sh_chgrf` (`:513-523`), so that `gl_shgem` stays the state against
which the next comparison runs. `sh_toalpha`'s `ratexit()` (`:256`) takes the
pointer away; the black spot is gone.

The order of the arm is `sh_main`'s: switch, warning on a
failed start (`fm_error`, `:722-723`), desktop rebuild,
`desk_busy_off` (`deskmain.c:2071`), which takes back the hourglass of `sh_tographic`.

* Code: `kernel/src/shell_loop.rs` (`sh_alpha_enter`/`sh_alpha_leave`),
  `desk::main` of the kernel's former `desk` module (`launch_native`, `Flavor::Console`).
* Specification: `docs/api/aes/shell-loop.md` §9, section *NewTOS
  implementation notes — the mode switch for a character program launched by
  the built-in desktop (DESK22)*.
* Measurement: `measurements/measurement-2026-09-24-desk22-desk23-desk28-desk29/` §3,
  `measurements/measurement-2026-09-24-desk22-desk23-desk28-desk29/screendumps/d22-before-C-program.png` (spot at (179,187)) against
  `d22-after-C-program.png` (pointer-free), same card, same click sequence.
* Check: as DESK28 (base values unchanged), 0 `[EXC]`/`[PANIC]`.
* Open: hardware acceptance, point **56** in
  `docs/api/desktop/_hw-test-2026-09-17.md`.

## Status history

- 2026-12-21: set to OBSOLETE by `cargo xtask set-status` (was "Status: PARKED (2026-11-11) | Priority: P3 | Reason: legacy, evidence unverified; receipt DESK22-STATUS-DONE.MD exists | Reopen: a per-ticket reading identifies the commit that carries the work and the owner confirms it")
