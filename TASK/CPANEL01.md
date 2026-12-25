# CPANEL01 — Control Panel: System Info grows into a desk accessory with one page per topic

Status: OBSOLETE (2026-12-25) | Priority: P2 | Reason: owner 2026-12-25: closed as done; design approved and all steps CPANEL02 to CPANEL09 finished; umbrella ticket without a fix commit, so accept cannot record it

Type: researcher (design), owner approval, developer, tester. Owner decision 2026-12-22.

## Owner decision 2026-12-22

More information for each switch is wanted, and one screen is too small for it. Use what exists now
(TASK/SYSINFO03.md is finished and landed first), then extend System Info into a Control Panel. COPS is the model; the
panel is our own program, not a port, and is to be portable to ColdFire and m68k if possible.

## Design approved 2026-12-22

The owner approved `docs/analysis/control-panel-design-2026-12-22.md` with its wording and all recommendations of section 2, among them: one AES
window, six topics (Processor added), System Info is replaced once the panel covers it, no restart button for now.
The steps are TASK/CPANEL03.md to TASK/CPANEL07.md.

## Facts

- `sdk/examples/sysacc.c` and `sdk/cpanel/platform/newtos/cmdline.h` show the running state and save nine start settings to
  `C:\cmdline.txt`. At 640x480 the dialog is full (receipt of SYSINFO03: 449 pixels high).
- COPS (https://github.com/freemint/cops, archived; GPL 2 or later) manages CPX modules in a main window. It calls
  `wdlg_*` (WDIALOG) and has m68k assembler in `cpx_bind.c`. Its README points to a newer version by the original
  author, not looked at yet. NewTOS is GPL 2 or later as well (`README.md`, section License).
- Existing CPX files are m68k code and do not run on NewTOS. LDG modules do load (`docs/sdk/10-ldg-modules.md`).
- An m68k cross compiler is installed for the oracle (`tools/oracle/oracle.env:12@ORACLE_CROSS_MINT`).

## Requirements

1. A list of topics and one page per topic. Proposed topics: System (read only), Display, Memory, SD card, Input and
   console.
2. Each setting has an explanation in plain words: what it does, when to change it, the default, what can go wrong.
   Labels never show the raw boot argument.
3. All functions of System Info after SYSINFO03 are kept: running value, value for the next start, the token and
   backup rules of TASK/SYSINFO02.md.
4. Each page is a separate source file behind one page interface. Pages are linked in at first; the interface is
   chosen so that pages can become loadable modules later. Loading is not part of this ticket.
5. Portable C: the panel core uses standard GEM calls only, no WDIALOG, no assembler, and is clean for 16-bit
   AES words, 32- and 64-bit pointers and both byte orders. Everything that exists only on NewTOS (`Ssystem` 2000 and
   up, `cmdline.txt`) sits behind a platform file; a page whose platform part is absent is not listed.
6. Usable at 640x480, 3D look as the rest of the AES.

## Work

1. Researcher: a dated design note under `docs/analysis/` (topic "control-panel-design") with the window or dialog form, the page
   interface, the split into core and platform, the wording of every explanation text, a sketch of each page at
   640x480, and what COPS does that is worth taking over (with source cites). It names which mechanism lets the
   accessory stay open beside a program, and what NewTOS's AES already supports for it.
2. Owner approves the design. No code before.
3. Developer, in steps the design proposes, one ticket per step.

## Acceptance (to be confirmed with the design)

- Every setting of System Info can be read, changed and saved as before; host tests of the token handling stay green.
- QEMU raspi4b: every page as a screendump at 640x480, nothing cut off.
- The core builds for m68k and for ColdFire with the cross compiler; the m68k build opens on the pinned oracle in
  Hatari and lists the pages that apply there.
- Real Pi 4: the owner opens the panel, changes a setting and finds it after the next cold start.

## Status history

- 2026-12-25: set to OBSOLETE by `cargo xtask set-status` (was "Status: OPEN (2026-12-22) | Priority: P2")
