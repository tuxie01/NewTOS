# CPANEL06 — Control Panel step 4: builds for m68k and ColdFire

Status: DONE (2026-12-22) | Priority: P2 | Commit: 8008300a7 | Receipt: CPANEL06-STATUS-DONE.MD

Type: developer, then tester. After TASK/CPANEL05.md. Source: the approved design `docs/analysis/control-panel-design-2026-12-22.md` of TASK/CPANEL01.md.

## Work

1. Design section 10, step CP4: the `m68k` and `m5475` targets with the cross compiler of
   `tools/oracle/oracle.env:12@ORACLE_CROSS_MINT` and the platform file for standard TOS.

## Acceptance

- Both targets build without warnings from the same core and page sources.
- The m68k accessory opens on the pinned oracle in Hatari and lists System and Display; screendumps.
- ColdFire is a build check only: no ColdFire machine or emulator is available here, and the receipt says so.
