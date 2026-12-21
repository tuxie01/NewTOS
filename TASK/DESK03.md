# DESK03 — Options → Install icon / Remove icon

Status: DONE (2026-12-21) | Priority: P3 | Commit: 846ba999b | Receipt: DESK03-STATUS-DONE-2.MD

Migrated (owner batch 15, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by 7dd743e1f (feat(desk): Read .INF file asks, checks and report), named by body

Line 3 before the migration:
Status: **ERLEDIGT (2026-09-24) — Pi-Sichtabnahme offen** · Prioritaet: **P3** · Typ: Funktionsluecke desk/

Dependencies: [DESK08](DESK08.md), [DESK09](DESK09.md)

## Facts

`Item::InstallIcon` and `Item::RemoveIcon` have no handler. EmuTOS:
`ins_devices`/`ins_icon` (`references/emutos/desk/deskins.c`, trees
`ADINSDSK`/`ADINSAPP`): install an icon on the desktop (drive,
folder, trash, printer), choose type and label; removing
deletes the `#M`/`#T` entry. Persistence in the `.INF`.

## Work

Both dialogs, binding to our desktop icon table
(`desk::global`, `desk::icon` of the kernel's former `desk` module), persistence through DESK09.

## Working rule

[Common rules](README.md) apply.

## Completion

**DONE (2026-09-24) — Pi visual acceptance open.** Receipt:
[DESK03-STATUS-DONE.MD](DESK03-STATUS-DONE.MD).

Both handlers sit in `desk::main::do_optnmenu` (`IICNITEM`/`RICNITEM`,
`deskmain.c:862-881`); the engine is the new module
`desk::ins` (today [`programs/desktop/src/ins.rs`](../programs/desktop/src/ins.rs); `deskins.c`:
`grid_free`, `ins_posdisk`, `install_desktop_icon` with the `ADINSDSK` tree,
`ins_icon`, `rmv_icon`). The precondition for this was structural and is
delivered with it: the desktop icon table is now **state** (`G.g_ahead`,
`global::Anode`), from which `app_blddesk` builds, instead of being derived on every call from
`dos_sdrv(dos_gdrv())`. Persistence through DESK09
(`#M`/`#T`/`#O`, now with the real image number). `men_update` disables
*Remove desktop icon* while no desktop icon is selected
(`deskmain.c:540-542`) — a grey menu item is EmuTOS's whole answer
to it; there is no alert.

**Checked:** `measurements/measurement-2026-09-24-desk03-desk04/` (QEMU raspi4b, 640x480,
IKBD injector): menu state in both selection cases, removal (icon gone,
without residue), the dialog with its stepper and type choice, `Save desktop` +
cold boot in both directions, `fsck_msdos` clean, zero `[EXC]`/`[PANIC]`.
`desk::ins::selftest()` 14/14. Host suite 932/0/1, both boards
tos-api 64 / kernel 94, clippy 80/125, delta 0.

**Open:** Pi 4, HW checklist point **38** — four drives, the
keyboard input (drive letter, label), dragging and the
1920x1080 look of the box.

**Not included, reported:** window icons (`ADINSWIN`,
`CONF_WITH_WINDOW_ICONS`) and desktop shortcuts
(`CONF_WITH_DESKTOP_SHORTCUTS`) — both attach an `ANODE` to a
file name, and NewTOS's `win_bldview` takes the icon from the extension.

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `5516ca781` (the migration line names `7dd743e1f`, which is DESK14) by the owner
decision of 2026-12-21 in [LEGACY02](LEGACY02.md); bookkeeping only, no code change. Audit row DESK03 of
`docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN (read). Evidence:
`programs/desktop/src/ins.rs:874@ins_icon`, `programs/desktop/src/ins.rs:961@rmv_icon`; QEMU run
`measurements/measurement-2026-09-24-desk03-desk04/`; `ins::selftest` in the `selftest-desk` runs (13 PASS; the
standing FAIL of its check (1) is finding LEGACY02A-001, ticket [LEGACY03](LEGACY03.md)).
