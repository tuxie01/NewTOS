# CPANEL04 — receipt (developer): Control Panel step 2, settings, saving, pages Memory and SD card

Role: developer
Agent: agent-a3e02f7a4353d9885
Agent: agent-a57969ab4bff42dab

Date 2026-12-22. Branch `cpanel04` from `main` @ `47f821f82`. Spec: `docs/analysis/control-panel-design-2026-12-22.md` sections 3, 4.2,
5.2 to 5.4, 6, 7, 9 and 10 (CP2); `TASK/SYSINFO02.md`; `docs/api/gemdos/154-ssystem.md` modes 2005 to 2012. SDK C only: no
Rust file, no kernel change. No code from COPS.

## Changes

- `sdk/cpanel/core/model.c`, `sdk/cpanel/core/model.h` (new): start-file values, unsaved choices, Undo, Save, status line, save question.
- `sdk/cpanel/core/draw.c`, `sdk/cpanel/core/draw.h`: setting blocks, help box text, status line, Save, Undo. `sdk/cpanel/core/panel.c`:
  clicks, alerts, closing. `sdk/cpanel/core/page.h`: setting ids, `unit`, `alert_choice` (short forms). `sdk/cpanel/core/text.c`: `cp_kib`.
- `sdk/cpanel/pages/pg_memory.c`, `sdk/cpanel/pages/pg_sdcard.c` (new): labels and help texts word for word from the design.
- `sdk/cpanel/platform/newtos/startfile.c` (new): `plat_load`, `plat_save`. `sdk/cpanel/platform/newtos/plat_newtos.c`: running values and three
  information lines. `sdk/cpanel/platform/tos/plat_tos.c`: no settings.
- `sdk/cpanel/platform/newtos/cmdline.h`, `sdk/cpanel/tests/cmdline-host.c`: moved from `sdk/examples`; only comments, the include
  guard and the test's name changed. `sdk/examples/sysacc.c`: the include path and two comments.
- `sdk/cpanel/tests/startfile-host.c` (new), `sdk/cpanel/tests/cpanel-host.c`, `sdk/run-host-tests.sh`.
- Path cites of the moved files (the pre-commit check demands them): the design, `TASK/CPANEL01.md`, `TASK/CPANEL04.md`,
  `TASK/SYSINFO03.md`, `TASK/SYSINFO03-STATUS-UNFINISHED.MD`, `TASK/SYSINFO02-STATUS-DONE.MD` (this one also translated from
  German, as the language rule asks for a touched file).

## Decisions the design leaves open

1. **A file value without a button** (design section 3: "shows the value beside the name") reads `Now: 32 MB, next: 12 MB`.
   The word `next:` is not in the approved wording. **To be confirmed by the owner.**
2. **Raster** (positions replaced by the rework below). With the button line exactly 16 pixels below the name, the buttons' 3D edge cut the descenders of the name
   (seen in run `s1`). The button line is now 19 below it; block positions (32, 80, 128) are unchanged. On the SD card
   page "Data lines in use" stands at y 167, directly above the help box (184). No wording was shortened.
3. **The start file is read again** at Save, at Undo and on opening, because another program can change it while the panel
   is open. Unsaved choices stay, everything else follows the file.
4. **Save in the closing question saves at once**, without the second question that lists the changes ("one confirming alert").
5. **Unreadable or 4 KB file:** no button selected, choices and Save disabled, the status line gives the reason; a name still
   shows its help. No alert, because the design lists none.
6. Save without a change does nothing. On the System page the line "Takes effect ..." is absent, as in the sketch; the
   other status texts appear there too.
7. After a failed rename the old text is kept in memory, so saving again restores it with all its tokens.
8. Settings of later pages keep their value. The token rules of `cl_merge` apply to them as before: an invalid or
   default-valued managed token, for example `vdiplanes=24`, is dropped on saving, as System Info does.

## Checks

- `sdk/run-host-tests.sh`: 40 passed, 0 failed, 0 skipped. `cmdline-host` 134 checks, `cpanel-host` 2544, `startfile-host` 915.
  Checked there: every line of the save question for every choice, of the failure alerts and of the "4 KB" alert is at most
  30 characters. The two alerts written directly in `sdk/cpanel/core/panel.c` were read, not tested.
- `make -C sdk/cpanel`: no warning with `-Wall -Wextra`. Core, pages and `sdk/cpanel/platform/tos` compile and link with the m68k
  cross gcc for 68000 and `-mcpu=5475` without a warning; not run.
- System Info: `SYSACC.NAC` built before and after the move is byte-identical (sha256 below).
- `cargo xtask test`: 2658 passed, 0 failed, 7 ignored. `cargo xtask build --release`: `qemu-virt` OK, `rpi4` OK. Clippy: not
  run, no Rust file touched, 0 new.
- host_clang: Apple clang version 21.0.0 (clang-2100.5.3.3).

## Smoke boot (QEMU raspi4b, 640x480, 16 planes, mouse injector, EmuDESK; screendumps looked at)

| Run | Start file | Seen |
|---|---|---|
| `s1` | foreign tokens, `cpuclk=firmware`, `bcache=12288`, `vdiplanes=32`, `input=aes`, CR LF | all pages and five help texts; four choices over two pages; question, save, Undo; closing question with Save; reopened with the saved choices |
| `s2` | the file saved by `s1`, also given as kernel command line | "Now" shows Strict, Test, Compatibility, 8 MB, 10 %, 1-bit; Off saved |
| `s3` | none, kernel with `bcache=0` | "defaults apply"; share `-`; "Saved."; file is `bcachepct=25`, no backup |
| `s4` | 4096 bytes | "saving is off", buttons grey, help still shown, file unchanged |
| `s5` | read-only | "Deleting ... failed (GEMDOS error -36)"; file unchanged; closing question: Cancel, then Discard; reopened with the file's values |

`s1` after both saves: `console=tty1 cpuclk=firmware bcache=8192 x=y vdiplanes=32 serial=on input=aes memprot=strict asid=tiny
emmc=compat bcachepct=10` and CR LF; the backup is the file of the first save. `s1` ran before the 3-pixel shift of decision 2,
`s2` to `s5` with the final build. No exception in the serial logs.

Not seen on a screen: the pages at 32 planes and 640x400, TeraDesk and QED, unsaved choices across a program change, the
other failure alerts, "cannot be read".

## Tester handoff

- Host: `sdk/run-host-tests.sh`, `cargo xtask test`. Card and drive: the method directory of
  `measurements/measurement-2026-12-22-cpanel03-retest/`, plus `CMDLINE.TXT` on the card. The kernel takes its arguments from
  `-append`, so for "read back" give the saved text there.
- (The y values are replaced by the rework below.) Work area starts at x 4, y 82. Click points: topics x 80, y 106, 138, 170; names x 184, y 122, 170, 218; button lines y 141,
  189, 237; Save 188, Undo 284, Close 580, each y 423. Memory: Off 188, On 248, Strict 320 or Test 356. SD card: Fast 248,
  Compatibility 412; cache 188, 256, 332, 412, 492; share 188, 256, 328, 400.
- Expected: each choice in the file as in the table of design section 5.3, defaults without a token; foreign tokens in order;
  `CMDLINE.BAK` equal to the file before the save; every help text complete.
- Also worth a run: a choice left unsaved while a program starts and ends (it must still be there), and the file changed by
  QED while the panel is open.
- Real Pi 4 only: a real cold start with the saved file (design step CP5).
- Files, gitignored, 6.2 GB, in directory agent-a3e02f7a4353d9885 under target-agents: `m/*.actions`, `run/s1` to `run/s5`. sha256:
  `CPANEL.NAC` f5162123ac12f63ccbeb58a20e472a31d87460fd4ccfcc5d52ac88619de1a07f; `SYSACC.NAC`
  085cc27e652d6ecf8f5b7c038f42ee40ffac78621b02d7e2deadfab626a253b6; card manifests: `optional_missing none`.

## Proposed STATUS line

2026-12-22: Control Panel step 2 (CPANEL04): pages Memory and SD card, help box, Save, Undo and closing question. The start
file keeps foreign tokens and the settings of pages still to come; the old file is `C:\CMDLINE.BAK`. System Info unchanged.

## Out-of-scope observations

None.

## Rework after the tester's FAIL (developer `agent-a57969ab4bff42dab`, 2026-12-22, test run `bb3081935`)

**Finding:** descenders and commas stood in the pixel row directly above button frames. **Change:** positions only, no behaviour.

- `sdk/cpanel/core/draw.c`: setting blocks at y 24, 72, 120; button line 21 below the name (16 text, 2 free, 3 edge); last information
  line at least 4 above the help box ("Data lines in use" at 164); help box 184 to 308, its lines centred (first at 190); status line at 310.
  All numbers are the lead's, no element was moved from them. The page tables needed no change. Pages without a setting (System) start
  at 24 too, because they share the first block's position.
- `docs/analysis/control-panel-design-2026-12-22.md` section 6: raster table, distance rule, Display paragraph (72 to 120). The edge is given
  as 3 (2 of the 3D edge, 1 outline), as drawn; the table said 2.
- `sdk/cpanel/tests/cpanel-host.c`, `frames_keep_distance`: at least 2 free pixels between each frame and every text cell or other frame,
  for each page with all topics listed; also inside the help box. `sdk/run-host-tests.sh`: its description.

**Checks.** `sdk/run-host-tests.sh` 40 passed, 0 failed, 0 skipped (`cpanel-host` 3311 checks). On a scratch copy the new check fails with the button
line 2 rows higher (21 pairs) and with the status line at 309 (3 pairs). `make -C sdk/cpanel clean newtos`: no warning. `cargo xtask test` 2658 passed,
0 failed, 7 ignored. `cargo xtask build --release`: `qemu-virt` OK, `rpi4` OK. Clippy not run, no Rust file touched, 0 new.

**Measured** on 25 dumps, QEMU raspi4b, 640x480, pointer parked outside the window (script rows.py in the scratch directory: free pixels on all four sides of every frame, and
inside the help box). Smallest value 2, no frame below 2; 0 exceptions in the serial logs. All three pages, five help texts. Free rows:

| Place | Free rows |
|---|---|
| "y" of "Memory protection" above "Off"; "p" of "Address-space IDs" above "On" | 2; 2 |
| comma of "Now: 32 MB, next: 12 MB" above "32 MB"; of "Now: 5 %, next: 7 %" above "50 %" | 2; 2 |
| other names and values above their buttons | 4 |
| buttons of "Cache share" to "Data lines in use"; that line to the help box | 6; 6 |
| help box, first line below the upper frame; seventh line above the lower frame | 7; 5 |
| help box to the status line | 4 |
| status line above Save, Undo, Close: "y" of "Not saved yet.", "No C:\CMDLINE.TXT yet:"; "Takes effect ..." | 4; 4; 6 |
| Save, Undo, Close to the lower window border | 4 |

Runs: `d` (start file `bcache=12288 x=y bcachepct=7`: both "next:" cases, unsaved choice), `n` (no file, then saved), `d32` (as `d`, 32 planes).
The dump with the save question over the window (`n/04-alert`) was not measured.

**Tester handoff.** x values as above; new y: names 114, 162, 210; button lines 135, 183, 231; topics and Save, Undo, Close unchanged. Repeat the
tester's contact check on all pages; the behaviour is unchanged.

**Open, for step CP3 (not caused by this change, not visible with three topics):** the raster has no room for the sixth topic. Its button (y 176)
with its frame covers x 5 to 146 and y 173 to 194, the help box begins at x 144, y 184: they overlap by 3 columns and 11 rows. The host test fails as
soon as six pages are listed. More than the allowed 2 pixels are needed. Proposal: topic buttons 128 wide (16 cells) instead of 136; "Input & console"
has 15 characters, 5 columns then stay free. Tried on a scratch copy with six topics: the distance checks pass.

Files, gitignored, 2.0 GB, in directory agent-a57969ab4bff42dab under target-agents (clone `inj` at `fef250432` for the injector kernel; scripts in m, `run/d`,
`run/n`, `run/d32`). sha256: `CPANEL.NAC` 64d8f801a91a12fbc28f1e591b27cab557bb08e5abdf854457fd350b3c7a3606; cards after the run: `d.sd` and `d32.sd`
7e7df43ce80792db9ac13730983786d23a4470bb9a108876b4bde905383bf73f, `n.sd` ae4abe3c49874d0cc3d22ecf52e18007594267f83fe981526157bd2a604c2c61; kernels: `d.img` and
`d32.img` 25891740eac30b85efa00e1f0eff790e87a110ff73970e41886639455306dbd0, `n.img` db83d195a117a4e55da9875edf66de782737856b28213bced7a8a2957e794ef1.
Card manifests: `optional_missing none`. host_clang: Apple clang version 21.0.0 (clang-2100.5.3.3).

Proposed STATUS line: as above, with "at least 2 free pixel rows between texts and frames, held by a host test".
