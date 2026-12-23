# CPANEL05 — receipt (developer): Control Panel step 3, pages Processor, Display, Input & console

Role: developer
Agent: agent-a05f0fe9633acf07d

Date 2026-12-22. Branch `cpanel05` from `main` @ `14d10aa8b`. Spec: `docs/analysis/control-panel-design-2026-12-22.md` sections 5.3, 6, 7, 9,
10 (CP3); `docs/api/gemdos/154-ssystem.md` modes 2000 to 2020; `docs/api/aes/application.md` (ap_planes). SDK C and one shell
script: no Rust file, no kernel change.

## Changes

- `sdk/cpanel/pages/pg_cpu.c`, `sdk/cpanel/pages/pg_display.c`, `sdk/cpanel/pages/pg_input.c` (new): labels and help texts word for word from
  the design. Every text fits; none was shortened.
- `sdk/cpanel/core/page.h`: four setting ids, seven line ids. `sdk/cpanel/core/panel.c`: six pages in the order of the design.
  `sdk/cpanel/core/draw.c`: topic buttons 128 wide; the state "Firmware (max denied)" of the CPU clock. `sdk/cpanel/core/text.c`: `cp_fix1`.
- `sdk/cpanel/platform/newtos/plat_newtos.c`: running values and lines from Ssystem 2000, 2001, 2003, 2004, 2013 to 2018, 2020 and
  ap_planes. `sdk/cpanel/platform/newtos/startfile.c`: the four settings in the start file. `sdk/cpanel/platform/plat.h`: `CP_RUN_DENIED`.
- `sdk/cpanel/tests/cpanel-host.c`, `sdk/cpanel/tests/startfile-host.c`: all six pages listed, limits unchanged; see Checks.
- `tools/make-sd-image.sh`: `C:\ACC\CPANEL.NAC` and `C:\CPANEL2.NAC` instead of `SYSACC.NAC` and `SYSACC2.NAC`; `CPANEL.NAC` in `sdk/cpanel` is a
  required prebuilt file (`make -C sdk/cpanel`).
- Docs: the design (raster table, column width), `README.md`, `docs/sdk/06-image-and-testing.md`, `docs/api/gemdos/154-ssystem.md`,
  `docs/api/aes/accessories.md` section 9.4, `docs/api/bios/_sysvars-contract.md`. `sdk/examples/sysacc.c` is unchanged.

## Decisions

1. The standard image carried System Info twice, to prove both search locations. That stays, so its Desk menu shows
   **two entries "Control Panel"**. `SD_ACC_ROOT_ONLY=1` installs one.
2. The Display page shows the resolution only; rows 88 to 119 are empty for `TASK/CPANEL02.md`, no button, no hint.
3. On an Atari TOS the page Display is not listed yet: resolution and planes by VDI calls belong to the platform work of
   `TASK/CPANEL06.md`, whose acceptance asks for that page.
4. Clock rates and the temperature have one decimal, as in System Info.

## Checks

- `sdk/run-host-tests.sh`: 40 passed, 0 failed, 0 skipped. New in it: the geometry checks over six pages, topic buttons, positions of the
  three pages, the free rows of the Display page, the refused maximum, the save question with the four new names, `cp_fix1`,
  and in the start file all four settings written, read back and removed again at their defaults.
- `make -C sdk/cpanel clean newtos`: no warning. Core, pages and `sdk/cpanel/platform/tos` compile and link with the m68k cross gcc,
  68000 and `-mcpu=5475`, no warning; not run.
- `cargo xtask test`: 2658 passed, 0 failed, 7 ignored. `cargo xtask build --release`: `qemu-virt` OK, `rpi4` OK. Clippy not run, no Rust
  file touched, 0 new.
- `tools/make-sd-image.sh`: image built, `optional_missing none`, no `SYSACC` in the manifest. Booted (raspi4b, 60 s): two
  accessories loaded, desktop up, MXPROBE PASS, no exception.
- host_clang: Apple clang version 21.0.0 (clang-2100.5.3.3).

## Smoke boot (QEMU raspi4b, mouse injector, EmuDESK; screendumps looked at, 0 exceptions)

| Run | Screen | Seen |
|---|---|---|
| `a` | 640x480, 16 planes | six pages, four new help texts; the four settings chosen, question, saved, set back, saved |
| `b` | 640x480, 32 planes, `cpuclk=firmware input=aes` | six pages; Now: Firmware-controlled, 32-plane true colour, mouse Off |
| `c` | 1920x1080, 16 planes | six pages; Resolution 1920 x 1080 |
| `d` | 1920x1080, 32 planes | six pages |

Run `a`, first save: `console=tty1 x=y memprot=strict cpuclk=firmware input=aes serial=on vdiplanes=32`; second save: the original text again.
CR LF kept, the backup is the file before each save. QEMU has no measured clock ("not available") and answers 700 MHz and 25 degrees.

Measured in run `a` (rows.py of the CPANEL04 retest): text above a frame 2, below 4, frame to frame 5 (sixth topic to help box), frame
to border 4. **Remark:** in the topic "Input & console" the "&" is a tall glyph; its top row lies directly under the light edge
line of its own button (1 row to the black outline). The label is centred by the AES; the distance rule of the design does
not cover a button's own label (tester, CPANEL04 retest).

## Tester handoff

- Host: `sdk/run-host-tests.sh`, `cargo xtask test`. Image: the build order of `docs/sdk/06-image-and-testing.md`, then `tools/make-sd-image.sh`.
- Click points at 640x480 (at 1920x1080 add 640 and 300): topics x 70, y 106 to 266 in steps of 32; names x 184, y 114, 162; button lines
  y 135, 183. CPU clock 240, 420. Colour depth 256, 456. On 184, Off 244. Save 188, Undo 284, Close 580, y 423.
  Desk entry: y 59 with one accessory on the card, 75 for the second.
- 1920x1080: `-global bcm2835-fb.xres=1920 -global bcm2835-fb.yres=1080`.
- Expected: the table of design section 5.3 for each setting; the serial console reads "Now: On" whenever the run has `serial=on`.
- Real Pi 4 only: measured clock, real temperature, "Firmware (max denied)", a cold start with the saved file (`TASK/CPANEL07.md`).
- Files, gitignored, in directory agent-a05f0fe9633acf07d under target-agents: m (scripts), run/a to run/d, run/std.sd. sha256: `CPANEL.NAC`
  dcd24e77913f2d34fcd12f505e5f542212d82980ae8b7de431c7b5731dee92e4; standard image std.sd 31eaff712c417f55c64d83cf9dfe310ba0e0a6ddc0ba6ec31991e49f19e5cb4a;
  card a.sd after the run c63bd03ace4d4787e437220bdd9ed5c6329bc1d42bb19509f078b2bb25ea9f44.

## Proposed STATUS line

2026-12-22: Control Panel step 3 (CPANEL05): pages Processor, Display and Input & console; all settings of System Info are now in
the Control Panel, and `CPANEL.NAC` replaces `SYSACC.NAC` on the standard image.

## Out-of-scope observations

- `tools/release/package-release.sh` still builds and packs `SYSACC.NAC`: the next release would ship System Info, not the Control Panel. (Changed since by TASK/CPANEL08.md.)
