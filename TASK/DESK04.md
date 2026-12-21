# DESK04 — Options → Install devices: create drive icons

Status: DONE (2026-12-21) | Priority: P3 | Commit: 846ba999b | Receipt: DESK04-STATUS-DONE-2.MD

Migrated (owner batch 15, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by 7dd743e1f (feat(desk): Read .INF file asks, checks and report), named by body

Line 3 before the migration:
Status: **ERLEDIGT (2026-09-24) — Pi-Sichtabnahme offen** · Prioritaet: **P3** · Typ: Funktionsluecke desk/

Dependencies: [DESK03](DESK03.md)

## Facts

`Item::InstallDevices` has no handler. EmuTOS creates an icon for every existing
drive of the drive map (`ins_devices`,
`references/emutos/desk/deskins.c`; `#M` lines as in
`desk/deskapp.c:715-730`); existing ones stay. In our desktop the icons
today come only from the `.INF` or the default.

## Work

Handler after `ins_devices`; drive map through our BIOS
(`Drvmap`/`bios::drive`), icons into the desktop table, persistence.

## Working rule

[Common rules](README.md) apply.

## Completion

**DONE (2026-09-24) — Pi visual acceptance open.** Receipt:
[DESK04-STATUS-DONE.MD](DESK04-STATUS-DONE.MD).

`desk::ins::ins_devices` (`deskins.c:290-333`) with `install_drive`/
`remove_drive`, called from `do_optnmenu`'s `IDSKITEM` case
(`deskmain.c:847-852`). The drive map comes as
`dos_sdrv(dos_gdrv())` through the GEMDOS trap (DESK10/DESK11). Existing
icons stay untouched — position, label and image —, missing ones
are added at the first free grid place (`ins_posdisk`), and icons
of drives that no longer exist disappear.

Before, the item **by design** could not do anything: `app_blddesk` derived
the icons from the drive map on every call, so every existing
drive always had an icon. That the icon table is now state
(`G.g_ahead`) belongs to DESK03 and is described there.

**Checked:** `measurements/measurement-2026-09-24-desk03-desk04/` — after `Remove desktop
icon`, `Install devices` brings the icon back, and the image afterwards is
**pixel-identical** to the starting image (pixdiff 0). `desk::ins::selftest()` covers
the cases QEMU cannot set up: several missing drives in
one go, a vanished drive, `IG_HARD` versus `IG_FLOPPY`, and that
trash and printer are not touched.

**Open:** Pi 4, HW checklist point **38**, steps 0/3/8 — the **four**
drives of the card.

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `5516ca781` (the migration line names `7dd743e1f`, which is DESK14) by the owner
decision of 2026-12-21 in [LEGACY02](LEGACY02.md); bookkeeping only, no code change. Audit row DESK04 of
`docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN (read). Evidence:
`programs/desktop/src/ins.rs:203@ins_devices` reads the map as `dos_sdrv(dos_gdrv())`; QEMU run
`measurements/measurement-2026-09-24-desk03-desk04/` (icon back, pixdiff 0).
