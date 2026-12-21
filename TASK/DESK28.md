# DESK28 — `\AUTO\` sets no working directory

Status: OBSOLETE (2026-12-21) | Priority: P2 | Reason: owner 2026-12-21 (LEGACY02): overtaken, docs/audits/2026-12-21-legacy02-part-a.md | Target: PROC04

Migrated (owner batch 19, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by b48703149 (fix(desk): AUTO launches start from the root again), named by body

Line 3 before the migration:
Status: **ERLEDIGT** (2026-09-24, teils zurueckgezogen) · Prioritaet: **P2** · Typ: Kompatibilitaetsdefekt — Nebenbefund DESK18

Dependencies: [DESK18](DESK18.md) (done)

## Facts

DESK18 built the directory step for every start **from the desktop**.
The second start path does not have it: `crate::launch::run_auto_folder`
(`kernel/src/launch.rs`) calls the loader directly, without `Dsetdrv`/`Dsetpath`.
A `.NCP` in `C:\AUTO\` that opens a file by bare name therefore
sees the root.

That is the same defect as DESK18 in the other place, and it is the
path through which drivers and utilities start on a real card.

## Work

Attach the directory step from `desk::pro::set_default_path` to the
AUTO start path — EmuTOS's place is `bios/bios.c`'s `autoexec`; check there
which path TOS sets (root or `\AUTO\`). Acceptance:
put `CURDIR.NCP` (from DESK18, `sdk/examples/curdir.c`) into `C:\AUTO\` and
read its log.

## Working rule

[Common rules](README.md) apply.

---

## Completion (2026-09-24)

**Built — but half of the premise withdrawn.** The source does not say
`\AUTO\` but **the root of the boot drive**: `run_auto_program`
passes the full path to `Pexec(PE_LOADGO, …)` and `autoexec` calls neither
`Dsetdrv` nor `Dsetpath` (`bios/bios.c:685-733`). The working directory of the
AUTO child is pure inheritance: `Pexec` copies drive and directory table
from the caller's basepage (`init_pd_files`, `bdos/proc.c:400-410`), and the
caller is the BIOS with `Dsetdrv(bootdev)` (`bios/bios.c:827`) and the root DND
that `ckdrv` mounts on first access (`bdos/fsdrive.c:119-131`). That an
AUTO program sees the root is therefore **not** the defect the ticket
suspected — that is TOS.

What remains and was built: NewTOS keeps drive and directories global
(documented placeholder for `p_curdrv`/`p_curdir`), so a
`Dsetpath` of one AUTO program *leaks* into the next and into the desktop —
which cannot happen on EmuTOS because of the copy.
`crate::launch::set_auto_default_path` restores the BIOS state (boot drive,
root on every drive) before every program and once after the loop.

* Code: `kernel/src/launch.rs` (`set_auto_default_path`, two calls in
  `run_auto_folder`).
* Specification: `docs/api/emutos-boot-flow.md` §3, section
  *The working directory an AUTO program starts in (DESK28)*.
* Measurement: `measurements/measurement-2026-09-24-desk22-desk23-desk28-desk29/` §1-2.
  Before `CURDIR: drive C:\SUB` / `read "PROOF: C:\SUB"`, after
  `CURDIR: drive C:` / `read "PROOF: C:\ (root)"`, same card, same
  boot, three files difference.
* Check: `cargo xtask build` rpi4/qemu-virt 64/94 (base 64/94),
  `cargo clippy` 80/125 (base 80/125), 0 hits in `desk/`,
  `cargo run -p xtask -- test` 938/0/1 (base 938/0/1), `fsck_msdos -n`
  clean, 0 `[EXC]`/`[PANIC]`.
* Open: hardware acceptance, point **55** in
  `docs/api/desktop/_hw-test-2026-09-17.md` — the multi-drive part (C-F) cannot
  be checked in QEMU with one partition.

## Status history

- 2026-12-21: set to OBSOLETE by `cargo xtask set-status` (was "Status: PARKED (2026-11-11) | Priority: P2 | Reason: legacy, evidence unverified; receipt DESK28-STATUS-DONE.MD exists | Reopen: a per-ticket reading identifies the commit that carries the work and the owner confirms it")
