# DESK42 — The `Show info` box does not resemble EmuTOS's

Status: DONE (2026-12-21) | Priority: P3 | Commit: 846ba999b | Receipt: DESK42-STATUS-DONE-2.MD

Migrated (owner batch 16, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by f7c61f863 (feat(desk): rebuild the Show-info dialogs as EmuTO), named by body

Line 3 before the migration:
Status: **IMPLEMENTIERT — HW-Abnahme offen** (2026-09-25) · Prioritaet: **P3** · Typ: Konformitaet — Pi-Runde 2026-09-25

Dependencies: [DESK38](DESK38.md) (done)

## Facts

DESK38 built `Show info` — it **works** (checked on the Pi:
drive, trash, printer, shortcut). The user: *"works,
but the window has nothing at all in common with EmuTOS's."*

So this is not about behaviour but about the **tree**: EmuTOS's boxes
are resource trees with a fixed layout — `ADDISKIN` (drive),
`ADFILEIN` (file/folder) and the others in `references/emutos/desk/desk_rsc.c`.
DESK38 rebuilt them functionally, not in their form.

## Work

Read the affected trees from `desk_rsc.c` and rebuild them object by object
— the same order, the same object numbers, the same
labels, as DESK03 did for `ADINSDSK` and DESK05 for `ADDESKCF`.
The 3D roles after the table in `inf.rs` (DESK01b); a
3D object grows by 2 px per side before drawing, so take EmuTOS's own
dimensions instead of squeezing.

Acceptance: screendump per box against the corresponding tree. Where a
deviation remains (for instance because a line has no content for us), it is
named instead of left silently.

## Working rule

[Common rules](README.md) apply.

## Completion (2026-09-25)

`ADDISKIN` (`desk_rsc.c:709-768`, 10 objects, 304x200) and `ADFFINFO`
(`:622-703`, 14 objects, 320x256) are rebuilt object by object —
same order, object numbers, labels, dimensions. `inf_file_folder`
carries EmuTOS's signature again (`ppath, pf -> 0/1/-1`), `InfFF` is gone.

**Scope minimally beyond "only the tree", with a reason:** the tree
*contains* `FFSKIP` and the attribute radio pair. Leaving them inert would be
stubs (rule 2), so they are wired. That closes DESK38's
two named deviations: the attribute write-back (`dos_chmod`,
`deskinf.c:585-605`) and the `STRENAME` retry loop (`:551-635`, now
**inside** `inf_file_folder` as in the source).

Nine QEMU runs, 0 `[EXC]`/`[PANIC]`, `fsck_msdos -n` clean on all ten
images; both trees printed object by object at run time
(`measurements/measurement-2026-09-25-desk42/serial/dlg-dumps.txt`) and held against `desk_rsc.c`. Baselines
unchanged: 944/0/1, 64/94 both boards, 80/125 both feature sets.

**What only the real Pi shows:** a mouse click on a radio button, a real
Backspace in the name field, `count_ffs` over the four real partitions
(checklist point 69) — there the **duration** of the run is the actual point.

**Split off as a ticket of its own:** [FS06](FS06.md) — `Frename` to an
empty name returns `E_OK` and creates an empty 8.3 entry.

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `f7c61f863` by the owner decision of 2026-12-21 in [LEGACY02](LEGACY02.md);
bookkeeping only, no code change. Audit row DESK42 of `docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN
(read). Evidence: `programs/desktop/src/inf.rs:3193@inf_file_folder` (`ADFFINFO`),
`programs/desktop/src/inf.rs:3050@inf_disk` (`ADDISKIN`); re-driven at main `24af712a2`:
`measurements/measurement-2026-12-17-desk39/RUNINFO.TXT` (file and folder box, rename retry, attribute write-back,
folder counts: PASS).
