# DESK39 — `inf_file_folder` does not rename by itself and does not count folders

Status: OBSOLETE (2026-12-17) | Priority: P3 | Reason: owner 2026-12-17: the work is in f7c61f863, whose message names DESK42, so accept cannot record it; tester PASS at main 24af712a2, measurements/measurement-2026-12-17-desk39/RUNINFO.TXT (b7410686c) | Target: DESK42

Migrated (owner batch 17, 2026-11-11, to IMPLEMENTED), evidence: commit f7c61f863 (feat(desk): rebuild the Show-info dialogs as EmuTOS's resource trees), VERIFIED: f7c61f863 (feat(desk): rebuild the Show-info dialogs as EmuTOS's resour) names the id by status-line-named, its message names the ticket-title identifier inf_file_folder, touches code (98 files), legacy line: ERLEDIGT 2026-09-25 (`f7c61f86`, ADFFINFO-Neubau: `STRENAME`-Retry-Schleife und

Line 3 before the migration:
Status: **ERLEDIGT 2026-09-25** (`f7c61f86`, ADFFINFO-Neubau: `STRENAME`-Retry-Schleife und `dos_chmod`-Rueckschreiben in `inf_file_folder`, `count_ffs` fuer Ordner — `programs/desktop/src/inf.rs`; nachgetragen 2026-10-22) · Prioritaet: **P3** · Typ: Funktionsluecken — Nebenbefunde DESK38

Dependencies: [DESK38](DESK38.md) (done)

## The places

1. **Renaming belongs in the function.** EmuTOS's `inf_file_folder` renames
   by itself in a `while(1)` loop, with a `STRENAME` *Retry* on failure
   (`references/emutos/desk/deskinf.c:551,629-634`). In NewTOS the **caller**
   renames once; if that fails, there is no second chance in the same box.
2. **The read-only attribute is not written back**
   (`deskinf.c:591-609`) — the line in the box is display only.
3. **For a folder the count is missing** (`count_ffs`/`inf_fifosz`,
   `deskinf.c:525-531`): the folder box shows neither the file count nor the
   folder count nor the size.

Points 1 and 2 are **older than DESK38** and were not touched there; they are
why `do_info` is not 1:1. Point 3 shows only with DESK38, because the box did
not exist before.

## Work

In order, each place with its source cite. 1 and 2 together (both in the same
loop), 3 separately — `count_ffs` exists since DESK38.

## Working rule

[Common rules](README.md) apply.

## Closed (owner, 2026-12-17)

The work is in `f7c61f863` (rebuild of the Show-info dialogs; its message names DESK42, not DESK39), so
`cargo xtask accept` refuses it. The tester re-drove all three points at `main` `24af712a2` on QEMU raspi4b with the
injector: PASS, `measurements/measurement-2026-12-17-desk39/RUNINFO.TXT` (`b7410686c`). Owner 2026-12-17, option (a):
OBSOLETE with target DESK42 instead of a tool change for one case.

## Status history

- 2026-12-17: set to OBSOLETE by `cargo xtask set-status` (was "Status: IMPLEMENTED (2026-11-11) | Priority: P3 | Commit: f7c61f863 | Missing: tester acceptance through cargo xtask accept")
