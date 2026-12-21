# DESK05 — Options → Desktop configuration (`.INF` settings)

Status: DONE (2026-12-21) | Priority: P3 | Commit: 846ba999b | Receipt: DESK05-STATUS-DONE-2.MD

Migrated (owner batch 18, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by 09c940b2f (feat(desk): Desktop configuration, and the menu sh), named by body

Line 3 before the migration:
Status: **ERLEDIGT (2026-09-23)** · Prioritaet: **P3** · Typ: Funktionsluecke desk/

Dependencies: [DESK09](DESK09.md)

## Facts

`Item::DeskConfig` has no handler. EmuTOS: the item that gathers the
desktop settings (background pattern/colour, view mode, sorting)
in one dialog or edits `.INF` contents — determine the exact
location and scope from the source (`desk/deskmain.c`
`do_optnmenu`, the `desk_rsc.c` trees).

## Work

First read the source and fix the scope (what belongs here, what to
DESK02), then build.

## Working rule

[Common rules](README.md) apply.

---

## Completion

**Done 2026-09-23.** Receipt: [DESK05-STATUS-DONE.MD](DESK05-STATUS-DONE.MD).
Measurement: `measurements/measurement-2026-09-23-desk05/`.

Scope from the source: `inf_conf` (`deskinf.c:1096-1246`) behind
`CONF_WITH_DESKTOP_CONFIG` (default **1**, `include/config.h:1774-1776`),
`CONFITEM` in no `ILL_*` table, so always enabled. Built are the
shortcut editor together with the missing `deskmain.c` machinery
(`menu_shortcuts[]`, `shortcut_mapping[]`, `default_shortcuts[]`,
`copy_menu_items`, `install_shortcuts`/`recover_shortcuts`, table-driven
`lookup_ascii_shortcut`, reading and writing `#K`), the function-key
display and the save line. Left out, with the source location: *Default dir*
and *Parameter*, whose consumers live in `do_aopen` and `fun_win2win`
and which NewTOS does not have. Boundary with DESK02: none — `ADSETPRE` and
`ADDESKCF` share no field.

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `09c940b2f` (the two groups it left out, *Default dir* and *Parameter*, came back
with DESK18/DESK19 `cd6afabeb`) by the owner decision of 2026-12-21 in [LEGACY02](LEGACY02.md); bookkeeping only, no
code change. Audit row DESK05 of `docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN (read). Evidence:
`programs/desktop/src/inf.rs:4112@inf_conf`, every object of `ADDESKCF` per its doc comment; QEMU run
`measurements/measurement-2026-09-23-desk05/`.
