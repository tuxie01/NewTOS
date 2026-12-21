# DESK10 — `desk/` calls GEMDOS/BIOS/XBIOS through the trap instead of as Rust functions

Status: DONE (2026-12-21) | Priority: P3 | Commit: 846ba999b | Receipt: DESK10-STATUS-DONE-2.MD

Migrated (owner batch 15, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by 398c45cc2 (feat(desk): File -> Execute EmuCON starts the cons), named by body

Line 3 before the migration:
Status: **ERLEDIGT (2026-09-23) — Pi-Sichtabnahme offen** · Prioritaet: **P3** · Typ: Strukturluecke desk/ (G6 der Lueckenliste)

Dependencies: —

## Facts

`docs/analysis/desk-aes-gaps-2026-09-14.md` § G6: `desk/` calls GEMDOS
directly as Rust functions (`dir.rs` 9 functions, `model.rs`
`Fsfirst`/`Fsnext`/`Fsetdta`), not through the trap. So the
desktop runs past the ABI every application uses — errors in the
trap layer stay invisible (memory `desktop-bypasses-app-abi-path`).

## Work

Switch the call sites to the trap (pattern: the AES calls in
the module root of the kernel's `desk` module already go through `svc`), behaviour unchanged;
regression evidence by screendump and `xtask test`.

## Working rule

[Common rules](README.md) apply.

## Completion

**Status:** DONE (2026-09-23) — Pi visual acceptance open.
**Artefact:** uncommitted in the tree on `desk-rebuild`, base HEAD `987d74b0c` (old hash `8e855d2`);
receipt [DESK10-STATUS-DONE.MD](DESK10-STATUS-DONE.MD), evidence in
`measurements/measurement-2026-09-23-desk10/`.

New is `desk::dosbind` (a module of the kernel's former `desk` module; its bindings live today in
`programs/newtos-gem/src/gemdos.rs`), the
GEMDOS/BIOS counterpart of the aesbind block in the `desk` module root, as a module of its own
separated exactly where EmuTOS separates: the AES binding is desk-local
(`desk/gembind.c`), the GEMDOS binding is the shared header
`include/gemdos.h` over `include/bdosbind.h`'s `trap1()`. It issues `svc #1`
(GEMDOS) and `svc #13` (BIOS) with the function number in `x8` and the
arguments in `x0..x7` in TOS order (`docs/ARCHITECTURE.md`) and
holds 14 bindings with EmuTOS's own names: `dos_sdta`, `dos_sfirst`,
`dos_snext`, `dos_open`, `dos_create`, `dos_close`, `dos_read`, `dos_write`,
`dos_delete`, `dos_rename`, `dos_mkdir`, `dos_rmdir`, `dos_setdt` and
`drvmap` (EmuTOS `Drvmap`, lower case per `CLAUDE.md`). The desktop calls no
XBIOS function, so there is no `svc #14` binding.

Switched over were `dir.rs` (ten wrappers, same signatures — **no**
call site had to change), `inf.rs` (reading and writing `NEWDESK.INF`),
`model.rs` (the directory scan) and `app.rs`/`main.rs`/
`mod.rs` (`drvbits()` → `drvmap()`). The search
`/usr/bin/grep -rn "tos_api::bdos\|tos_api::gemdos\|tos_api::bios\|tos_api::xbios" kernel/src/desk/`
went from 11 lines with 8 real calls to **4 lines, all comments**.

**The two places where the difference is real** had to be
settled first, and neither moved anything: the **DTA** lives in the basepage of the
running process (`bdos/fsmain.c:396-405`), `current()` is **null** during
`desk::run`, and `tos-api/src/bdos/fs/find.rs` (lines 52-105 at `6a5fd1794`) routes exactly
this caller to its `KERNEL_DTA` cell — the same cell and the same
44-byte stack buffer as with the direct call; **pointer arguments** are read
**raw** by the GEMDOS file layer (`tos-api/src/bdos/fs/mod.rs` lines 23-33 and `tos-api/src/bdos/fs/file.rs`
lines 297 and 373, both at `6a5fd1794`);
`usermem::resolve_kva` sits only in the AES title reader and in XBIOS `Setscreen`,
so a kernel VA arrives unchanged.

**Check actually performed.** A host test is **not possible** for this
change — it lies entirely in `kernel/` with a forced target, and
`xtask test` runs only `tos-api`/`tos-types`/`xtask`
(`tools/xtask/src/main.rs` line 582 at `6a5fd1794`). The evidence was taken in QEMU raspi4b,
in four before/after **pairs**, all without `[EXC]`/`[PANIC]`: (1) boot image
**file-identical** and boot log `diff`-empty, including the
`Drvmap` line; (2) run with a given `NEWDESK.INF` — both windows
come back with full content (26 and 1 entries), image file-identical;
(3) `Options → Save desktop` through the real user interface, image mounted,
file read out — **byte-identical**, SHA-256 `3671808d…` on both sides;
(4) the file-operation run (`Dcreate`, `Fcreate`+`Fwrite`, copy with
`Fdatime`, `Frename`, recursive delete, counting run) **12 of 12 passed
on both sides, same output and byte-identical card image**;
`fsck_msdos` without complaint. `cargo run -p xtask -- test` 929/0/1; both
boards built fresh, tos-api 64 / kernel 94, clippy 80/125 — delta 0, zero
hits in the kernel's `desk` module.

**The comparison images from `measurements/measurement-2026-09-23-desk08-desk09/` no longer serve
for this** — they predate `987d74b0c` (old `8e855d2`, "no window at start")
and still carry the start window; the comparison gives 118314 pixels that have
nothing to do with DESK10. Both sides of the pairs were therefore taken on `987d74b0c`,
the "before" side from a detached worktree.

**One named deviation deliberately stays:** EmuTOS reads the
drive list with `dos_sdrv(dos_gdrv())` (`deskapp.c:714`), NewTOS with
`Drvmap` — the same bit mask from the same table. Aligning it would be a
behaviour change and needs its own ticket.

**Open hardware acceptance:** Pi 4, HW checklist point **36**
(`docs/api/desktop/_hw-test-2026-09-17.md`). QEMU shows one drive, the
card has four.

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `6a5fd1794` (the migration line names `398c45cc2`, which is DESK06; the bindings
moved into `newtos-gem` with `b100395c8`, DESK43 U6b) by the owner decision of 2026-12-21 in
[LEGACY02](LEGACY02.md); bookkeeping only, no code change. Audit row DESK10 of
`docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN (host test). Evidence:
`programs/newtos-gem/src/gemdos.rs:301@dos_sdrv` and its siblings; the desktop crate depends only on `newtos-gem`
and `tos-types`: host test `programs_tests::desktop_depends_only_on_newtos_gem_and_tos_types` 1/0 in the audit run
(`measurements/measurement-2026-12-21-legacy02-a/RUNINFO.TXT`). The named `Drvmap` deviation above was closed by
DESK11.
