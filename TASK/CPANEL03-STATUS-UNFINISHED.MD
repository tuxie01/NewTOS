# CPANEL03 — receipt (developer): Control Panel step 1, window and System page

Role: developer
Agent: developer-a0574cae2f71b145b
Agent: agent-af6d9fbd4803d37ce

Date 2026-12-22. Branch `cpanel03` from `main` @ `ff2ec3724`. Spec: `docs/analysis/control-panel-design-2026-12-22.md`
sections 3 to 7.2 and 10 (CP1), `docs/api/aes/accessories.md` section 4, `docs/api/gemdos/154-ssystem.md` (mode 2019).
SDK C only: no Rust file, no kernel change. No AES defect found. No code from COPS. `sdk/examples/sysacc.c` unchanged.

## Changes

All new:

- `sdk/cpanel/core/panel.c`: menu entry, window, event loop. `sdk/cpanel/core/draw.c`, `sdk/cpanel/core/draw.h`: page listing and object tree.
  `sdk/cpanel/core/text.c`, `sdk/cpanel/core/text.h`: bounded text. `sdk/cpanel/core/page.h`: the page interface of design 5.2.
- `sdk/cpanel/pages/pg_system.c`: the System page (five lines and the intro text of design 7.2).
- `sdk/cpanel/platform/plat.h`: the platform interface of design 5.3. `sdk/cpanel/platform/std_info.c`: AES version, GEMDOS version, free
  memory by standard calls, used by both platforms. `sdk/cpanel/platform/newtos/plat_newtos.c`: adds the kernel line (Ssystem 2019).
  `sdk/cpanel/platform/tos/plat_tos.c`: the standard lines only.
- `sdk/cpanel/Makefile`: target `newtos` builds `CPANEL.NAC` (`make -C sdk/cpanel`).
- `sdk/cpanel/tests/cpanel-host.c`: host test, wired into `sdk/run-host-tests.sh`. `sdk/cpanel/tests/cpspawn.c`: GEM program that starts
  `C:\HELLO.NAP` with Pexec and leaves the windows of others alone (for the child-program case).

Also `sdk/.gitignore` (build output of `sdk/cpanel`).

## Differences from the design, and what is left out

- **The handle is not forgotten at `AC_CLOSE`** (design 4.2). `AC_CLOSE` arrives before the shell removes the windows, so a
  late `WM_REDRAW` could bring back a handle that is about to die. Instead `check_window` asks the AES
  (`wind_get(WF_OWNER)`: open, and owned by this accessory) each time the handle is used. This covers both cases the design
  names and also a program that calls `wind_new`. On an AES without `WF_OWNER` the handle is forgotten as designed.
- `Save`, `Undo` and the status line are absent: they have no function on a page without settings (TASK/CPANEL04.md). The
  settings functions in `sdk/cpanel/platform/plat.h` are declared, not defined, and nothing calls them.
- The free-memory lines show the largest free block, which is what `Mxalloc(-1)` answers.
- The Makefile has only the `newtos` target; `m68k` and `m5475` are step CP4.

## Checks

- `make -C sdk/cpanel`: no warning with `-Wall -Wextra`. The same core, pages and `sdk/cpanel/platform/tos` compiled and linked with
  the m68k cross gcc, 68000 and `-mcpu=5475`, no warning; not run.
- `sdk/run-host-tests.sh`: 39 passed, 0 failed, 0 skipped (`cpanel-host` is new: 199 checks).
- `cargo xtask test`: 2658 passed, 0 failed, 7 ignored.
- `cargo xtask build --release`: `rpi4` OK, `qemu-virt` OK. Clippy: no Rust file touched, not run, 0 new.
- host_clang: Apple clang version 21.0.0 (clang-2100.5.3.3).

## Smoke boot (QEMU raspi4b, 640x480, 16 planes, mouse injector; screendumps looked at)

| Run | Seen |
|---|---|
| `d2` EmuDESK | opened from the Desk menu; moved by the title; covered by a `C:\` window; topped by a click and redrawn; `AC_OPEN` while open keeps one window; closed with the closer; reopened at the moved position |
| `d4`, `d6` EmuDESK, QED | QED started with the panel open: the shell removes the window; opened again from QED's menu; QED ended with the panel open: window removed; opened again in EmuDESK, closed |
| `t3`, `t4` TeraDesk, QED | opened from TeraDesk; gone when TeraDesk starts QED; opened again from QED; gone when QED ends; opened again, moved, closed with `Close` |
| `s1`, `s2` `CPSPAWN.NAP`, `HELLO.NAP` | the child's window over the panel, moved, uncovered parts redrawn; the child ended: the panel **stays**, moves, is topped by `AC_OPEN`, closes; opened again; parent ended with it open; opened again in EmuDESK |

TeraDesk removes the panel itself: it calls `wind_new()` before and after a GEM child
(`sdk/apps/teradesk/startprg.c:133`, called at `:278` and `:337`). That is the program's doing, not an AES defect.
Runs `d2` to `t4` used a build before the last edit of `sdk/cpanel/core/draw.c` (upper-casing of the heading without `toupper`);
`s1` and `s2` used the final one. No exception in the serial logs of the runs.

Not seen on a screen: the two alerts of `open_window` (screen too small, no free window), the cursor keys (one page only,
so they have nothing to switch), 32 planes.

## Tester handoff

- Scripts, screendumps and logs: directory agent-a0574cae2f71b145b under target-agents (m: `card.sh`, `arm.sh`, `go.sh`,
  `*.actions`; run: `<run>-<n>.png`, `<run>-serial.log`), gitignored; 8.5 GB, clones `wt` and `inj`. The mouse drive is
  the SYSINFO03 method (`measurements/measurement-2026-12-22-sysinfo03/method/`) with `drag`, `click`, `dclick` added.
- Build first in the tested tree: gemlib, libm, compiler-rt, libshare and zview, as in the SYSINFO03 run.
- Card: `C:\ACC\CPANEL.NAC`, TeraDesk and QED (prebuilt in the main tree), `HELLO.NAP` (`sdk/templates/gem-hello`),
  `CPSPAWN.NAP` (`sdk/bin/newtos-cc -nap -Os -o CPSPAWN.NAP sdk/cpanel/tests/cpspawn.c`), `#Z` line per run.
- Expected: the table above on one build. In TeraDesk the panel is gone after a child; with `CPSPAWN` it stays.
- sha256: `CPANEL.NAC` dc719723d056a0e01c59fceec9a9d756ee293dd79fb15c914c9e0c1ab0dcef51, `CPSPAWN.NAP`
  15026f001423c211558844f72777468da55633ddab514d0b1280083a91edafbe.
- Real Pi 4 only: nothing in this step; the design's Pi run is step CP5.

## Proposed STATUS line

2026-12-22: Control Panel step 1 (CPANEL03): new accessory `sdk/cpanel` with one window beside the running program, topic
column and System page. First accessory window driven with the mouse on a booted system; no AES change was needed. Not on
the card yet (System Info stays until step CP3).

## Out-of-scope observations

- `docs/api/aes/accessories.md` section 9.4 says accessory windows are not driven; outdated once the tester run is in.
- (The help box touching the border, noted here before, is fixed by the rework below.)

## Rework after the tester's FAIL (developer `agent-af6d9fbd4803d37ce`, 2026-12-22, test run `d5c77a93d`, item k)

Finding: help box frame and `Close` outline lay directly on the window frame. Cause: the raster itself (help box ends at
624 of 624, the button's 3D edge and outline at 352 of 352). The lead changed the raster: work area 632 x 356.

- `sdk/cpanel/core/draw.c`: `WORK_W` 632, `WORK_H` 356; no object position changed. `sdk/cpanel/core/panel.c` needed no change, it
  takes the size from the tree.
- `sdk/cpanel/tests/cpanel-host.c`: new checks `frames_clear_of_border` (every button with its edge and every box at least 4 pixels
  from the work area's edge) and `window_fits` (outer window below the menu bar at 640x480 and 640x400). The second one
  uses the NewTOS border and menu-bar sizes as constants; the dump below confirms them.
- `docs/analysis/control-panel-design-2026-12-22.md` sections 3 and 6: the numbers, and the note on what was seen.
- `sdk/run-host-tests.sh`: comment only.

Smoke boot, QEMU raspi4b, 640x480, 16 planes, one run `r1` from EmuDESK (kernel: `ff2ec3724` plus input script, the branch
has no Rust change), screendumps looked at and measured in `r1-1open.png`:

| Point | Measured |
|---|---|
| help box to window border, right | 8 pixels (x 628 to 635; box frame 627, window frame 636) |
| `Close` to window border, below | 4 pixels (y 434 to 437; outline 433, window frame 438) |
| outer window | x 3 to 636, y 59 to 438: 634 x 380; menu bar: rows 0 to 18 |
| content against the tester's first dump of run a16 (a01-open), 624 x 352 pixels from the work area's corner | differs only in the mouse pointer and the commit hash of the kernel line |
| `r1-2moved.png`, `r1-4closed.png` | moved by the title; closed with `Close` |

640x400: 19 + 380 = 399 lines, so the window fits with one line to spare (computed from the measured sizes; the kernel was
not run at 640x400). The AES draws a 2-pixel shadow outside the window; of it the lowest line is cut there.

Checks: `sdk/run-host-tests.sh` 39 passed, 0 failed, 0 skipped; `make -C sdk/cpanel` no warning; `cargo xtask test` 2658 passed,
0 failed, 7 ignored; `cargo xtask build --release` `qemu-virt` OK, `rpi4` OK; clippy not run, no Rust file touched, 0 new.

Retest: item k as in the tester's run a16 (measurement-2026-12-22-cpanel03, on `main` in `d5c77a93d`), and
the drive scripts' coordinates: the window now opens at x 3, y 59 (before: x 7, y 61), `Close` is at x 540 to 619,
y 415 to 430.

Files, gitignored, in directory agent-a0574cae2f71b145b under target-agents (8.6 GB): m/r1.actions, run/r1-*.png, run/r1-serial.log.
sha256: `CPANEL.NAC` 2d898c182e7a34c7f04d50347a3e4b65009dff86a2cd7a31e2044ad1bd5d1493, bin/r1.img
ffadaf148f6ef4174b93e3531c8aa7d5cc596c11ecc98c8360089d36a7719111, run/r1-1open.png
1629d8a04524929c4bc6e79de606c0f84bec9cb3a1d456e99c628cb540a255c9; card manifest: `optional_missing none`;
host_clang: Apple clang version 21.0.0 (clang-2100.5.3.3).
