# Audit LEGACY02 part B: verdicts for the 44 legacy-parked AES tickets

## 1. Header

| | |
|---|---|
| Scope | TASK/LEGACY02.md part B: A05 A06 A07 A08 A09 A10 A11 A12 A13 A14 A15 A16 A22 A23 A24 A26 A27 A28 A29 A32 A33 A34 A36 A38 A48 A62 A64 A67 A71 A72 A73 A76 A79 A82 A91 A93 A95 A97 A98 A100 A103 A105 A107 A109 |
| Date | 2026-12-21 |
| NewTOS commit | `c1e3c6e8b` (main) |
| EmuTOS commit | `1a7484aba1bfba23e2c0899e243b6d8177fe41df` (`references/emutos`, read only) |
| ROM | `tools/oracle/etos512de-1a7484ab.img`, sha256 `323c87bbff65096e54a8dc00b474f6924a950ebf25cc9513bd53d495a2d2750c` |
| Hatari | 2.6.1 (`tools/oracle/oracle.env`) |
| Oracle canary | `tt` OK, `falcontc` OK (ORACLE.md section 6) |
| Images | one `tools/mkcard.sh` card per AES table (sha256 per run in the RUNINFO), every manifest `optional_missing none` |
| Board | QEMU `raspi4b` (seven AES tables, r1 again at `vdiplanes=32`); host (tests) |
| Run folder | `measurements/measurement-2026-12-21-legacy02-b/RUNINFO.TXT` |
| Machine | Ingo's Mac mini, macOS 27.3, Claude Code 2.1.353 |

**How the verdicts were reached.** The ticket's four verdicts (TASK/LEGACY02.md) as in part A: DONE AT MAIN (the
behaviour is on `main`; the code comes from the ticket's own commit, possibly moved since), OVERTAKEN (the ticket's own
code was removed or replaced and a later ticket or design carries the behaviour), STILL OPEN, UNCLEAR. The commit column
names the commit that introduced the carrying symbol, found with `git log -S` on `main`.

**Measured in this run.** All seven AES case tables that have a reference on the pinned oracle ran on NewTOS at
`c1e3c6e8b` and were compared with tosdiff (r1, r2-wind, r2b-rlist, r3, m05, m06, m07; 271 cases). tosdiff exits 1 on every
table, but the differing cells are only these:

- **every case**: `global[3]`/`global[4]` (`ap_private`: EmuTOS `0, 0x1143`, NewTOS `0x1143, 0` = the same LONG
  `0x00001143` low word first) and `global[10]` (`ap_planes`: 4 on the oracle's TT profile, 16 on QEMU's device). Both are
  LEGACY02B-001 below, not a wrong API value;
- **end of a rectangle list** (r2b-rlist 127 133 144 204, r3 261 280 400 481 494 574 588): `int_out[1..2]`, EmuTOS's
  uninitialised dispatcher stack against NewTOS's 0, the sanctioned deviation of A27;
- **m06 case 119** (`objc_sysvar` set `ACTBUTCOL` colour 20): out of scope (section 9);
- nothing else: no `contrl`, `int_in`, `addr_in` and no other `int_out` cell differs in any table.

So every window, rectangle-list and `appl_init` cell the tickets A05-A34 ask about is equal to the pinned oracle at
`main`. In addition: `aes-r1` at `vdiplanes=32` (A08), and 32 host-test binaries plus five in-crate test modules that the
tickets and receipts name (409 passed, 0 failed).

The owner's real-Pi session of 2026-12-21 (`measurements/measurement-2026-12-21-pitest02-pi/RUNINFO.TXT`, sheet
`measurements/measurement-2026-12-21-pitest-queue/TESTBLATT.md`) is cited where a step covers a ticket; it is the owner's
word without photos, so it supports a verdict and never makes one.

### Verdicts, one row per ticket

| Ticket | Title (short) | Verdict | Commit that carries the work | Evidence | EmuTOS |
|---|---|---|---|---|---|
| A05 | `wind_get` `WF_OWNER` version difference | DONE AT MAIN (measured) | `58c15ee13` (the `WF_OWNER` arm); value 0 since A56 `83a403cd1` | `tos-api/src/aes/window.rs:3769@wind_get`; r1 case 167 equal to the pin (only the 001 cells differ); the old 1.4-vs-pin question is moot, every reference is on the pin now | `aes/gemwmlib.c:1578-1580`, `include/aesdefs.h:552` |
| A06 | `appl_init` `ap_id` (`global[2]`) | OVERTAKEN by A56 (`83a403cd1`, DONE) | the ticket's model (pid = slot + 1, "no fixed 0") was replaced: every member of the application chain reports pid 0 as EmuTOS | r1: `global[2]` equal in all 95 cases; AES.LOG both sides `appl_init id 0`, `ap_id 0` | `aes/gemsuper.c:94` |
| A07 | `appl_init` `ap_private` (`global[3..4]`) | DONE AT MAIN (measured) | `bf9c2b046` (4-byte write at byte 6), `f5f6a2d08` | `tos-api/src/aes/appl.rs:157@write`; value `0x1143` (4419) on both sides; the word placement is LEGACY02B-001. The 2026-09 `0x117B` was the card's `#Q` line | `aes/gemsuper.c:95-96`, `aes/geminit.c:634-641` |
| A08 | `appl_init` `ap_planes` (`global[10]`) | DONE AT MAIN (measured) | `d4f63cd9d` (`screen_planes`) | `tos-api/src/aes/appl.rs:369@screen_planes`; this run: 16 at the default boot, **32** at `vdiplanes=32` (`runs/AES-r1-vdiplanes32`): follows the device, no constant | `aes/gemsuper.c:97` |
| A09 | `appl_init` `ap_3resv` (`global[11..12]`) | DONE AT MAIN (measured) | `f5f6a2d08` | `tos-api/src/aes/appl.rs:157@write`; tosdiff address check 0 violations on both sides in all 271 cases (address class, never compared by value) | `aes/gemsuper.c:98` |
| A10 | `wind_create` capacity | DONE AT MAIN (measured) | no code asked; `NUM_WIN` table of `4cbd74855` | r2-wind cases 131, 154, 170 equal (1, 9, -1); host `aes_reference` 224/0 | `aes/gemwmlib.c:1369-1385`, `include/sysconf.h:31-35` |
| A11 | `WF_CXYWH` of a created, unopened window | DONE AT MAIN (measured) | no code asked | r2-wind case 230 equal (`1,0,0,0,0`) | `aes/gemwmlib.c:1377-1380`, `aes/gemgraf.c:425` |
| A12 | `WF_PXYWH` after `wind_open` | DONE AT MAIN (measured) | no code asked | r2-wind case 253 equal | `aes/gemwmlib.c:1410-1432` |
| A13 | `WF_FIRSTXYWH` first visible rectangle | DONE AT MAIN (measured) | `4cbd74855` (FIX-01..04: handle check, piece order, shadow) | `tos-api/src/aes/window.rs:1765@compute_rlist`, `tos-api/src/aes/window.rs:1701@subtract`; r2b-rlist 166 174 183 213 equal; 127/133/144/204 differ only in A27's unwritten words | `aes/gemwmlib.c:1556-1561`, `aes/gemwrect.c:30-33` |
| A14 | `WF_NEXTXYWH` iterator | DONE AT MAIN (measured) | `4cbd74855` (FIX-03, cursor per window) | `tos-api/src/aes/window.rs:492@rnext`; r2b-rlist and r3 253 (two windows nested) equal | `aes/gemwmlib.c:1230-1241` |
| A15 | written words at the end of the list | DONE AT MAIN (measured) | `4cbd74855` (FIX-05) | `tos-api/src/aes/window.rs:1818@rlist_owns`; `int_out[3..4]` (w/h) equal at every end case; `[1..2]` = A27 deviation | `aes/gemwmlib.c:1230-1241`, `aes/gemsuper.c:432,444-445` |
| A16 | `wind_close` leaves `WS_CURR/PREV/WORK` | DONE AT MAIN (measured) | `4cbd74855` | `tos-api/src/aes/window.rs:3617@close_window`; r3 cases 301-335 equal; host `aes_reference` (`window_rectangles_after_a_close_…`) | `aes/gemwmlib.c:1438-1454`, `:1058-1077` |
| A22 | three or more overlapping windows | DONE AT MAIN (measured) | `4cbd74855` (subtract in z order) | `tos-api/src/aes/window.rs:1058@border_pieces`; r3 groups I/II (431-603) equal except end-of-list words; host `aes_window_rectlist_zorder` 5/0 | `aes/gemwmlib.c:1089`, `aes/gemobjop.c:76-131` |
| A23 | compensation analysis before the fixes | DONE AT MAIN (read + measured outcome) | analysis = `TASK/A23.md` (bulk `42ee3b925`); its fix chain FIX-01..06 landed in `4cbd74855` | the fixed relations measure equal (r2b-rlist, r3, above) | `aes/gemwmlib.c:49,363-379`, `aes/gemwrect.c:64-98` |
| A24 | nested FIRST/NEXT over two windows | DONE AT MAIN (measured) | no code asked (cursor per window, `4cbd74855`) | r3 case 253 equal; 261/280 differ only in A27's words | `aes/gemwmlib.c:1513,1556-1561` |
| A26 | erratum to the r2b-rlist comment | DONE AT MAIN (read) | `99e625dcc` | `tosdump/cases/ERRATA.md` first entry; table byte-identical (sha256 `a81a7a6c…`, checked this run) | `aes/gemsuper.c:432,444-445`, `aes/gemwmlib.c:1240` |
| A27 | under-writing handlers: zeroed buffer | DONE AT MAIN (measured, ACCEPTED deviation) | `53231ce64` | `docs/COMPATIBILITY.md` ("unwritten words read 0"), `docs/DEVIATIONS.md` row "An AES call whose handler writes fewer than `OUT_LEN` words"; host `aes_intout_underwrite` 4/0; the 11 end-of-list cases of this run behave as documented | `aes/gemsuper.c:428-445` |
| A28 | state reset at the desktop → child boundary | OVERTAKEN by DESK43 U3 (`7308e1c1f`) for the desktop half | the ticket's `desktop_relinquish` (kernel desk) is gone; the reset is the EL0 desktop's epilog `programs/desktop/src/lib.rs:477@appl_exit`; the AES half (`flags = 0` at `register`) is the ticket's own `0d16049e0`, at `tos-api/src/aes/pd.rs:952@register` | host `aes_launch_boundary_reset` 1/0; Pi 2026-12-21 Q14(d) (TeraDesk start/quit, owner) | `desk/deskmain.c:2159-2166`, `aes/gemshlib.c:636` |
| A29 | program end deletes the desktop's descriptor | DONE AT MAIN (host test) | `09f6e8afe` | `tos-api/src/aes/pd.rs:759@close` (drain + clear `AP_OPEN`, slot kept); host `aes_app_return_descriptor` 1/0 | `aes/gemaplib.c:251-261`, `aes/gemshlib.c:650-657` |
| A32 | HW acceptance of the rectangle-list repair | DONE AT MAIN (measured in QEMU; Pi part old) | `4cbd74855`; `DROP_SHADOW_SIZE = 2` by owner decision | `tos-api/src/aes/window.rs:225@DROP_SHADOW_SIZE`; r2b-rlist equal at `main`; Pi run `measurements/measurement-2026-09-11-pi4/` (old commit); Pi 2026-12-21 Q7 (two windows, owner) | `aes/gemwmlib.c:49,84-86` |
| A33 | `wind_delete` does not reset the rectangles | DONE AT MAIN (measured) | `4cbd74855` | `tos-api/src/aes/window.rs:3756@wind_delete`; r3 cases 340/344 equal; host `aes_window_delete_slot` 5/0, `aes_window_virgin_slot` 1/0 | `aes/gemwmlib.c:1466-1485` |
| A34 | `wind_create` writes `WS_WORK` | DONE AT MAIN (measured) | `4cbd74855` | `tos-api/src/aes/window.rs:3383@wind_create`; r3 340/344 equal; host `aes_window_create_work` 6/0 | `aes/gemwmlib.c:1377-1380` |
| A36 | only referenced TEDINFO/ICONBLK/BITBLK relocated | DONE AT MAIN (host test) | `4cbd74855` | `tos-api/src/aes/resource.rs:1795@relocate_blob_core` (array-wise rows); host `aes_rsrc_substruct_arrays` 6/0; Pi 2026-12-21 Q13/Q14 (A35/A37 accepted: QED and TeraDesk resources intact) | `aes/gemrslib.c:798-805` |
| A38 | short-read blob relocated past its buffer | DONE AT MAIN (host test) | `4cbd74855` | `tos-api/src/aes/resource.rs:2192@rsrc_load` refuses a short blob; host `aes_rsrc_short_blob` 6/0, `aes_rsrc_tedinfo_txtlen` 3/0 | `aes/gemrslib.c:775-783` |
| A48 | `shel_write(SHW_RESCHNG)` | DONE AT MAIN (host test), with LEGACY02B-002 | tier 1 `11bee3504`; tier 2 = A106 `ba6194d50` (A106 PARKED by the owner 2026-12-21) | `tos-api/src/aes/shell.rs:495@shel_write`, consumer `tos-api/src/aes/shell.rs:679@sh_main_continue`; host `aes_shel_write_reschng` 3/0 | `aes/gemshlib.c:187-192,727` |
| A62 | AES process table half the GEMDOS table | DONE AT MAIN (host test) | `b6604917b` (stage 2 = A56 `83a403cd1`) | `tos-api/src/aes/pd.rs:64@KERNEL_CONTEXT`; host `aes_pd_by_slot` 4/0; QEMU `measurements/measurement-2026-09-20-a62/` (nesting 1-16) | `aes/gemaplib.c:54-63`, `aes/gempd.c:38-57` |
| A64 | file selector 3D pass half done | DONE AT MAIN (host test) | `237e35700` | `tos-api/src/aes/fsel.rs:245@fs_start`; in-crate `fsel::tests` 16/0; `measurements/measurement-2026-09-17-fsel/`; Pi 2026-12-21 Q13 (owner) | `aes/gemfslib.c:59-152,363-396` |
| A67 | 3D box types lose their border | DONE AT MAIN (host test) | `46c4301a2` (bevel refined by A95 `4ad58441f`) | `tos-api/src/aes/object.rs:3579@add_3d_effect`; host `aes_object_3d_box_border` 4/0; `measurements/measurement-2026-09-18-a67/` | `aes/gemoblib.c:220-283,663-667` |
| A71 | menu panel saves via `read_pixel` | DONE AT MAIN (host test) | `1794be822` (with A57) | `tos-api/src/aes/menu.rs:1109@open_box` → `tos-api/src/aes/gsxif.rs:528@bb_save`; no `read_pixel` save path left; host `aes_screen_buffer_save_under` 3/0; Pi 2026-12-21 Q6 (A57 accepted) | `aes/gemmnlib.c:208-223` |
| A72 | spec rot after A66/A67 | DONE AT MAIN (read) | `800781b49` | `docs/api/vdi/raster/_raster.md` correction A72; `docs/api/aes/object-form.md` and `docs/api/_discrepancies.md` D-092 corrections; erratum in `TASK/A64-STATUS-DONE.MD` | n/a (documentation) |
| A73 | three neighbours of the H02 fix | DONE AT MAIN (host test) | `0ec60038d` | `tos-api/src/aes/menu.rs:518@track_owned` (`OUTSIDE_STATE`), arm-time `MU_M1/M2`, `tos-api/src/aes/menu.rs:1928@menu_popup`; host `aes_a73_event_neighbours` 5/0 | `aes/gemmnlib.c:415-443`, `aes/geminput.c:568-587` |
| A76 | `Mfree` on an AES resource block → `EIMBA` | DONE AT MAIN (host test), with LEGACY02B-003 | `4513486c7` | `tos-api/src/gemdos/memory.rs:188@note_user_free` → `tos-api/src/aes/resource.rs:808@on_mfree`; in-crate `mfree_tests` 9/0 (Mfree → 0, `rsrc_free` after it → 0, no double free) | `aes/gemrslib.c:685-708,775` |
| A79 | `WF_COLOR`/`WF_DCOLOR` stored, never drawn | DONE AT MAIN (host test) | `c82896993` (the migration named `a46e5873b`, the `WF_NAME`/`WF_INFO` neighbour) | `tos-api/src/aes/window.rs:2469@gadget_ink` (`istop ? tcolor : bcolor`, drawn by the frame); host `aes_window_color_words` 9/0 | `aes/gemwmlib.c:382-397,1719-1734,1754-1755` |
| A82 | spec: `WF_NAME/INFO/COLOR` redraw one window | DONE AT MAIN (read) | `1e0f4e016` (the migration's hand-check rejected this correct match) | `docs/api/aes/window-graphics.md` "Redraw scope" and the four table rows marked A82 | `aes/gemwmlib.c:1754-1755,363-379` |
| A91 | app stands still while a drop-down is open | DONE AT MAIN (read: documentation ticket) | `7a250028e` (`docs/api/aes/event.md` deviation note); index row `edbce6d5b` | `docs/DEVIATIONS.md` row "An application waits in `evnt_multi` … while a drop-down menu is open" (sanctioned, ends with ACC03); `tos-api/src/aes/event.rs:161@menu_intercept` still inline, as documented | `aes/geminit.c:888`, `aes/gemctrl.c:427-486` |
| A93 | `WM_HSLID/VSLID` `msg[5..7]` | DONE AT MAIN (host test) | `1babcf9bb` | `tos-api/src/aes/window.rs:5843@intercept` (`put_rect` before the slider word); host `aes_window_slid_rect` 2/0 | `aes/gemctrl.c:196-197,305,314` |
| A95 | window frame against the Hatari Falcon reference | DONE AT MAIN (host test) | `4ad58441f` | host `aes_window_frame_reference` 6/0, `aes_window_open_oldtop` 7/0; `measurements/measurement-2026-09-20-a79/` reference images; Pi 2026-12-21 Q7 (owner) | `aes/gemoblib.c:220-283,735-757`, `aes/gemgraf.c:565-585` |
| A97 | `NEWDESK_TREE` raw EL0 read | DONE AT MAIN (host test) | `41247924a` | `tos-api/src/aes/window.rs:1396@draw_desk_tree` reads through `tos-api/src/aes/window.rs:1238@newdesk_owner`; in-crate `newdesk_owner_tests` 5/0 | `aes/gemwmlib.c:340-359` |
| A98 | slider repaint draws the arrows | DONE AT MAIN (host test) | `1babcf9bb` | `tos-api/src/aes/window.rs:3226@redraw_vslider` → `tos-api/src/aes/window.rs:3166@draw_vslide` only; host `aes_window_slider_subtree` 4/0 | `aes/gemwmlib.c:1690-1716,1754-1755`, `aes/gemoblib.c:959-977` |
| A100 | desktop drop-down box with an inner border | DONE AT MAIN (host test) | `1b3ce18cf`; carried into the EL0 desktop by DESK43 | `programs/desktop/src/menu.rs:757@ob_spec` (`0x00FF_1100`), AES side `tos-api/src/aes/menu.rs:865@rehilite` without frame repaint; host `aes_a100_a102_desk_menu_geometry` 10/0; Pi 2026-12-21 Q5 (A102 accepted) | `desk/desk_rsc.c:294`, `aes/gemmnlib.c:451-475` |
| A103 | submenu edge press, DISABLED item with submenu | DONE AT MAIN (host test) | `cf31f1d14` | `tos-api/src/aes/menu.rs:518@track_owned`; host `aes_a89_a92_menu_event_neighbours` 10/0 | `aes/gemmnlib.c:415-418,470-475,494-496` |
| A105 | frame remnants: info origin, name centring, `thumb_geom` | DONE AT MAIN (host test) | `cf31f1d14` | `tos-api/src/aes/window.rs:3014@thumb_geom`; host `aes_a105_frame_remnants` 10/0 | `aes/gemwmlib.c:154-157,470-471`, `aes/gemgraf.c:565-585` |
| A107 | window sweep for a nested `Pexec` child | DONE AT MAIN (host test) | `90671b304` | `tos-api/src/aes/mod.rs:46@PENDING_SWEEP` → `tos-api/src/aes/window.rs:4881@wm_new_for_slot`; host `aes_a96_zombie_windows` 6/0 | `aes/gemshlib.c:676-677` |
| A109 | drop-down entry 19 px, arrows without press feedback | DONE AT MAIN (host test) | `90671b304`; desktop half carried into the EL0 desktop by DESK43 | `programs/desktop/src/menu.rs:81@entry_h` (16 px cell), `tos-api/src/aes/window.rs:5260@arrow_change`, info line `programs/desktop/src/main.rs:3697@STINFOST`; host `aes_a100_a102_desk_menu_geometry` 10/0, `aes_a105_frame_remnants` 10/0 | `desk/desk_rsc.c:297-341`, `aes/gemctrl.c:272-284` |

**Counts:** DONE AT MAIN 42, OVERTAKEN 2 (A06, A28), STILL OPEN 0, UNCLEAR 0.

**Why the migration missed them.** As in part A. Its check looked for the cited files in a named commit. The window work
of September (A16, A22, A33, A34, A36, A38) and FIX-01..06 landed as one sweep commit, `4cbd74855`, which the check
rejected for each ticket. Nine tickets named only the commit that added their own receipt or a bulk docs commit (A05 `b307ed0cb`; A10 A11 A12 A23 `42ee3b925`; A13 A14 A15 A32 `feb76357f`), and A79's named `a46e5873b` was the `WF_NAME`/`WF_INFO` neighbour of `c82896993`. The hand-check rejected one correct match (A82, `1e0f4e016`, whose body names A82). The kernel desktop of A100/A109 moved to `programs/desktop` (DESK43).

## 2. Findings

### LEGACY02B-001: no AES table can pass tosdiff: `ap_private` and `ap_planes` differ in every case (S4, MEASURED)

- **Severity S4**: no wrong API value. **Verdict MEASURED**: all seven tables, 271 cases, this run.
- **Localization:** LOCALIZED: the comparison rule, the AES record's field descriptors in `tosdump/core/record.c`
  (`global[3..4]` is value class, compared WORD by WORD). Observed via every `runs/AES-*/tosdiff-EMUTOS-*.txt`.
- **What happens:** `appl_init` writes `ap_private` as one native 32-bit store at byte 6
  (`tos-api/src/aes/appl.rs:157@write`). On the m68k that leaves `global[3..4] = 0, 0x1143`, on AArch64 `0x1143, 0`. The
  dump header already records the word order (format 3, header bytes 20-23), and `docs/COMPATIBILITY.md` fixes "LONG over two
  WORDs, low word first" for `int_in`/`int_out`/`ptsin`/`ptsout`, but not for the AESGLOBAL. The descriptor reassembles
  only `ap_3resv` (address class). `global[10]` (`ap_planes`) is the device's plane count: 4 on the oracle's TT profile, 16
  or 32 on NewTOS (measured, A08). No NewTOS profile has 4 planes.
- **Failure scenario:** every AES comparison ends "N of N cases differ" (exit 1). A real AES regression is visible only
  when someone reads the per-cell output; no AES table can ever be EQUAL by the auditor's definition. Part B's verdicts
  had to be triaged by hand.
- **Input check:** n/a (no call arrives differently; `contrl`/`int_in`/`addr_in` equal in all records).
- **Spec status:** `docs/COMPATIBILITY.md`, AESGLOBAL exception: states the layout and the 4-byte fields, not the word
  order of a LONG within it.
- **Case that settles it:** the existing tables, once the descriptor treats `global[3..4]` as a LONG value cell
  reassembled by the header's word order and `global[10]` as a device parameter (or the AES oracle gets a 16-plane
  profile).
- **Retest:** all seven AES tables (method of this run).
- **Route:** researcher (comparison rule, COMPATIBILITY wording).

### LEGACY02B-002: stale comment says the shell loop ignores `gl_changerez` (S4, PLAUSIBLE)

- **Severity S4**: comment only. **Verdict PLAUSIBLE**: established by reading; no case measures a comment.
- **Localization:** LOCALIZED: `tos-api/src/aes/shell.rs:167@gl_changerez` (comment above the field, "Not yet consumed …
  the shell loop ignores it"). The code contradicts it: `tos-api/src/aes/shell.rs:679@sh_main_continue` ends the loop on
  `gl_changerez() != 0`, and A106 (`ba6194d50`) restarts the AES on it.
- **Failure scenario:** a reader of A48's code takes the restart path for missing.
- **Retest:** host `aes_shel_write_reschng`, `aes_a106_restart`.
- **Route:** developer.

### LEGACY02B-003: COMPATIBILITY and DEVIATIONS still describe A76's fixed defect (S4, PLAUSIBLE)

- **Severity S4**: documentation. **Verdict PLAUSIBLE** (read against host-tested behaviour; the EmuTOS side is
  unmeasured).
- **Where:** `docs/COMPATIBILITY.md` "Resource-block ownership (A76)" ("NewTOS's `Kind::Rsc` refusal in `usermem::free`
  (→ `EIMBA`) is accordingly a **defect**") and `docs/DEVIATIONS.md` row "`Mfree(ap_rscmem)` on the block `rsrc_load`
  returned" ("`usermem::free` refuses it with `EIMBA`", "not re-verified at main").
- **At main:** `Kind::Rsc` no longer exists in `tos-api/src`; `Mfree` frees the block like any other and tells the AES
  (`tos-api/src/gemdos/memory.rs:188@note_user_free`, `4513486c7`). In-crate `mfree_tests` 9/0 at `c1e3c6e8b`:
  `mfree_of_ap_rscmem_releases_the_blob_like_any_malloc_block`,
  `rsrc_free_after_the_apps_mfree_reports_zero_and_frees_no_pool_block`, and the others.
- **Failure scenario:** a developer chasing a TeraDesk `free_icons` problem reads a defect that is not there. By the
  project rule a fix removes its DEVIATIONS row.
- **Case that settles it (EmuTOS side):** see section 5, row A76.
- **Route:** researcher (DEVIATIONS/COMPATIBILITY upkeep).

No ticket in part B is STILL OPEN at `main`.

## 3. Open tickets in scope

All 44 are `PARKED (2026-11-11)`, reason "legacy, evidence unverified" (A79 with its own reopen line).

| Ticket | Re-measured here | Result |
|---|---|---|
| A05 A06 A07 A08 A09 | `aes-r1` (95 cases) against the pin; A08 also at `vdiplanes=32` | equal except the LEGACY02B-001 cells; `ap_planes` follows the device |
| A10 A11 A12 | `aes-r2-wind` (78) | equal except LEGACY02B-001 |
| A13 A14 A15 A23 A32 | `aes-r2b-rlist` (15) | equal except LEGACY02B-001 and A27's end-of-list words |
| A16 A22 A24 A33 A34 | `aes-r3-wind-state` (39) | equal except LEGACY02B-001 and A27's end-of-list words |
| A27 | the 11 end-of-list cases above | behaves as the sanctioned deviation says (NewTOS 0) |
| A28 A29 A36 A38 A48 A62 A64 A67 A71 A73 A76 A79 A93 A95 A97 A98 A100 A103 A105 A107 A109 | host tests named in the rows | all pass |
| A26 A72 A82 A91 | read (documentation tickets) | text present at `main` |

## 4. Coverage matrix

Status on the auditor's scale (EQUAL only through a passing tosdiff comparison; none of the AES tables can pass while
LEGACY02B-001 stands).

| Ticket | EmuTOS function | NewTOS function | Layer | Status | Cases / evidence |
|---|---|---|---|---|---|
| A05 | `wm_get` `WF_OWNER` | `wind_get` | AES window | DIFF: only LEGACY02B-001 cells | r1 167 |
| A06 | `crysbind` `APPL_INIT` | `appl_init` | AES appl | DIFF: only LEGACY02B-001 cells | r1 `global[2]` |
| A07 | same | `appl_init` / `write` | AES appl | DIFF: LEGACY02B-001 (its own cell, value equal) | r1 `global[3..4]` |
| A08 | same | `screen_planes` | AES appl | DIFF: LEGACY02B-001 (device parameter) | r1, r1 at 32 planes |
| A09 | same | `write` | AES appl | DIFF: only LEGACY02B-001 cells; address check passes | r1 `global[11..12]` |
| A10 | `wm_create` | `wind_create` | AES window | DIFF: only LEGACY02B-001 cells | r2-wind 131 154 170 |
| A11 | `wm_get` `WF_CXYWH` | `wind_get` | AES window | DIFF: only LEGACY02B-001 cells | r2-wind 230 |
| A12 | `wm_open` | `wind_open` | AES window | DIFF: only LEGACY02B-001 cells | r2-wind 253 |
| A13 | `w_owns`, `newrect` | `compute_rlist`, `subtract` | AES window | DIFF: only LEGACY02B-001 cells (+ A27 words) | r2b-rlist 15 |
| A14 | `wm_get` `WF_NEXTXYWH` | `rlist_owns` | AES window | DIFF: only LEGACY02B-001 cells | r2b-rlist, r3 253 |
| A15 | `w_owns` end | `rlist_owns` | AES window | ACCEPTED (A27 sanctioned) + LEGACY02B-001 | r2b-rlist 127 133 204 |
| A16 | `wm_close`/`draw_change` | `close_window` | AES window | DIFF: only LEGACY02B-001 cells | r3 301-335 |
| A22 | `draw_change` `everyobj` | `border_pieces` | AES window | DIFF: only LEGACY02B-001 cells (+ A27 words) | r3 431-603 |
| A23 | (analysis) | the FIX chain | AES window | DIFF: only LEGACY02B-001 cells (+ A27 words) | r2b-rlist, r3 |
| A24 | `wm_get` cursor per window | `rnext` | AES window | DIFF: only LEGACY02B-001 cells (+ A27 words) | r3 253 261 280 |
| A26 | n/a | `tosdump/cases/ERRATA.md` | doc | UNMEASURED: documentation | — |
| A27 | `xif` | dispatcher zeroed `int_out` | AES dispatch | ACCEPTED (COMPATIBILITY, DEVIATIONS) + LEGACY02B-001 | 11 end-of-list cases; `aes_intout_underwrite` |
| A28 | `sh_ldapp` reset, `deskmain` epilog | `pd::register`, desktop epilog | AES shell / desktop | UNMEASURED: no dumper | `aes_launch_boundary_reset` |
| A29 | `ap_exit` | `pd::close` | AES appl | UNMEASURED: no dumper | `aes_app_return_descriptor` |
| A32 | `DROP_SHADOW_SIZE` | `DROP_SHADOW_SIZE` | AES window | DIFF: only LEGACY02B-001 cells | r2b-rlist |
| A33 | `wm_delete` | `wind_delete` | AES window | DIFF: only LEGACY02B-001 cells | r3 340 344 |
| A34 | `wm_create` | `wind_create` | AES window | DIFF: only LEGACY02B-001 cells | r3 340 344 |
| A36 | `rs_readit` `fix_nptrs` | `relocate_blob_core` | AES resource | UNMEASURED: no dumper with a resource file | `aes_rsrc_substruct_arrays` |
| A38 | `rs_readit` short read | `rsrc_load` | AES resource | UNMEASURED: no dumper | `aes_rsrc_short_blob` |
| A48 | `sh_write` `SHW_RESCHNG` | `shel_write` | AES shell | UNMEASURED: would restart the AES under the dumper | `aes_shel_write_reschng` |
| A62 | `ap_init`, `fpdnm` | `pd::open`, `KERNEL_CONTEXT` | AES appl | UNMEASURED: no dumper (needs `Pexec` nesting) | `aes_pd_by_slot` |
| A64 | `fs_start`, `fs_format` | `fs_start` | AES fsel | UNMEASURED: pixels, no dumper | `fsel::tests` |
| A67 | `just_draw`, `add_3d_effect` | `add_3d_effect` | AES object | UNMEASURED: pixels | `aes_object_3d_box_border` |
| A71 | `menu_sr` | `open_box`/`bb_save` | AES menu | UNMEASURED: interactive | `aes_screen_buffer_save_under` |
| A72 | n/a | spec text | doc | UNMEASURED: documentation | — |
| A73 | `mn_do`, `amouse`, `popup_track` | `track_owned`, `evnt_multi`, `menu_popup` | AES menu/event | UNMEASURED: interactive | `aes_a73_event_neighbours` |
| A76 | `rs_free`, `xmfree` | `on_mfree`, `Mfree` | AES resource / GEMDOS | UNMEASURED: no dumper; LEGACY02B-003 | `mfree_tests` |
| A79 | `w_setcolor`, `wm_set` `WF_COLOR` | `gadget_ink` | AES window | UNMEASURED: pixels | `aes_window_color_words` |
| A82 | n/a | spec text | doc | UNMEASURED: documentation | — |
| A91 | `ctlmgr` process | `menu_intercept` | AES event | UNMEASURED: documented deviation, interactive | DEVIATIONS row |
| A93 | `hctl_window` | `intercept` | AES window | UNMEASURED: needs a mouse drag | `aes_window_slid_rect` |
| A95 | `add_3d_effect`, `gr_just` | frame drawing | AES window | UNMEASURED: pixels (Hatari reference images only) | `aes_window_frame_reference` |
| A97 | `w_drawdesk` | `draw_desk_tree` | AES window | UNMEASURED: no dumper | `newdesk_owner_tests` |
| A98 | `w_cpwalk` `W_?SLIDE` | `redraw_vslider` | AES window | UNMEASURED: pixels | `aes_window_slider_subtree` |
| A100 | `desk_rsc` box, `mn_do` | desktop `build_menu`, `rehilite` | desktop / AES menu | UNMEASURED: no EmuDesk dumper | `aes_a100_a102_desk_menu_geometry` |
| A103 | `mn_do` submenu | `track_owned` | AES menu | UNMEASURED: interactive | `aes_a89_a92_menu_event_neighbours` |
| A105 | `gl_asamp`, `gr_just` | frame, `thumb_geom` | AES window | UNMEASURED: pixels | `aes_a105_frame_remnants` |
| A107 | `sh_ldapp` `wm_new` | `wm_new_for_slot` | AES shell/window | UNMEASURED: needs a `Pexec` child | `aes_a96_zombie_windows` |
| A109 | `desk_rsc` cells, `hctl_window` arrows | desktop `entry_h`, `arrow_change` | desktop / AES window | UNMEASURED: interactive | `aes_a100_a102_desk_menu_geometry`, `aes_a105_frame_remnants` |

equal = 0, accepted = 2 (A15, A27), diff = 17 (all of them LEGACY02B-001's cells only, with A27's sanctioned words
beside), unmeasured = 25, of 44. Bug density: 0 CONFIRMED bugs ÷ 19 tickets measured by tosdiff = 0.

## 5. New cases

None added. Proposed rows (no dumper can run them today: DUMPAES has no resource file and no second process):

| Ticket | Case | Calls | Expect (EmuTOS) | Rule |
|---|---|---|---|---|
| A76 | `Mfree` on the resource block | `rsrc_load("T.RSC")`, `Mfree(global ap_rscmem)`, `rsrc_free()` | `Mfree` 0; `rsrc_free` `int_out[0] = 0` (`aes/gemrslib.c:685-708`) | exact |
| A36 | unreferenced BITBLK relocated | `rsrc_load` a file whose BITBLK hangs only off the free-image table; `rsrc_gaddr(R_IMAGEDATA, 0)` → read `bi_pdata` | an address inside the loaded block (`aes/gemrslib.c:803`) | relational (pointer within `ap_rscmem` .. `+ ap_rsclen`) |
| A38 | short resource file | `rsrc_load` a file whose header declares more than the file holds | `int_out[0] = 0`, no write (`aes/gemrslib.c:781-783`) | exact |
| A62 | `appl_init` at nesting depth 9 | 9 nested `Pexec` children, each `appl_init` | `ap_id` 0 at every depth (`aes/gemaplib.c:54-63`) | exact |

## 6. Measured vs. open

Measured in this run: oracle canary (tt, falcontc); the seven AES tables at `c1e3c6e8b` against the pinned oracle
(271 cases; the only differing cells are LEGACY02B-001's, A27's sanctioned end-of-list words and m06 case 119); `aes-r1` at
`vdiplanes=32`; host tests: 32 integration binaries 378/0/0 and the in-crate modules `fsel::tests`, `mfree_tests`,
`newdesk_owner_tests`, `init::tests` 31/0.

Reasoned (read) from the code at `c1e3c6e8b` against the EmuTOS source, plus committed runs at older commits: every
UNMEASURED row of section 4.

Open: LEGACY02B-001 to LEGACY02B-003; the EmuTOS side of the 25 UNMEASURED rows (section 5 for four of them); the Real-Pi
items below.

## 7. Real-Pi list

Receipts left these visual checks open; the 2026-12-21 session covered some of them by the owner's word only, so all are
listed:

1. A64, A67: file selector 3D look at 1920x1080 (Q13 only "labels intact").
2. A73: menu stays open in `OUTSIDE_STATE` with a real mouse, a press outside cancels; `menu_popup` in TeraDesk.
3. A76: TeraDesk Quit after icons loaded (`free_icons` → `Mfree`): no error, no residue.
4. A79: an application that colours its window gadgets (`WF_COLOR`) shows the colours.
5. A95, A105: window frame (bevel, glyph cells, info-line origin) at 1920x1080 against the Hatari Falcon images.
6. A97, A107: TeraDesk → QED → QED ends without `wind_close`: no foreign frame, TeraDesk's desktop tree intact (Q12 covered only the desktop-launch path, A96).
7. A100, A109: desktop drop-down box with its outer border and 16-px entries (Q5, owner); scroll arrow shows SELECTED while held (real mouse).
8. A93, A98: dragging an elevator in QED: the arrows do not flicker.
9. A28, A29, A62: QED and TeraDesk start and quit repeatedly from NEWDESK and from TeraDesk; menus answer after the return (Q14(d), owner).
10. A32: overlapping windows with the 2-px shadow at 1920x1080 (Q7, owner).

## 8. Acceptable deviations

- **Unwritten AES result words read 0** (A15, A27): `docs/COMPATIBILITY.md` ("An AES handler that writes fewer than
  `OUT_LEN` words delivers 0") and the `docs/DEVIATIONS.md` row. Measured: in all 11 end-of-list cases NewTOS returns 0
  where EmuTOS returns stack residue, and `int_out[3..4]` (w/h) are equal.
- **The application does not run while a drop-down is open** (A91): `docs/DEVIATIONS.md` row (sanctioned, ends with ACC03),
  `docs/api/aes/event.md`. Not measured (interactive); the inline `menu_intercept` is at `main` as recorded.
- **`ap_planes` = the device's plane count** (A08): 16/32 on the Pi against 4 on the TT profile is a device parameter
  (Shifter/TT video has no Pi equivalent). It counts towards LEGACY02B-001 only because no rule says so.

## 9. Out-of-scope observations

- m06 case 119 (`objc_sysvar` set `ACTBUTCOL` to colour 20): `int_out[0]` EmuTOS 0, NewTOS 1; the case comment names the colour count (16 vs more) as the reason; not chased.
- The migration of 2026-11-11 rejected the one-commit sweep `4cbd74855` for six tickets although it touches `tos-api/src/aes/window.rs` and `resource.rs`; route tool/researcher if the check is reused.
- `docs/analysis/unfinished-tickets-review-2026-10-17.md` (dated snapshot) cites line numbers in `window.rs` and `pd.rs` that have moved since; history, no action.
- A97's premise (per-process `TTBR0`) changed with ARCH03 stage 1 (`c6280342e`, one shared address space); the owner-slot read is still in place and still tested.

## 10. Cleanup

- No product code on the branch `audit-legacy02-b`; no probe was built and nothing was written into the frozen tree
  (its `git status` empty). No `AUDIT:` marker exists.
- No Hatari disk clone was made (no disk profile used). The QEMU card clones lived in the agent scratch.
- No card, no Pi, no ticket state touched.
