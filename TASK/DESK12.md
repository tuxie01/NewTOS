# DESK12 — Build date: there is no constant, the About box cannot show it

Status: DONE (2026-12-21) | Priority: P3 | Commit: 846ba999b | Receipt: DESK12-STATUS-DONE-2.MD

Migrated (owner batch 18, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by 8a32d0302 (feat(tos-api): stamp the build, and give the OS he), named by body

Line 3 before the migration:
Status: **ERLEDIGT (2026-09-23)** · Prioritaet: **P3** · Typ: Werkzeugkette — Nebenbefund DESK01

Dependencies: [DESK01](DESK01.md) (done)

## Facts

The About box (`desk::inf::do_aboutdesk` of the kernel's former `desk` module) shows name,
version, machine and the independence notice, **no build date** — there is
no constant for it in the whole tree. `os_date` is an explicit
1980-01-01 placeholder (lines 806-809 of `tos-api/src/bdos/process/loader.rs` at `0ffb333ae`), the
`Boot time` line of the boot screen is the GEMDOS clock. Printing one of them as
build date would be untrue.

EmuTOS has the date in the BIOS `version[]` (`deskmain.c:1881` points `DEVERSN`
at it).

## Work

Generate a build constant (`kernel/build.rs`, e.g. date + short
git hash), with reproducibility in mind (honour `SOURCE_DATE_EPOCH`);
`initinfo.rs` and the About box read it from the same
source as version and notice. Then the line in the box and, if needed, in the
boot screen.

## Working rule

[Common rules](README.md) apply.

## Completion

**DONE (2026-09-23).** Receipt: [DESK12-STATUS-DONE.MD](DESK12-STATUS-DONE.MD),
measurement: `measurements/measurement-2026-09-23-desk12/`.

**The source corrected the order.** The ticket assumed the
About box should show the build date. EmuTOS shows **none** there:
`ADDINFO` carries `DECOPYRT`, and that is a *year* (`COPYRIGHT_YEAR`,
`deskmain.c:1892`). In EmuTOS the build date goes **only into the
OS header** — `tools/mkheader.awk` generates `obj/header.h` with `OS_DATE`
(BCD `MMDDYYYY`, `0x08292026`) and `OS_DOSDATE` (GEMDOS-packed, `23837`);
the boot screen prints only `EmuTOS Version %s` (`bios/initinfo.c:321`).

So the actual gap was not the box but `os_date`/
`os_dosdate`: both stood as 1980-01-01 placeholders in
`tos-api/src/bdos/process/loader.rs` and are part of the OSHEADER that
programs read.

**Built:**

* `tos-api/build.rs` (new) — NewTOS's counterpart to `mkheader.awk`. Emits
  `NEWTOS_BUILD_DATE` (ISO) and `NEWTOS_BUILD_REV` (short commit).
  `SOURCE_DATE_EPOCH` beats the wall clock, so that a reproducible build
  stays reproducible; without it, it is the run of the script, which a new
  commit forces through `.git/HEAD`. Date arithmetic: Hinnant's
  `civil_from_days`, without a third-party crate.
* `tos-api/src/build.rs` (new) — packs `OS_DATE` and `OS_DOSDATE` from it at
  compile time and exports `BUILD_DATE`/`BUILD_REV`/`BUILD_STAMP`/
  `BUILD_YEAR`. Two host tests: one checks the packing against the only
  generated header we have (`obj/header.h`: `0x08292026` / `23837`), the
  other that this build really is stamped.
* `loader.rs` reads both values from there; the placeholder line is gone.
* `initinfo.rs` shows `Built : <date> (<commit>)` — **our own addition**, named so in the
  comment: EmuTOS's boot screen prints no date.

**Why the constant lives in `tos-api` and not in `kernel`:** both
need it, and a build script's environment reaches only its own
crate. One source, two readers — the same arrangement as in EmuTOS, where one
`obj/header.h` is generated and everyone reads from it.

**The About box stays without a date line**, now with the right reason
in the source: EmuTOS has none there, and at 640x480 the box with
436 px is already 10 px below the limit — one more line would be 20. The
year in the EmuTOS credit line also stays a literal: EmuTOS's
year comes from *its* build, our source is a pinned state, and
putting our build year there would extend their copyright by the
calendar.

**Checked:** host suite **934/0/1** (932 + 2 new), both boards built fresh
tos-api 64 / kernel 94 (delta 0), QEMU raspi4b boot screen with the
line `Built : 2026-09-23 (786cd80a)` (old hash; today `8d608438c`), and `SOURCE_DATE_EPOCH=1700000000`
demonstrably yields `NEWTOS_BUILD_DATE=2023-11-14`.

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `8a32d0302` by the owner decision of 2026-12-21 in [LEGACY02](LEGACY02.md);
bookkeeping only, no code change. Audit row DESK12 of `docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN
(host test). Evidence: `tos-api/src/bdos/process/loader.rs:1098@OS_DATE` from `tos-api/build.rs`; host tests
`build::tests::packs_like_mkheader` and `this_build_is_stamped` pass in the audit run
(`measurements/measurement-2026-12-21-legacy02-a/RUNINFO.TXT`). The About box has no date line, as EmuTOS's
(`DECOPYRT` is a year).
