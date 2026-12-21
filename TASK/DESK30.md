# DESK30 — Desktop shortcuts (`CONF_WITH_DESKTOP_SHORTCUTS`)

Status: DONE (2026-12-21) | Priority: P2 | Commit: 846ba999b | Receipt: DESK30-STATUS-DONE-2.MD

Migrated (owner batch 15, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by 0364966cd (feat(desk): window icons - a file's icon can come ), named by body

Line 3 before the migration:
Status: **ERLEDIGT** · Prioritaet: **P2** · Typ: Funktionsluecke — gemeldet in DESK15

Dependencies: [DESK15](DESK15.md) (done)

## Facts

DESK15 built the window icons (`CONF_WITH_WINDOW_ICONS`), that is the
reader `win_icalc` and the `ADINSWIN` box. The **second** half of the same
report is open: `CONF_WITH_DESKTOP_SHORTCUTS` — a file or a folder
as an icon **on the desktop**.

It is not the same level. A window icon is an `#I`/`#N`/`#D` node
of the association list (`desk::inf`'s session model), a shortcut is an
`#X`/`#V` node of the **desktop** list `DeskState::g_ahead`, and that has to
this day no `AT_ISFILE`/`AT_ISFOLD` (`global::Anode` carries neither `a_pdata`
nor `a_pargs`, see its doc comment).

`CONF_WITH_DESKTOP_SHORTCUTS` is **1** in the Falcon030/TOS4 profile (`make 512`)
(`references/emutos/include/config.h:1782-1784`; the `0` at `:325-327` stands
inside `#ifdef TARGET_192`), so a real gap.

## Confirmed on the Pi (2026-09-24)

During the hardware run the user tried to **put QED on the desktop as a
shortcut** — dragging works, but dropping it on the
desktop surface ends with an error message. That is exactly this gap
and no additional defect: our desktop list knows only
drive/trash/printer, an `AT_ISFILE` node does not exist, so
the refusal is consistent.

**Therefore raised from P3 to P2:** putting a program on the desktop
is the first thing anyone tries in a demonstration.

## Work

Sources: `references/emutos/desk/deskins.c` — `ins_shortcut` (`:1341-…`),
`is_installed` (`:71-116`), the `AT_ISFILE`/`AT_ISFOLD` branches of
`install_desktop_icon` (`:781-978`), `ins_app`'s shortcut branch
(`:619-720`); `references/emutos/desk/deskapp.c` — `app_parse`/`app_save` for
`#X`/`#V` (`:333-344`, `:1223-1244`) and the swap of
`a_pappl`/`a_pdata` below `inf_rev_level 2` (`:404-415`);
`references/emutos/desk/deskfun.c` — `fun_win2win`'s drop-on-program.

Order as in DESK15: first the data level (`Anode` gets
`a_type = File/Folder`, `a_pdata`, an `a_flags` substitute), then `app_blddesk` and
`app_afind_by_id`'s consumers (double-click opens the file, dropping on it
starts it), then `ins_shortcut` and the dialog branches.

Side finding from DESK18 that hangs on this: EmuTOS distinguishes the two
positions of *Default dir* only through shortcuts and `fun_win2win`'s
drop-on-program — only this half makes the switch visible.

## Working rule

[Common rules](README.md) apply.

## Completion

Built, in the order the ticket set.

**Data level.** `global::Anode` got `a_dicon`, `a_flags` and `a_pdata`
(`desk::global` of the kernel's former `desk` module; today [global.rs](../programs/desktop/src/global.rs)). `AF_ISDESK` stays
implicit — every node of `G.g_ahead` *is* a desktop node, that is
exactly the `AF_ISDESK` half of EmuTOS's single list —; of the other
`AF_*` the desktop node carries only `AF_ISEXEC`: `do_aopen` replaces the
`ANODE` of a shortcut with the association list's before any flag read
(`desksupp.c:857-871`), so nobody would have read the other flags.
For a shortcut `a_pappl` is the **full path** and
`a_pdata` the bare name — the arrangement from `inf_rev_level 2` on.

**`app_blddesk` and the `.INF` level.** The label for
`AT_ISFILE`/`AT_ISFOLD` comes from `a_pdata` (`deskapp.c:1392-1396`), the image from
`(a_dicon < 0) || (a_type == AT_ISFILE && (a_flags & AF_ISEXEC))`
(`:1374-1378`). Reading and writing `#X`/`#V` (`desk::inf`; today [inf.rs](../programs/desktop/src/inf.rs)),
including the swap below `inf_rev_level 2` (`:404-415`) — for that,
`#R` is now really read instead of discarded — and including
`AF_ISEXEC` from the extension (`:422-426`) through `ins::is_executable`, whose set is
EmuTOS's five plus the native `.NAP`/`.NCP`/`.NTP` family (ADR-018).

**`ins_shortcut`** (`desk::ins`; today [ins.rs](../programs/desktop/src/ins.rs); `deskins.c:1341-1406`),
called from `dir::fun_drag`'s drop-on-the-surface (`deskfun.c:1312-1319`),
where the `#else` branch `STNODRA1` stood until now. For this `fun_drag` takes the
drop point that `act_bdown` returns (`*in_mx = dulx - offx`,
`deskact.c:683-684`).

**Consumers.** Double-click: `main::open_item`'s desktop arm (`do_open`,
`desksupp.c:1219-1259`) — a file is routed by its extension like its
twin in the window, a folder **always** gets a new window
(`do_fopen`'s `WN_DESKTOP` arm, `:1112-1126`). Dragging **from** a
shortcut: `dir::desktop_selected_sources`, `fun_file2any`'s
`an_src` switch (`deskfun.c:1149-1160`). Dropping **onto** a shortcut:
the two new arms of `fun_file2desk` (`:1021-1040`). Deleting through the
menu: `fun_del`'s switch (`:1393-1405`). `move_drvicon` and `rmv_icon`
were already type-independent.

**Orphans.** `remove_locate_shortcut` (`desksupp.c:376-412`) is built in
`desk::dir` (today [dir.rs](../programs/desktop/src/dir.rs)): the `STRMVLOC` box
(Remove | Locate | Cancel), *Locate* with `fsel_exinput` from the root of the
boot drive and the re-pointing of `a_pappl`. It is called where
EmuTOS calls it: before the start (`file_exists`, `:861-868`), before the
folder window (`set_default_path == EPTHNF`, `:1119-1123`) and when dragging
a shortcut with no file behind it (`:1183-1188`).

**One merged place, named.** `ins_shortcut` takes the
icon numbers from the `ANODE` that `i_find` returns and **overwrites** them
with a second search, `app_afind_by_name(…, AF_ISDESK, …)` (`:1394-1400`).
The two differ only in the ignore mask — `i_find` additionally skips
`AF_WINDOW` (`desksupp.c:1755`) —, and our
`app_afind_by_name` skips only desktop nodes, so it already is the
variant of the second call. The first search thus yields the node that
the overwrite would have chosen; it searches once.

**Measured** (`measurements/measurement-2026-09-24-desk37-desk36-desk30/`, QEMU raspi4b
640x480):

* `d30-after-D-shortcut.png` — `QED.NAP` dragged from the `C:\` window onto the
  surface gives an icon labelled `QED.NAP` with the
  program image. `d30-before-D-shortcut.png` is the finding from the Pi run:
  "Can't drop items here."
* `d30-after-E-saved.png` and the written card: *Options → Save
  desktop* puts `#X 02 09 06 FF   C:\QED.NAP@ QED.NAP@` into `NEWDESK.INF`.
* `d30b-A-coldstart.png` — the same card cold-booted: the shortcut is
  back, in the same grid cell, with the same label and the same
  image.
* `d30c-D-qed.png` — double-click on the restored shortcut
  starts QED.
* `d30d-D-opened.png` — the folder case: `SUB` onto the surface
  (`d30d-C-shortcut.png`), double-click, a **new** window `C:\SUB\` with
  its three entries.

## Left open, with a reason

* **The orphan case is only built, not driven.** It needs the
  target file moved between two sessions; in the injector that would be
  a long click sequence with no added value over the hardware. It stands as
  point 63.5 in
  [_hw-test-2026-09-17.md](../docs/api/desktop/_hw-test-2026-09-17.md).
* ***Show info* on a desktop icon** does not exist in NewTOS
  at all: `main::do_info_rename` returns at once for `G.g_cwin == DESKWH`.
  `do_info`'s shortcut arm would therefore have nothing to hang on. The
  gap is older than DESK30 and affects drives, trash and printer
  alike — a task of its own.

Spec: [docs/api/desktop/deskins.md](../docs/api/desktop/deskins.md), section
"`ins_shortcut` — desktop shortcuts", and
[deskapp.md](../docs/api/desktop/deskapp.md). Hardware cross-check: point 63.

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `081ef4be5` (the migration line names `0364966cd`, which is DESK15) by the owner
decision of 2026-12-21 in [LEGACY02](LEGACY02.md); bookkeeping only, no code change. Audit row DESK30 of
`docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN (read). Evidence:
`programs/desktop/src/ins.rs:1000@ins_shortcut`, `programs/desktop/src/dir.rs:1914@remove_locate_shortcut`; QEMU run
`measurements/measurement-2026-09-24-desk37-desk36-desk30/` (drop, `#X` saved, cold boot, launch, folder). The orphan
case (Remove/Locate) is built, never driven; it stays on the real-Pi list (point 63.5). The *Show info* gap named
above was closed by DESK38.
