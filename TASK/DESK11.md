# DESK11 — The desktop reads the drive list with `Drvmap`, EmuTOS with `Dsetdrv(Dgetdrv())`

Status: DONE (2026-12-21) | Priority: P4 | Commit: 846ba999b | Receipt: DESK11-STATUS-DONE-2.MD

Migrated (owner batch 15, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by 0ffb333ae (feat(desk): drive map through GEMDOS, Desktop info), named by body

Line 3 before the migration:
Status: **ERLEDIGT (2026-09-24) — Pi-Sichtabnahme offen** · Prioritaet: **P4** · Typ: Konformitaet desk/ — Nebenbefund DESK10

Dependencies: [DESK10](DESK10.md) (done)

## Facts

EmuTOS's desktop gets the drive mask through GEMDOS: `dos_sdrv(dos_gdrv())`
= `Dsetdrv(Dgetdrv())`, whose return value is the bit mask
(`references/emutos/desk/deskapp.c:714`). NewTOS calls BIOS `Drvmap` (0x0A)
— the same bit mask from the same table (`tos-api/src/bios/mod.rs` lines 223-224 and
`tos-api/src/bios/drive.rs` line 145, both at `6a5fd1794`), but a different call. DESK10 switched the call to the
trap without changing **which** call it is (the order was
"behaviour unchanged").

## Work

Switch to `dos_sdrv(dos_gdrv())` (`dosbind.rs` does not have the binding
yet — two lines), call sites `app.rs`, `main.rs`, `mod.rs`;
show that boot log and drive list are unchanged.

## Working rule

[Common rules](README.md) apply.

## Completion

**DONE (2026-09-24) — Pi visual acceptance open.** Receipt:
[DESK11-STATUS-DONE.MD](DESK11-STATUS-DONE.MD).

`desk::dosbind` (the kernel's former `desk` module) has two new bindings — `dos_gdrv()`
(`Dgetdrv`, 0x19) and `dos_sdrv(drv)` (`Dsetdrv`, 0x0E) — and the three
call sites (`app::app_blddesk`, `main::check_alt_letter_key`,
`mod::run`'s boot line) now read the mask as `dos_sdrv(dos_gdrv())`.
`drvmap()`, the `bios_trap0` helper and the `DRVMAP` constant are
deleted; so the desktop makes **no BIOS and no
XBIOS call** any more.

**Check performed.** Built fresh per board (`cargo clean -p kernel
-p tos-api` before): tos-api 64 / kernel 94 on both, rc 0 (base 64/94,
delta 0); clippy tos-api 80 / kernel 125 on both (base 80/125), zero
hits in the kernel's `desk` module; `cargo run -p xtask -- test` 932/0/1.
QEMU raspi4b, same card image, before (detached worktree on
`6a5fd1794`, old hash `8d271cb`) against after: the boot log differs in **one**
line — the kernel size —, the drive line
`[desk] desktop up (1 drives, 0 window(s) from the context)` is
identical, the boot images are byte-identical (md5
`a53b0a3f076d7040d0a0f92f9152e611`, pixdiff 0), and the two
card images compare byte for byte equal. Zero `[EXC]`/`[PANIC]`.
Evidence: `measurements/measurement-2026-09-24-desk01-desk02/`.

**Open hardware acceptance.** Pi 4, HW checklist point **37**, step 1:
QEMU shows **one** drive, the card has **four** (`C:`–`F:`) — exactly the
part the emulator does not cover.

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `0ffb333ae` by the owner decision of 2026-12-21 in [LEGACY02](LEGACY02.md);
bookkeeping only, no code change. Audit row DESK11 of `docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN
(read). Evidence: all four readers use `dos_sdrv(dos_gdrv())` (`programs/desktop/src/ins.rs:203@ins_devices`,
`programs/desktop/src/inf.rs:1317@drivemask`); QEMU run `measurements/measurement-2026-09-24-desk01-desk02/` (boot log
and screen equal).
