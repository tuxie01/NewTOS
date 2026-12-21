# DESK21 — `Set background` sits in the wrong menu

Status: DONE (2026-12-21) | Priority: P4 | Commit: 846ba999b | Receipt: DESK21-STATUS-DONE-2.MD

Migrated (owner batch 19, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by 561b99326 (feat(desk): the removable-media icon, the ntrash r), named by body

Line 3 before the migration:
Status: **ERLEDIGT** (2026-09-23) · Prioritaet: **P4** · Typ: Konformitaet — Nebenbefund DESK05

Dependencies: —

## Facts

In EmuTOS `BACKGRND` is object **46** and thus the **last** item of the
**View** menu, behind `SEP_VW2` (45); the Options menu begins only at
`IICNITEM` (48) — `references/emutos/desk/desk_rsc.h:35-48`.

NewTOS shows `Set background...` as the **first** item of *Options*
(`desk::menu` of the kernel's former `desk` module, visible in
`measurements/measurement-2026-09-23-desk05/screendumps/conf-C-options.png`).

Concerns only the placement in the menu, not the shortcut assignment (that is
semantic in `shortcut_mapping`, not by position).

## Work

Move the item to the end of the View menu, separator before it as in the
tree; adjust `shortcut_mapping` and `men_update` accordingly. Screendump
of both menus before/after.

## Working rule

[Common rules](README.md) apply.

## Completion

**Done on 2026-09-23**, branch `desk-rebuild`, base HEAD `468dc45cb` (old hash `a8d4b42`),
changes **uncommitted** in the tree. Receipt:
[DESK21-STATUS-DONE.MD](DESK21-STATUS-DONE.MD).

The item now sits with its separator at the end of the View menu. Shown
on the tree itself: object 34 is the View box with `ob_head` 35 and `ob_tail`
**46** (`desk_rsc.c:446`), `SEP_VW2` (45) is the separator before it
(`:473-478`), the Options box is object 47 and starts at `IICNITEM` (48)
— `desk_rsc.h:35-48`.

Only what had to move was adjusted:

* **`shortcut_mapping` not** — it is semantic, not by position, and
  has always carried `BACKGRND` as the last *View* slot
  (`deskmain.c:211-217`). Exactly the DESK05 point.
* **`men_update` not** — EmuTOS names `BACKGRND` in no `ILL_*` table
  and in no `menu_ienable` call; the item is enabled regardless of the
  selection, before as after.
* **The dispatch, yes** — `hndl_menu` branches by title, and EmuTOS
  handles `BACKGRND` in `do_viewmenu` (`:823-828`). The arm has moved there from
  `do_optnmenu`.
* **The box width too, and rightly so** — `copy_menu_items` pads to
  `max_strlen + 1 + SHORTCUT_SIZE` (`:1781`), `adjust_menu` takes the
  padded length plus one (`:1608-1620`). With `"  Set background..."`
  (19) in it that makes 23 character cells; before it was 20. The run measures
  exactly that: `box 2 abs (112,19) 160x160` before, `184x192` after.

**One named deviation, in the predicate, not in the placement.** EmuTOS's
arm reads `if (inf_backgrounds()) rc = BACKGROUND_HAS_CHANGED;`, and
`inf_backgrounds` returns TRUE only if the **window**
background has changed (`deskinf.c:910-916`); a change of the
*desktop* background it applies itself, redraws with
`do_wredraw(DESKWH, &G.g_desk)` and returns FALSE (`:900-908`).
NewTOS's replacement box offers only the desktop half — the `#Q`
window bucket is passed through the file but has no consumer
—, and its `true` means exactly this change, which `inf::set_background`
has already redrawn the same way. The EmuTOS-equal `rc` is
therefore `0` for every exit of this box; `BACKGROUND_HAS_CHANGED` has
no NewTOS counterpart to set, and a `desk_all` here would redraw every
window for a change that concerns none. The
window-background half of `ADBKGND` stays the gap it was.

Evidence: [`measurements/measurement-2026-09-23-desk16-desk17-desk21/`](../measurements/measurement-2026-09-23-desk16-desk17-desk21/),
both drop-down menus before and after.

Specification updated: `docs/api/desktop/deskmain.md` (new section).
Hardware point **47** in `docs/api/desktop/_hw-test-2026-09-17.md`.

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `561b99326` by the owner decision of 2026-12-21 in [LEGACY02](LEGACY02.md);
bookkeeping only, no code change. Audit row DESK21 of `docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN
(read). Evidence: `programs/desktop/src/menu.rs:396@SetBackground` is the last View entry after a separator; the
predicate gap named above (the window half of `ADBKGND`) is closed since:
`programs/desktop/src/inf.rs:3786@inf_backgrounds` carries the window selection.
