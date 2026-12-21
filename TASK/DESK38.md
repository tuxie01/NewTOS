# DESK38 — `Show info` does not exist on a desktop icon

Status: DONE (2026-12-21) | Priority: P3 | Commit: 846ba999b | Receipt: DESK38-STATUS-DONE-2.MD

Migrated (owner batch 19, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by f7c61f863 (feat(desk): rebuild the Show-info dialogs as EmuTO), named by body

Line 3 before the migration:
Status: **ERLEDIGT** · Prioritaet: **P3** · Typ: Funktionsluecke — Nebenbefund DESK30

Dependencies: [DESK30](DESK30.md) (done)

## Facts

`main::do_info_rename` returns at once when `G.g_cwin == DESKWH` — on the
desktop surface there is therefore no *Show info*. Affected are
drive icons, trash, printer and, since DESK30, shortcuts too.

EmuTOS has `do_info` for this (`references/emutos/desk/desksupp.c:1300-1330`)
with its own boxes per icon type — a drive shows its usage, the
trash its own notice (`trash_alert`, `:1165-1172`).

The gap is older than DESK30; it only stands out more now, because there are
more icons one would like to apply it to.

## Work

Rebuild `do_info`, case by case after the source. Acceptance: *Show info* on
drive, trash, printer and a shortcut, one screendump each.

## Working rule

[Common rules](README.md) apply.

## Completion

`do_info` rebuilt, 2026-09-25, base `desk-rebuild` HEAD `00e7cc8dd` (old hash `12fddc1`); the
change lies **uncommitted** in the shared tree.

`main::do_info_rename` has become `main::do_showitem` + `main::do_info`:

* **`do_info(curr)`** — the switch on `i_find`'s `a_type`
  (`desksupp.c:1288-1354`) with all four branches: `AT_ISFOLD`/`AT_ISFILE`
  (window entry **and** shortcut, the latter through `file_exists(a_pappl)`,
  with `remove_locate_shortcut` for the orphan), `AT_ISDISK` → `inf_disk`,
  `AT_ISTRSH` → `trash_alert`, `AT_ISPRNT` → `printer_alert`.
* **`do_showitem`** — EmuTOS's `SHOWITEM` loop over the selection
  (`deskmain.c:674-689`), `fun_rebld_marked()` after it, and the case "nothing
  marked" → `inf_disk` of the topmost window.
* **`inf::inf_disk`** — the `ADDISKIN` box, new, together with `count_ffs`
  (`dir.rs`), `dos_space`/`dos_label` (`dosbind.rs`, `Dfree` and `Fsfirst`
  with `FA_VOL`) and `valid_drive` (`main.rs`, with `STNODRIV`).
* **`inf::inf_file_folder`** now returns EmuTOS's three answers
  (`InfFF`), because *Cancel* must end the loop and could not be told apart
  from "OK, nothing changed" before.

Named deviations, both **older** than DESK38 and not touched by it:
EmuTOS renames inside `inf_file_folder` itself, in a loop with
`STRENAME` *Retry* (`deskinf.c:551,629-634`), and writes a changed
write-protect attribute back (`:591-609`); for us the caller renames
once and the attribute line is display only.

Measurement: [`measurements/measurement-2026-09-25-desk-rest/`](../measurements/measurement-2026-09-25-desk-rest/)
§3 — drive, trash, printer, shortcut and window entry, one
screendump each, all with `cwin=0` except the window entry. Specification:
[`desksupp-redraw.md`](../docs/api/desktop/desksupp-redraw.md) and
[`deskinf.md`](../docs/api/desktop/deskinf.md). Hardware point **69** — there
`count_ffs` counts over four real partitions, and how long that takes is
the actual point.

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `aa76e41f3` (the migration line names `f7c61f863`, which is DESK42) by the owner
decision of 2026-12-21 in [LEGACY02](LEGACY02.md); bookkeeping only, no code change. Audit row DESK38 of
`docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN (read). Evidence:
`programs/desktop/src/main.rs:1968@do_showitem`, `programs/desktop/src/main.rs:2020@do_info` (all four `a_type`
arms), `programs/desktop/src/inf.rs:3050@inf_disk`; QEMU run `measurements/measurement-2026-09-25-desk-rest/`
section 3; the owner's Pi session of 2026-12-21, step Q8 (*File > Show info* box). The two named deviations above
(rename retry, attribute write-back) were closed later; DESK42's re-drive at `24af712a2` shows both
(`measurements/measurement-2026-12-17-desk39/RUNINFO.TXT`).
