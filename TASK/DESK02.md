# DESK02 — Options → Set preferences: preferences dialog

Status: DONE (2026-12-21) | Priority: P2 | Commit: 846ba999b | Receipt: DESK02-STATUS-DONE-2.MD

Migrated (owner batch 14, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by 43e257776 (feat(desk): copy and overwrite confirmations, and ), named by body

Line 3 before the migration:
Status: **ERLEDIGT (2026-09-24) — Pi-Sichtabnahme offen** · Prioritaet: **P2** · Typ: Funktionsluecke desk/

Dependencies: [DESK08](DESK08.md), [DESK09](DESK09.md) (`cnx_put`/`cnx_get` store the values)

## Facts

`Item::SetPrefs` has no handler. EmuTOS: `do_optnmenu`/`PREFITEM` →
`inf_pref` (`references/emutos/desk/deskins.c`/`deskinf.c`, tree `ADSETPRE`):
double-click speed, confirmation for delete/copy/overwrite,
time format, date format, sorting. The values land in the `#E` record of the
`.INF` (`INF_E1_*`/`INF_E2_*`, `desk/deskapp.c:86-115`).

## Work

Rebuild the dialog, bind the values to the existing places
(`ev_dclick`/double-click rate, confirmation flags in `desk/`), persistence
through DESK09. Host test per field, screendump.

## Working rule

[Common rules](README.md) apply.

## Completion

**DONE (2026-09-24) — Pi visual acceptance open.** Receipt:
[DESK02-STATUS-DONE.MD](DESK02-STATUS-DONE.MD).

`kernel/src/desk/inf.rs::inf_pref` (1:1 to `deskinf.c:721-818`, together with
`inf_which`/`inf_gindex`/`inf_what`), called from `main::do_optnmenu` as
`if inf_pref() { desk_all(...) }`; `men_update` enables `Item::SetPrefs`
(EmuTOS lists `PREFITEM` in no `ILL_*` table). Spec:
`docs/api/desktop/deskinf.md`, section "NewTOS implementation notes —
`inf_pref` and the date/time formatters (DESK02)".

**Four fields, in EmuTOS's order, each under its own `G_IBOX`:**
delete confirmation (Yes/No), double-click rate (1-5), time format (12H/24H),
date format (MDY/DMY). The `G_IBOX` is load-bearing, not decoration — the AES
deselects siblings through the **parent node**; two groups under one
parent would be one group for it. New host test
`tos-api/tests/aes_desk_prefs_radio.rs`, 3 cases; the third shows the
counter-example.

**Three fields of `ADSETPRE` are missing, with a reason** (no dead control):

* *Confirm copies* — EmuTOS's switch turns on the copy dialog in `d_doop`
  (`deskdir.c:939`); NewTOS's copy engine has none.
* *Confirm overwrites* — the same one level deeper (`deskdir.c:325`);
  NewTOS always overwrites (`Fcreate` truncates).
* *Default* for both formats — that means the `_IDT` cookie, which EmuTOS reads with
  `Supexec(get_idt_cookie)` (`desksupp.c:219`). XBIOS `Supexec` (0x26)
  does not exist, and since DESK10 the desktop may reach kernel state only through the
  trap.

The `Idt` values are still read and written back unchanged;
they are **resolved** in one place (`model::TimeFmt::rendered` /
`DateFmt::rendered`), so that dialog and text view cannot drift
apart.

**Binding.** Delete confirmation → `dir::confirm_deletes()` before `fun_del` and
before the window→trash drop (the desktop icon→trash drop
stays **unfiltered**, as EmuTOS's `wants_to_delete_files`). Rate → the AES
through the new `evnt_dclick` binding (opcode 26). Formats →
`inf::fmt_date`/`fmt_time`, moved there from `win.rs`, where EmuTOS has them,
and read by the text view **and** Show info. Persistence through `CSave`
(`cs_confdel`/`cs_dblclick`/`cs_timefmt`/`cs_datefmt`) and
`cnx_put`/`cnx_get_prefs` into the `#E` line.

**Check performed.** Build/clippy/host tests see
[DESK02-STATUS-DONE.MD](DESK02-STATUS-DONE.MD). QEMU raspi4b: the dialog measures
**(129, 143, 382, 212)** = `form_center`'s value; `Date format → DMY` + `OK`
leaves the screen byte-identical to the one before opening; `Save desktop` writes
`#E 1A 86 00 00 60` (`0x86` = `BLITTER|DAYMONTH|24HCLOCK`, both `IDT` bits
cleared); after a **cold boot** from this image `DMY` is preselected
again, and the text view prints `23-09-26` instead of `09-23-26` — so the
setting reaches `format_fnode`, not only the dialog. `fsck_msdos`
without complaint, zero `[EXC]`/`[PANIC]`. Evidence:
`measurements/measurement-2026-09-24-desk01-desk02/`.

**Open hardware acceptance.** Pi 4, HW checklist point **37**, steps 3-7 —
the double-click rate and the delete confirmation need a real mouse and
keyboard, the 1920x1080 look the real screen.

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `0ffb333ae` (the four groups; the three missing groups came with DESK13 `43e257776`)
by the owner decision of 2026-12-21 in [LEGACY02](LEGACY02.md); bookkeeping only, no code change. Audit row DESK02 of
`docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN (read + host test). Evidence:
`programs/desktop/src/inf.rs:3510@inf_pref`; host test `aes_desk_prefs_radio` 3/0 in the audit run
(`measurements/measurement-2026-12-21-legacy02-a/RUNINFO.TXT`); QEMU run
`measurements/measurement-2026-09-24-desk01-desk02/`; the owner's Pi session of 2026-12-21, step Q9.
