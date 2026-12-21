# Audit LEGACY02 part A: verdicts for the 28 legacy-parked desktop and VDI tickets

## 1. Header

| | |
|---|---|
| Scope | TASK/LEGACY02.md part A: DESK01 DESK02 DESK03 DESK04 DESK05 DESK06 DESK10 DESK11 DESK12 DESK21 DESK22 DESK28 DESK30 DESK32 DESK34 DESK35 DESK36 DESK37 DESK38 DESK41 DESK42 DESK44 DESK45 DESK50 DESK56 V03 V12 V16 |
| Date | 2026-12-21 |
| NewTOS commit | `00cb53cfa` (main) |
| EmuTOS commit | `1a7484aba1bfba23e2c0899e243b6d8177fe41df` (`references/emutos`, read only) |
| ROM | `tools/oracle/etos512de-1a7484ab.img`, sha256 `323c87bbff65096e54a8dc00b474f6924a950ebf25cc9513bd53d495a2d2750c` |
| Hatari | 2.6.1 (`tools/oracle/oracle.env`) |
| Oracle canary | `tt` OK, `falcontc` OK (ORACLE.md section 6) |
| Image | `tools/mkcard.sh` card of the VDI run, sha256 `fa46385b54b362a8e5300709035782f2ca33f56f4ac6b2317ea93d010ce11916`, `optional_missing none` |
| Board | QEMU `raspi4b` (VDI table, V16 probe); host (tests, byte compare) |
| Run folder | `measurements/measurement-2026-12-21-legacy02-a/RUNINFO.TXT` |
| Machine | Ingo's Mac mini, macOS 27.3, Claude Code 2.1.353 |

**How the verdicts were reached.** The ticket's four verdicts (TASK/LEGACY02.md): DONE AT MAIN (the behaviour is on
`main`; the code that carries it comes from the ticket's own commit, possibly moved since), OVERTAKEN (the ticket's own
code was removed or replaced, and a later ticket or design carries the behaviour), STILL OPEN, UNCLEAR. For each
ticket the work it asks for was located in the code at `00cb53cfa`, the commit that introduced it found with
`git log -S` on the introducing symbol (the desktop moved from the kernel's `desk` module under `kernel/src` to `programs/desktop/src/` in
`90b044441`, DESK43 U8b, with history), and the evidence looked up. The EmuDesk dialogs have no tosdump dumper: those
verdicts are **read**, backed by the committed runs named per row. Measured in this run: the VDI table against the
pinned oracle (V03, V12), the V16 trap contract by probe (NewTOS side), the host tests the tickets name, and the
`TERADESK.INF` byte compare (DESK41).

The owner's real-Pi session of 2026-12-21 (`measurements/measurement-2026-12-21-pitest02-pi/RUNINFO.TXT`, sheet
`measurements/measurement-2026-12-21-pitest-queue/TESTBLATT.md`) is cited where a step covers a ticket; it is the
owner's word without photos, so it is supporting evidence, never a verdict by itself.

### Verdicts, one row per ticket

| Ticket | Title (short) | Verdict | Commit that carries the work | Evidence | EmuTOS |
|---|---|---|---|---|---|
| DESK01 | Desk > About as a dialog | DONE AT MAIN (read) | `0ffb333ae` | `programs/desktop/src/main.rs:1577@do_deskmenu` calls `programs/desktop/src/inf.rs:2449@do_aboutdesk` (tree shaped like `ADDINFO`, own content); QEMU `measurements/measurement-2026-09-24-desk01-desk02/` (box at `form_center`'s place, screen byte-identical after OK); Pi 2026-12-21 Q6 (Desktop info opened and closed without residue, owner) | `desk/deskmain.c:612-651`, `desk/desk_rsc.c:772` |
| DESK02 | Options > Set preferences | DONE AT MAIN (read + host test) | `0ffb333ae` (four groups); the three missing groups by DESK13 `43e257776` (DONE) | `programs/desktop/src/inf.rs:3510@inf_pref`; host test `aes_desk_prefs_radio` 3/0 (this run); QEMU `measurements/measurement-2026-09-24-desk01-desk02/` (#E round trip over a cold boot); Pi 2026-12-21 Q9 (six groups, owner; DESK13 accepted) | `desk/deskinf.c:721`, `desk/desk_rsc.c:1369` |
| DESK03 | Install icon / Remove icon | DONE AT MAIN (read) | `5516ca781` (the migration named `7dd743e1f`, which is DESK14) | `programs/desktop/src/ins.rs:874@ins_icon`, `programs/desktop/src/ins.rs:961@rmv_icon`; QEMU `measurements/measurement-2026-09-24-desk03-desk04/`; `ins::selftest` in the `selftest-desk` runs (13 PASS, see LEGACY02A-001) | `desk/deskins.c:1234,1317`, `desk/deskmain.c:863` |
| DESK04 | Install devices | DONE AT MAIN (read) | `5516ca781` (migration named `7dd743e1f`) | `programs/desktop/src/ins.rs:203@ins_devices` reads the map as `dos_sdrv(dos_gdrv())`; QEMU `measurements/measurement-2026-09-24-desk03-desk04/` (icon back, pixdiff 0) | `desk/deskins.c:290`, `desk/deskmain.c:848` |
| DESK05 | Options > Desktop configuration | DONE AT MAIN (read) | `09c940b2f`; the two groups it left out (*Default dir*, *Parameter*) back by DESK18/DESK19 `cd6afabeb` (DONE) | `programs/desktop/src/inf.rs:4112@inf_conf`, every object of `ADDESKCF` per its doc comment; QEMU `measurements/measurement-2026-09-23-desk05/` | `desk/deskinf.c:1096`, `desk/desk_rsc.c:1603`, `include/config.h:1774-1776` |
| DESK06 | File > Execute EmuCON | DONE AT MAIN (read) | `398c45cc2`; its nested-console deviation removed by DESK43 U3 `7308e1c1f` (the desktop now ends, `sh_main` runs the console as in EmuTOS) | `programs/desktop/src/main.rs:1647@do_execcli`; EmuCON via Ctrl-Z (`CLIITEM`'s shortcut) 12/12 byte-identical in `measurements/measurement-2026-10-16-desk43-u10-test/RUNINFO.TXT` (item 6) | `desk/deskmain.c:751-770`, `aes/gemshlib.c:173,246` |
| DESK10 | desk/ calls GEMDOS through the trap | DONE AT MAIN (host test) | `6a5fd1794` (migration named `398c45cc2`); bindings moved into `newtos-gem` by `b100395c8` (DESK43 U6b) | `programs/newtos-gem/src/gemdos.rs:301@dos_sdrv` and siblings; the desktop crate depends only on `newtos-gem` and `tos-types`: host test `programs_tests::desktop_depends_only_on_newtos_gem_and_tos_types` 1/0 (this run) | `include/gemdos.h` (trap binding) |
| DESK11 | Drive list by `Dsetdrv(Dgetdrv())` | DONE AT MAIN (read) | `0ffb333ae` | all four readers use `dos_sdrv(dos_gdrv())` (`programs/desktop/src/ins.rs:203@ins_devices`, `programs/desktop/src/inf.rs:1317@drivemask`); QEMU `measurements/measurement-2026-09-24-desk01-desk02/` (boot log and screen equal) | `desk/deskapp.c:714` |
| DESK12 | Build date | DONE AT MAIN (host test) | `8a32d0302` | `tos-api/src/bdos/process/loader.rs:1098@OS_DATE` from `tos-api/build.rs`; host tests `build::tests::packs_like_mkheader`, `this_build_is_stamped` pass (this run). The About box has no date line, as EmuTOS's (`DECOPYRT` is a year) | `tools/mkheader.awk`, `desk/deskmain.c:1892` |
| DESK21 | Set background in the View menu | DONE AT MAIN (read) | `561b99326` | `programs/desktop/src/menu.rs:396@SetBackground` = last View entry after a separator; its named predicate gap (window half of `ADBKGND`) is closed since: `programs/desktop/src/inf.rs:3786@inf_backgrounds` carries the window selection | `desk/desk_rsc.h:46`, `desk/deskmain.c:825` |
| DESK22 | `.NCP` start leaves the pointer on the text screen | OVERTAKEN by DESK43 U3 (`7308e1c1f`) | the ticket's `sh_alpha_enter`/`sh_alpha_leave` (`b48703149`) are gone; a desktop launch now passes `sh_main`'s `sh_chgrf`, whose `kernel/src/shell_loop.rs:377@sh_toalpha` hides the pointer | `measurements/measurement-2026-12-17-desk47/screendumps/b2-console.png` (a `.NCP` double-clicked in NEWDESK at `e6037a4c3`: text screen, no pointer; `shell_loop.rs`, `vdi/mouse.rs`, `gsxif.rs` unchanged from `e6037a4c3` to `00cb53cfa`) | `aes/gemshlib.c:246-260` |
| DESK28 | `\AUTO\` sets no working directory | OVERTAKEN by PROC04 point 2 (`ee3407be4`, DONE) | the ticket's reset `set_auto_default_path` (`b48703149`) was removed by `ee3407be4`: drive and directories are per process and inherited, as `init_pd_files` | comment above `kernel/src/launch.rs:385@run_auto_folder`; run `measurements/measurement-2026-10-18-proc04-curdir/` | `bios/bios.c:685-733`, `bdos/proc.c:400-410` |
| DESK30 | Desktop shortcuts | DONE AT MAIN (read) | `081ef4be5` (migration named `0364966cd`, which is DESK15) | `programs/desktop/src/ins.rs:1000@ins_shortcut`, `programs/desktop/src/dir.rs:1914@remove_locate_shortcut`; QEMU `measurements/measurement-2026-09-24-desk37-desk36-desk30/` (drop, `#X` saved, cold boot, launch, folder). Orphan case (Remove/Locate) built, never driven | `desk/deskins.c:1341`, `include/config.h:1782-1784` |
| DESK32 | Three drop-downs one cell too wide | DONE AT MAIN (read) | `aa76e41f3` | `programs/desktop/src/menu.rs:525@adjust_menu` measures unpadded labels + `SHORTCUT_SIZE` + 1, separators excluded; QEMU `measurements/measurement-2026-09-25-desk-rest/` section 2 (21/22/23/30 cells) | `desk/deskmain.c:1776-1781` |
| DESK34 | A folder opens a new window | DONE AT MAIN (read) | `c0906fe4f`; reshaped into `do_diropen` by `c438fbd51` (DESK50) | `programs/desktop/src/main.rs:3487@do_fopen`: new window only for the desktop arm or Alt alone, else `pn_close` + same window; QEMU `measurements/measurement-2026-09-24-desk34-desk35/` section 2 | `desk/desksupp.c:1130-1135,1156` |
| DESK35 | Desktop windows stay behind a GEM app | OVERTAKEN by DESK43 U3 (`7308e1c1f`) | the ticket's `sh_gem_enter` (`c0906fe4f`) is gone; the desktop ends and `kernel/src/shell_loop.rs:256@gl_shgem` runs `wm_init`, `ratinit`, `sh_draw(…, TRUE)` before the program, as EmuTOS | DESK43 acceptance series `measurements/measurement-2026-10-16-desk43-u10-test/RUNINFO.TXT` item 4 (QED and TeraDesk launches, 25/25 dumps byte-identical to U9) | `aes/gemshlib.c:710-720` |
| DESK36 | Drop target not highlighted while dragging | DONE AT MAIN (read) | `081ef4be5` | `programs/desktop/src/main.rs:402@gr_drgplns` with `i_find_atype`; QEMU `measurements/measurement-2026-09-24-desk37-desk36-desk30/` (the three rules, one image each) | `desk/deskact.c:251-360` |
| DESK37 | White behind a running GEM app | OVERTAKEN by DESK43 U3 (`7308e1c1f`) | the ticket's `sh_gem_show` (`081ef4be5`) is gone; the launch passes `sh_ldapp`, whose `kernel/src/shell_loop.rs:546@sh_show` draws the `DESKTOP` tree with the program name | as DESK35 | `aes/gemshlib.c:630-634` |
| DESK38 | No Show info on a desktop icon | DONE AT MAIN (read) | `aa76e41f3` (migration named `f7c61f863`, which is DESK42) | `programs/desktop/src/main.rs:1968@do_showitem`, `programs/desktop/src/main.rs:2020@do_info` (all four `a_type` arms), `programs/desktop/src/inf.rs:3050@inf_disk`; QEMU `measurements/measurement-2026-09-25-desk-rest/` section 3; Pi 2026-12-21 Q8 (*File > Show info* box, owner) | `desk/desksupp.c:1288`, `desk/deskmain.c:670` |
| DESK41 | `TERADESK.INF` generated, four extensions | DONE AT MAIN (measured) | `337f3553c` | `tools/make-sd-image.sh:725@TERAINF`; this run: the heredoc at `00cb53cfa` (3058 B, sha256 `f659c896…`) equals both copies on the real Pi card (`measurements/measurement-2026-12-21-pitest-queue-card/card.manifest`, lines 85 and 170) | n/a (TeraDesk config; flags from TeraDesk `prgtype.c`) |
| DESK42 | Show info boxes as EmuTOS's trees | DONE AT MAIN (read) | `f7c61f863` | `programs/desktop/src/inf.rs:3193@inf_file_folder` (`ADFFINFO`), `programs/desktop/src/inf.rs:3050@inf_disk` (`ADDISKIN`); re-driven at main `24af712a2`: `measurements/measurement-2026-12-17-desk39/RUNINFO.TXT` (file and folder box, rename retry, attribute write-back, folder counts: PASS) | `desk/desk_rsc.c:622,709`, `desk/deskinf.c:493,650` |
| DESK44 | `.NTP` is a console program | DONE AT MAIN (read) | `4d16ace00` | `programs/desktop/src/main.rs:1129@isgraf` (`Params` = false); re-driven at main `e6037a4c3`: `measurements/measurement-2026-12-17-desk47/RUNINFO.TXT` (`.NTP` starts with `sh_isgem=0`, console screen) | `desk/deskapp.c:181-188`, `desk/desksupp.c:876` |
| DESK45 | The four desktop self-tests are wired nowhere | DONE AT MAIN (read), with LEGACY02A-001 | `09eaca142` (DESK43 U8a, form A: feature `selftest-desk`) + `944838f49` (U9) | `programs/desktop/src/selftest.rs:81@run_once`, `tools/xtask/src/main.rs:577@PROGRAM_FEATURES`; run `measurements/measurement-2026-10-16-desk43-u10-test/RUNINFO.TXT` item 6: 64 PASS / 1 FAIL | n/a (NewTOS test) |
| DESK50 | `do_wopen`/`do_diropen` missing | DONE AT MAIN (read + host test) | `c438fbd51` (migration named `4b3d73828`, which is DESK47) | `programs/desktop/src/main.rs:3263@do_wopen`, `programs/desktop/src/main.rs:3314@do_diropen`, three of EmuTOS's four callers; host test `aes_graf_growbox_desk` 2/0 (this run); QEMU `measurements/measurement-2026-10-01-desk50/`. The fourth caller (`search_display`) has no NewTOS counterpart because File > Search is not recursive (out-of-scope line) | `desk/desksupp.c:294,422`, `desk/deskfun.c:391` |
| DESK56 | Drop paths drop `do_aopen`'s return | OVERTAKEN by DESK62 (`b3e095d64`, DONE) | DESK62 sets `EXIT_DESKTOP` at all three EmuTOS assignments | `programs/desktop/src/dir.rs:1689@EXIT_DESKTOP` (stores at the three drop launches and the reset) | `desk/deskfun.c:967,1034,1249,1304` |
| V03 | `vq_extnd(0)` palette precision | DONE AT MAIN (tosdiff EQUAL) | `83d3003e2` | `tos-api/src/vdi/workstation.rs:39@palette_precision`; this run: `vdi-all.tsv` on QEMU raspi4b vs `EMUTOS-1a7484ab-VDI-all-falcontc.BIN`: 0 of 182 differ (case 33 `intout[39]` included); unit test `dev_tab_39_…` passes; Pi 2026-12-21 case 33 differs only in `intout[0..1]` (resolution) | `vdi/vdi_control.c:208`, `bios/screen.c:840-846` |
| V12 | White/overlay defect fixed at the producer | DONE AT MAIN (tosdiff EQUAL) | `83d3003e2` | `kernel/src/vdi_backend.rs:200@word_to_device`; this run: cases 54, 160, 161 equal to the falcontc oracle (0 of 182); `vdi_reference_overlay_bit` 4/0; on the Pi the same cases equal the oracle (V11 accepted 2026-12-21) | `vdi/vdi_line.c:494,501` |
| V16 | GEM trap answers 0 for an unknown selector | DONE AT MAIN (probe, NewTOS side) | `4cbd74855` | `kernel/src/arch/aarch64/exceptions.rs:564@GEM_SEL_ADDR_QUERY` (−1 → 0, every other selector returns `x0` unchanged); this run: `kernel/src/selftest_gemtrap.rs:75@run` called once by probe, 5 of 5 OK (`measurements/measurement-2026-12-21-legacy02-a/serial/v16-gemtrap-probe-serial.txt`). EmuTOS side unmeasured (no dumper case) | `vdi/vdi_asm.S:33-52` |

**Counts:** DONE AT MAIN 23, OVERTAKEN 5 (DESK22, DESK28, DESK35, DESK37, DESK56), STILL OPEN 0, UNCLEAR 0.

**Why the migration missed them.** Its automatic check looked for the cited files in the named commit. The tickets
cite the kernel's old `desk` module under `kernel/src`, which `90b044441` moved to `programs/desktop/src/…`, and for seven tickets the named commit
was a neighbour's (DESK03, DESK04, DESK10, DESK30, DESK38, DESK45, DESK50) or a bookkeeping commit (DESK56). The
"commit" column above is the commit that introduced the symbol, found with `git log -S` on `main`.

## 2. Findings

### LEGACY02A-001 — the `ins_devices` self-test fails on the project's own card (S4, PLAUSIBLE at `00cb53cfa`)

- **Severity S4**: no wrong API result; the defect is in the acceptance instrument of DESK45.
- **Verdict PLAUSIBLE** at the audited commit: the FAIL line is in committed runs at earlier commits
  (`measurements/measurement-2026-10-14-desk43-u8a/RUNINFO.TXT`, `measurements/measurement-2026-10-16-desk43-u10-test/RUNINFO.TXT`
  item 6 at `04fc0b23`, `measurements/measurement-2026-10-25-a117-test/RUNINFO.TXT`), not re-run here.
- **Localization:** LOCALIZED: `programs/desktop/src/ins.rs:1115@selftest`, check (1)
  `"ins_devices on a complete desktop reports no change"`. Observed via the `selftest-desk` NEWDESK.
- **What happens:** the check assumes the card's desktop icons match the drive map. On the standard card the
  `NEWDESK.INF` carries disk icons C to F while QEMU's drive map holds only C:, so `ins_devices` removes D/E/F and
  correctly reports a change; the check prints FAIL on every run (U8a tester's analysis, confirmed by a reference
  run on `6aedd159`). The product behaviour is EmuTOS's `remove_drive` path (`desk/deskins.c:290-333`).
- **Failure scenario:** DESK45's acceptance ("one named, repeatable command; PASS/FAIL lines in a measurement
  folder") always reports 1 FAIL, so a real `ins_devices` regression in this check would be indistinguishable from
  the standing one.
- **Spec status:** n/a (test). **Input check:** n/a (no TOS call compared).
- **Case that settles it:** a `selftest-desk` kernel at `00cb53cfa` on the standard `tools/mkcard.sh` card,
  `[desk-ins]` lines; then the check made self-contained (establish the precondition with `ins_devices()` first,
  or assert against `dos_sdrv(dos_gdrv())`).
- **Retest:** the `selftest-desk` run (all four self-tests).
- **Route:** developer.

No other finding: no ticket in part A is STILL OPEN at `main`.

## 3. Open tickets in scope

All 28 are `PARKED (2026-11-11)`, reason "legacy, evidence unverified".

| Ticket | Re-measured here | Result |
|---|---|---|
| V03 | `vdi-all.tsv` vs falcontc oracle, case 33 | EQUAL (0 of 182) |
| V12 | `vdi-all.tsv` vs falcontc oracle, cases 54/160/161 | EQUAL (0 of 182) |
| V16 | probe on NewTOS only (no oracle case) | NewTOS side 5/5 as the EmuTOS source says; oracle side UNMEASURED |
| DESK41 | byte compare of the generator against the Pi card | equal (sha256 `f659c896…`) |
| DESK02, DESK10, DESK12, DESK50 | host tests named in the rows | pass |
| the other 21 | not re-measured; verdict read, evidence = committed runs | — |

## 4. Coverage matrix

Status per the auditor's scale (EQUAL only through a passing tosdiff comparison).

| Ticket | EmuTOS function | NewTOS function | Layer | Status | Cases / evidence |
|---|---|---|---|---|---|
| DESK01 | `do_deskmenu` `ABOUITEM` | `do_deskmenu`, `do_aboutdesk` | desktop | UNMEASURED: no EmuDesk dumper; read + QEMU run 2026-09-24 + Pi owner | — |
| DESK02 | `inf_pref` | `inf_pref` | desktop | UNMEASURED: no dumper; host test | `aes_desk_prefs_radio` |
| DESK03 | `ins_icon`, `rmv_icon` | same | desktop | UNMEASURED: no dumper | — |
| DESK04 | `ins_devices` | same | desktop | UNMEASURED: no dumper | — |
| DESK05 | `inf_conf` | same | desktop | UNMEASURED: no dumper | — |
| DESK06 | `do_filemenu` `CLIITEM` | `do_execcli` | desktop/shell | UNMEASURED: no dumper | — |
| DESK10 | `include/gemdos.h` bindings | `newtos-gem` `gemdos.rs` | desktop | UNMEASURED: boundary host test only | `programs_tests::desktop_depends_only_…` |
| DESK11 | `app_blddesk` drive mask | `dos_sdrv(dos_gdrv())` readers | desktop | UNMEASURED: no dumper | — |
| DESK12 | `mkheader.awk` `OS_DATE` | `tos_api::build`, loader `OS_DATE` | GEMDOS/OSHEADER | UNMEASURED: value differs from the oracle by design (build date); host tests | `build::tests::*` |
| DESK21 | menu tree `BACKGRND` | `MENUS` View entry | desktop | UNMEASURED: no dumper | — |
| DESK22 | `sh_toalpha` | `shell_loop::sh_toalpha` | AES shell | UNMEASURED: screendump at `e6037a4c3` only | — |
| DESK28 | `autoexec` + `init_pd_files` | `run_auto_folder` + loader | BIOS/GEMDOS | UNMEASURED: PROC04 run | — |
| DESK30 | `ins_shortcut` | same | desktop | UNMEASURED: no dumper | — |
| DESK32 | `copy_menu_items`/`adjust_menu` | `adjust_menu` | desktop | UNMEASURED: no dumper | — |
| DESK34 | `do_fopen` | `do_fopen` | desktop | UNMEASURED: no dumper | — |
| DESK35 | `sh_main` `gl_shgem` block | `shell_loop::sh_main` | AES shell | UNMEASURED: no dumper | — |
| DESK36 | `gr_drgplns` | `gr_drgplns` | desktop | UNMEASURED: no dumper | — |
| DESK37 | `sh_ldapp` `sh_show` | `shell_loop` `sh_show(fname)` | AES shell | UNMEASURED: no dumper | — |
| DESK38 | `do_info`, `inf_disk` | same | desktop | UNMEASURED: no dumper | — |
| DESK41 | n/a | `make-sd-image.sh` heredoc | tool | UNMEASURED (no oracle); byte compare equal | — |
| DESK42 | `inf_file_folder`, `inf_disk` | same | desktop | UNMEASURED: no dumper; QEMU re-drive at `24af712a2` | — |
| DESK44 | `isgraf` (`AF_ISCRYS`) | `isgraf` | desktop | UNMEASURED: no dumper; QEMU re-drive at `e6037a4c3` | — |
| DESK45 | n/a | `selftest::run_once` | desktop test | UNMEASURED; finding LEGACY02A-001 | — |
| DESK50 | `do_wopen`, `do_diropen` | same | desktop | UNMEASURED: no dumper; AES side host test | `aes_graf_growbox_desk` |
| DESK56 | `fun_drag` `exit_desktop` | `EXIT_DESKTOP` | desktop | UNMEASURED: no dumper | — |
| V03 | `vq_extnd` `DEV_TAB[39]` | `palette_precision`, `vq_extnd` | VDI | EQUAL | `vdi-all.tsv` case 33 (and all 182) |
| V12 | device pixel / `v_get_pixel` | `word_to_device`/`device_to_word` | VDI backend | EQUAL | `vdi-all.tsv` cases 54, 160, 161 |
| V16 | `_vditrap` | `TrapClass::Gem` arm | trap | UNMEASURED: no dumper case; NewTOS probe 5/5 | proposed rows below |

equal = 2, accepted = 0, diff = 0, unmeasured = 26, of 28. Bug density: 0 CONFIRMED bugs ÷ 2 functions measured by
tosdiff = 0.

## 5. New cases

None added. Proposed for V16 (no dumper can issue a bare GEM trap today; `tosdump/cases/` has no row for it):

| Area | Case | Call | Expect (EmuTOS, `vdi/vdi_asm.S:33-52`) | Rule |
|---|---|---|---|---|
| VDI | GEM trap selector −2 | `trap #2` with `d0 = -2` (`vq_gdos` probe) | `d0` returned unchanged (−2) | exact, NewTOS likewise |
| VDI | GEM trap selector 999 | `trap #2` with `d0 = 999` | `d0` unchanged | exact |
| VDI | GEM trap selector −1 | `trap #2` with `d0 = -1` | address of `_GSX_ENTRY` | relational: EmuTOS non-zero; NewTOS 0 per `docs/COMPATIBILITY.md` ("GEM trap selector −1 answers `0`, not a dispatcher address") |

## 6. Measured vs. open

Measured in this run: oracle canary (both profiles); `vdi-all.tsv` at `00cb53cfa` against the falcontc oracle, 0 of
182 (V03, V12); V16 on NewTOS by probe; host tests `build::*`, `dev_tab_39`, `aes_desk_prefs_radio`,
`aes_graf_growbox_desk`, `aes_a100_a102_desk_menu_geometry`, `vdi_reference`, `vdi_reference_overlay_bit`,
`programs_tests::desktop_depends_only_on_newtos_gem_and_tos_types`, all pass; DESK41 byte compare.

Reasoned (read) from the code at `00cb53cfa` plus committed runs at older commits: every DESK row except DESK41.
Re-driven at a December `main` by others: DESK42 (`24af712a2`), DESK44 and the pointer-free console of DESK22
(`e6037a4c3`). The rest rely on runs of 2026-09-23 to 2026-10-16; code moved since by DESK43 (U3 to U10) and DESK50,
and the DESK43 acceptance series showed the desktop screens byte-identical across that move.

Open: the oracle side of V16; LEGACY02A-001 at `00cb53cfa`; the Real-Pi items below.

## 7. Real-Pi list

Checklist points of `docs/api/desktop/_hw-test-2026-09-17.md` the tickets left open and the 2026-12-21 session did not
cover explicitly:

- 36 (DESK10) and 37 step 1 (DESK11): the card's several drives shown and opened.
- 37 steps 2-7 (DESK01, DESK02): 1920x1080 look, real double-click rate; partly covered by Q6/Q9 (owner, 2026-12-21).
- 38 (DESK03, DESK04): four drives, typing the drive letter and label, dragging an icon.
- 39 (DESK05): the duplicate-key question (`STDUPCUT`) with two key presses.
- 40 (DESK06): `shel_wdef` with a real subfolder, two runs, Ctrl-Z.
- 47 (DESK21), 72 (DESK32): menu boxes at 1920x1080.
- 55 (DESK28): AUTO programs over C:-H:.
- 56 (DESK22): no pointer on the text screen with a USB mouse.
- 59 (DESK34): Alt + double-click opens a new window (real keyboard).
- 60, 61 (DESK35, DESK37): QED and TeraDesk launched from NEWDESK: no window residue, desktop pattern behind, windows back after the exit.
- 63, 63.5 (DESK30): shortcut drop with a real mouse; the orphan (Remove/Locate) case.
- 69 (DESK38, DESK42): `count_ffs` over the real partitions, its duration; radio click and Backspace in the box.
- DESK36: highlight while dragging with a real mouse.
- DESK41: TeraDesk shows and starts `.NAP`, `.NCP`, `.NTP` by double-click.
- DESK50: zoom box from the icon at 1920x1080.

## 8. Acceptable deviations

- **GEM trap selector −1 answers 0** (V16): `docs/COMPATIBILITY.md` ("GEM trap selector −1 answers `0`, not a dispatcher
  address") and `docs/DEVIATIONS.md` (row "GEM trap with selector `d0 = -1`"). Behaves as recorded: probe check 5 OK.
- **About box content is NewTOS's own** (DESK01): name, version, machine, independence notice instead of EmuTOS's
  logos and texts; the box is sized to its text. Ordered by the ticket ("Texte auf NewTOS anpassen"). Not observable
  through any TOS API call (the desktop's own dialog); no `docs/COMPATIBILITY.md` or `docs/DEVIATIONS.md` row exists.
- **`.NTP`, `.NAP`, `.NCP`, `.NAC` in `TERADESK.INF`** (DESK41): NewTOS extensions under ADR-018; TeraDesk config, not
  an EmuTOS surface.

## 9. Out-of-scope observations

- The 2026-11-11 migration's evidence check missed carrying commits because the cited paths of the kernel's old `desk` module moved (`90b044441`); route researcher/tool if the same check is reused.
- File > Search is a documented subset (no `search_recursive`/`search_icon`, `desk/deskfun.c:441-512`; `programs/desktop/src/main.rs:2381@do_search`); `docs/DEVIATIONS.md` has no row for it.
- Pi sheet Q7 (`measurements/measurement-2026-12-21-pitest-queue/TESTBLATT.md`) asks for a second window by opening a folder in drive C, which per `do_fopen` navigates the same window unless Alt is held; the owner reported "works" without saying how the second window arose.
- `kernel/src/selftest_gemtrap.rs` is not wired into any boot path or feature, so the V16 contract has no standing regression test.

## 10. Cleanup

- No product code on the branch `audit-legacy02-a`; the V16 probe lived only in the frozen tree and was removed
  (`git -C <frozen> checkout -- kernel/src/lib.rs`, status empty). The probe's begin and end markers occur only in the
  run folder's evidence (`measurements/measurement-2026-12-21-legacy02-a/method/v16-probe.patch`, `measurements/measurement-2026-12-21-legacy02-a/serial/v16-gemtrap-probe-serial.txt`).
- No Hatari disk clone was made (no disk profile used); the canary scratch lies in the session scratchpad.
- No card, no Pi, no ticket state touched.
