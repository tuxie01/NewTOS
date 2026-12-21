# DESK32 — Three drop-down menus are one character cell too wide

Status: DONE (2026-12-21) | Priority: P4 | Commit: 846ba999b | Receipt: DESK32-STATUS-DONE-2.MD

Migrated (owner batch 19, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by aa76e41f3 (feat(desk): the last four of the desktop series), named by body

Line 3 before the migration:
Status: **ERLEDIGT** · Prioritaet: **P4** · Typ: Kosmetik — Nebenbefund DESK21

Dependencies: [DESK21](DESK21.md) (done)

## Facts

Desk measures 22 cells instead of 21, File 23 instead of 22. Options (30) and View (23,
since DESK21) are right.

Cause: the labels in `MENUS` of `desk::menu` (the kernel's former `desk` module) carry one
fill character more than the longest text, and `adjust_menu`'s `maxlen` counts
it. EmuTOS measures the string padded by `copy_menu_items`
(`references/emutos/desk/deskmain.c:1781`, `:1608-1620`).

## Work

Take the padding out of the `MENUS` strings and let it arise during the build as
EmuTOS does; screendump of all four drop-down menus before/after with
the measured cell width.

## Working rule

[Common rules](README.md) apply.

## Completion

Re-measured and fixed, 2026-09-25, base `desk-rebuild` HEAD `00e7cc8dd` (old hash `12fddc1`); the
change lies **uncommitted** in the shared tree.

**The measurement confirms the ticket, in both directions.** Two kernels that
differ in `desk::menu` alone, the same action list,
`[probe] box N abs (x,y) WxH` (8 px per character cell):

| Box | before | after | EmuTOS |
|---|---|---|---|
| Desk | 176 px = 22 | 168 px = **21** | 21 |
| File | 184 px = 23 | 176 px = **22** | 22 |
| View | 184 px = 23 | 184 px = 23 | 23 |
| Options | 240 px = 30 | 240 px = 30 | 30 |

EmuTOS's numbers come from the source, not from an image: longest
non-separator string + `1 + SHORTCUT_SIZE` (`copy_menu_items`,
`deskmain.c:1776-1781`), minus NUL, plus `adjust_menu`'s `m++` (`:1620`) —
17+3+1, 18+3+1, 19+3+1, 26+3+1. The start value `MIN_DESKMENU_WIDTH - 1` (19)
of the Desk box does not bind.

The padding is out of the `MENUS` strings (`build_menu` pads
the RAM copy, as `copy_menu_items` does, and always has); the separators
are back on the resource form `"-"`, which `build_menu` overwrites
anyway; and `adjust_menu` now measures **everything except separators** instead of
only the action entries — `copy_menu_items`' own rule, which includes the six
accessory placeholders `"1"`…`"6"`. The placeholders therefore also stand
on their resource text; they are visible only when no accessory is
registered, and then `menu_fixup` does not link them anyway.

Measurement: [`measurements/measurement-2026-09-25-desk-rest/`](../measurements/measurement-2026-09-25-desk-rest/)
§2, with all four drop-down menus before and after. Specification:
[`docs/api/desktop/deskmain.md`](../docs/api/desktop/deskmain.md).
Hardware point **72** (1920×1080).

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `aa76e41f3` by the owner decision of 2026-12-21 in [LEGACY02](LEGACY02.md);
bookkeeping only, no code change. Audit row DESK32 of `docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN
(read). Evidence: `programs/desktop/src/menu.rs:525@adjust_menu` measures unpadded labels + `SHORTCUT_SIZE` + 1,
separators excluded; QEMU run `measurements/measurement-2026-09-25-desk-rest/` section 2 (21/22/23/30 cells).
