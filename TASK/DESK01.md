# DESK01 — Desk → About (Desktop info): version dialog

Status: DONE (2026-12-21) | Priority: P2 | Commit: 846ba999b | Receipt: DESK01-STATUS-DONE-2.MD

Migrated (owner batch 14, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by 0ffb333ae (feat(desk): drive map through GEMDOS, Desktop info), named by body

Line 3 before the migration:
Status: **ERLEDIGT (2026-09-24) — Pi-Sichtabnahme offen** · Prioritaet: **P2** · Typ: Funktionsluecke desk/

Dependencies: [DESK08](DESK08.md) (`form_center`/`form_dial`) — otherwise the dialog does not centre itself

## Facts

`desk::main::hndl_menu` (the kernel's former `desk` module, today `programs/desktop/src/main.rs`):
`Item::About` has no handler (`_ => {}`). EmuTOS shows the Desktop info dialog through `do_aboutdesk`
(`references/emutos/desk/deskmain.c`, tree `ADDINFO` in `desk/desk_rsc.c`)
with version, date and GPL notice.

## Work

Read the source (`do_aboutdesk`, the `ADDINFO` tree, the text lines), show the dialog through
our `form_do` chain (pattern: the existing desk/ dialogs in
`dlg.rs`/`inf.rs`), adapt the texts to NewTOS (name, version, date from the
build). Host test on the tree layout, screendump against the EmuTOS dialog
(Hatari Falcon: Desktop info cannot be reached by keyboard → injector
or comparison against `rscview`).

## Working rule

[Common rules](README.md) apply.

## Completion

**DONE (2026-09-24) — Pi visual acceptance open.** Receipt:
[DESK01-STATUS-DONE.MD](DESK01-STATUS-DONE.MD).

`kernel/src/desk/inf.rs::do_aboutdesk` builds the tree and runs it through
`inf_show`; `main::do_deskmenu` calls it for `Item::About`. The
`form_alert` is gone — an alert is not a dialog (its own AES tree, its own
`bb_save`, no reserved rectangle, no `WM_REDRAW` to the covered
windows). Tree shaped like `ADDINFO` (`desk_rsc.c:772-873`): centred box,
title line, one `label`/`value` block, free text lines, one
`DEFAULT|EXIT` button. Content is our own and comes from **one** source shared with the
boot screen — `initinfo::VERSION_STRING`, `INDEPENDENCE_NOTICE`,
`AUTHORSHIP_LINE`, `machine_name()`. Spec:
`docs/api/desktop/deskmain.md`, section "NewTOS implementation notes —
`do_deskmenu`'s About box (DESK01)".

**Check performed.** Build/clippy/host tests see
[DESK01-STATUS-DONE.MD](DESK01-STATUS-DONE.MD). QEMU raspi4b with the
scratch injector: the box measures **(128, 111, 384, 276)** on the image — exactly
`form_center`'s value (`(640-384)/2 = 128`, `19 + (480-19-276)/2 = 111`) —, and
after `OK` the screen is **byte-identical** to the one before opening (md5
`710d7f24cc078d43e9351725a205a16e` on both sides, pixdiff 0). Zero
`[EXC]`/`[PANIC]`. Evidence: `measurements/measurement-2026-09-24-desk01-desk02/`.

**No build date, and that is a finding.** `ADDINFO` carries `DECOPYRT` from
`COPYRIGHT_YEAR`; NewTOS has **no** build-date or build-year constant — the
`os_date` in the OSHEADER is an explicit 1980-01-01 placeholder with a gap
already recorded (lines 806-809 of `tos-api/src/bdos/process/loader.rs` at `0ffb333ae`),
and the `Boot time` line of the boot screen is the GEMDOS clock, not the build.
The line is missing rather than claiming something untrue about the build.

**Open hardware acceptance.** Pi 4, HW checklist point **37**, step 2 (the
1920x1080 look of the box).

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `0ffb333ae` by the owner decision of 2026-12-21 in [LEGACY02](LEGACY02.md);
bookkeeping only, no code change. Audit row DESK01 of `docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN
(read). Evidence: `programs/desktop/src/main.rs:1577@do_deskmenu` calls
`programs/desktop/src/inf.rs:2449@do_aboutdesk`; QEMU run `measurements/measurement-2026-09-24-desk01-desk02/`; the
owner's Pi session of 2026-12-21, step Q6 (`measurements/measurement-2026-12-21-pitest02-pi/RUNINFO.TXT`).
