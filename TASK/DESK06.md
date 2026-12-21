# DESK06 — File → Execute EmuCON: start the console from the desktop

Status: DONE (2026-12-21) | Priority: P3 | Commit: 846ba999b | Receipt: DESK06-STATUS-DONE-2.MD

Migrated (owner batch 15, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by 7dd743e1f (feat(desk): Read .INF file asks, checks and report), named by body

Line 3 before the migration:
Status: **ERLEDIGT (2026-09-23) — Pi-Sichtabnahme offen** · Prioritaet: **P3** · Typ: Funktionsluecke desk/

Dependencies: —

## Facts

`Item::ExecEmuCon` has no handler. EmuTOS starts its built-in console
(`deskmain.c`, `CLIITEM` → `run_cli`/`pgm_exec`). NewTOS has its own
console (`kernel/src/shell.rs`, EmuCON-like, today reachable only on qemu-virt and
over the serial line).

## Work

Read the source (how EmuTOS starts the console and returns), start our
console from the desktop — in graphics mode through a
text window or by switching to `sh_toalpha` and back
(`gemshlib.c`); return to the desktop as after a program run.

## Working rule

[Common rules](README.md) apply.

## Completion

**Status:** DONE (2026-09-23) — Pi visual acceptance open.
**Artefact:** uncommitted in the tree on `desk-rebuild`, base HEAD `3844cecf3` (old hash `84587a5`);
receipt [DESK06-STATUS-DONE.MD](DESK06-STATUS-DONE.MD), evidence in
`measurements/measurement-2026-09-23-desk06/`.

### The way: `sh_toalpha`, not a text window

The ticket's question ("text window or mode switch") is answered by the
source, not by taste: **EmuTOS has no text window in the
graphics screen.** `pro_run(FALSE, DEF_CONSOLE, …)` (`deskmain.c:753`) enters
`isgraf = FALSE` into `shel_write`, `sh_write` turns that into `sh_isgem = 0`
(`gemshlib.c:173`), and `sh_chgrf` (`:513-523`) then switches the screen off with
`sh_toalpha` (`:246-260`) — arrow pointer, `ratexit`,
workstation closed — and on again with `sh_tographic` (`:223-239`). The
memory rule "a launched TOS application owns the whole screen"
holds for the console **more strongly** than for an application: EmuCON does not draw
over the desktop; the desktop *process* ends and EmuCON has the
machine.

### What was built

* New `desk::pro` (then in the kernel; today [`programs/desktop/src/pro.rs`](../programs/desktop/src/pro.rs)) = EmuTOS
  `desk/deskpro.c`: `pro_run` (command-tail image: length byte, NUL,
  `0x0D` — "just like Atari TOS", `deskpro.c:57`), `pro_exec`
  (hourglass + `shel_write`; the hourglass goes away again only on **failure**) and
  `desk_busy_on`/`desk_busy_off` (`desksupp.c:1840-1852`).
* Two new aesbind wrappers in the module root `desk` (then `mod.rs` of the kernel's `desk` module): `shel_write` (121,
  `AES_CTRL_CODE(SHEL_WRITE, 3, 1, 2)`) and `shel_wdef` (127,
  `(SHEL_WDEF, 0, 1, 2)`) — `desk/gembind.c:907-968`. Both go through
  `svc #2`; in the run's AES log they appear in EmuTOS's order.
* `main::do_execcli` = `deskmain.c:750-770` line by line, including
  the `CONF_WITH_PCGEM` step (directory of the topmost window to
  `shel_wdef`, so that `sh_chdef`'s `CONSOLE_APP` branch starts EmuCON there).
* `menu::item_enabled`: `Item::ExecEmuCon => true`. The `_ => false` arm
  that kept it grey, and its comment, are gone.
* `shell_loop::sh_run_pending_console` — see the deviation below.

### The one named deviation

`do_execcli` returns `done = TRUE` and the event loop ends, as in
EmuTOS. **After that** NewTOS deviates: there the desktop process ends and
`sh_main` (`gemshlib.c:708-731`) starts the waiting program and then the
desktop afresh. NewTOS's desktop is a kernel call that cannot be
restarted — `desk::global::init` runs once, there is no `win_start()`
on re-entry, and the intermediate `wm_init()` would already have cleared the
window list on which the re-entered desktop would rely.
That is the same restart path that [DESK14](DESK14.md) §4
explicitly holds back as a **lead decision**.

So `desk::run` now runs a loop: `event_loop()` → the waiting run
**nested** through the loop code itself
(`shell_loop::sh_run_pending_console`) → redraw → `event_loop()`. The
function is one pass of `sh_main`'s body for the `CONSOLE_APP` case
(`sh_chdef`, `sh_chgrf`, `sh_ldapp`'s console branch, then `sh_chdef`/
`sh_chgrf` of the next pass) — **without** `wm_init()` and
`sh_draw(…, TRUE)` (`:717-719`), because both prepare the screen and the
AES window table for a desktop that is about to be rebuilt,
and would destroy exactly the state that the still-standing
desktop is about to draw (gap G2, already named so on the GEM start path).

### Check actually performed

`cargo run -p xtask -- test` **932 / 0 / 1** (base 932/0/1 — no host test
added; the whole path lives in the `no_std` aarch64 crate `kernel`,
which the host suite does not run). Both boards built fresh
(`cargo clean -p kernel -p tos-api --target aarch64-unknown-none-softfloat`
before **each**): **tos-api 64 / kernel 94** on rpi4 **and** qemu-virt.
Clippy **80 / 125** on both, delta 0, **zero hits** in
the kernel's `desk` module. Logs in `measurements/measurement-2026-09-23-desk06/build/`.

QEMU raspi4b, 640x480, `-display none`, QMP screendumps, injector in the
scratch copy (`measurements/measurement-2026-09-23-desk06/method/`), four runs, all without
`[EXC]`/`[PANIC]`, `fsck_msdos -n` clean on all three card images:

1. **probe** — the item is enabled, all others grey (object states
   in the serial excerpt: `state=0x8` everywhere, `0x0` on item 13).
2. **cli** — console full screen without mouse pointer; `ver` and `dir`
   typed in and answered (26 entries in `C:\`); `exit` brings the
   desktop back **pixel-identical** (0 pixels difference against the image
   before).
3. **wdef** — with an open window: `op 121` then `op 127` in the AES log,
   `pwd` in the console answers with the directory. The screen afterwards
   differs in exactly **two** points: (593,43) and (48,444), the
   two corner points of the window frame, green before, white after.
4. **redraw (control run, without console)** — the same frame, but over the
   **existing** `.NCP` start path (`main::launch_native` → the same
   `redraw::redraw_desktop`): **the same two points** flip. The
   difference belongs to the full-screen redraw versus `wind_open`'s
   frame drawing and is not this ticket's. It needs its own
   ticket.

**Open hardware acceptance:** Pi 4, HW checklist point **40**
(`docs/api/desktop/_hw-test-2026-09-17.md`) — the `shel_wdef` step with
a real subfolder, two runs in a row, `Ctrl-Z`, and the
1920x1080 look of the text screen.

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `398c45cc2` (its nested-console deviation above was removed by DESK43 U3
`7308e1c1f`: the desktop now ends and `sh_main` runs the console, as in EmuTOS) by the owner decision of 2026-12-21
in [LEGACY02](LEGACY02.md); bookkeeping only, no code change. Audit row DESK06 of
`docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN (read). Evidence:
`programs/desktop/src/main.rs:1647@do_execcli`; EmuCON via Ctrl-Z (`CLIITEM`'s shortcut) 12/12 byte-identical in
`measurements/measurement-2026-10-16-desk43-u10-test/RUNINFO.TXT` (item 6).
