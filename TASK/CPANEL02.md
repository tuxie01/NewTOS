# CPANEL02 — Control Panel: choose the screen resolution, no editing of `config.txt`

Status: IMPLEMENTED (2026-12-22) | Priority: P2 | Commit: self | Missing: tester run (host, QEMU raspi4b); real Pi 4: a second resolution and back

Type: researcher (Track B), owner decision, developer, tester. Owner request 2026-12-22. Starts after the design of
TASK/CPANEL01.md is approved; the page belongs to its Display topic.

## Owner request 2026-12-22

An easy way to switch the resolution without having to edit `config.txt`. The panel changes the values in
`config.txt` itself, so that the framebuffer comes up at the new resolution; the restart this needs is accepted
(owner, same day). No runtime switch.

## Facts

- The firmware reads the HDMI mode from `config.txt` (`boot/rpi4/config.txt:15@hdmi_group`) at boot; the kernel asks
  the firmware for the geometry and renders at it (ADR-017 revision 2). No runtime switch exists, and ADR-017 rejects
  one because the VideoCore would only scale.
- TASK/X02.md (parked) describes the same wish: its way 1 (write `config.txt`, restart) is the one meant here.
- TASK/SYSINFO02.md fixed "`config.txt` is never touched". This ticket changes that for the resolution keys only.
- The Raspberry Pi documentation of the HDMI keys is not in `references/`; `references/rpi4-boot/` holds the boot, the
  overclocking and the mailbox pages only.
- The kernel can restart the board (`kernel/src/drivers/bcm2711/pm.rs:51@reboot`); whether a program can ask for it is
  open.

## Decided 2026-12-22 (ADR-017 revision 4)

Design: `docs/analysis/cpanel02-resolution-design-2026-12-22.md`; hardware page: `docs/hardware/config-txt-display.md`.
The owner chose the simple way: the panel writes the correct entries into `config.txt`, nothing more. No trial start,
no countdown, no marker file, no restart button, no kernel change. Sections 5 and 9 (M1) of the design do not apply.
The lead settles the rest:

1. Buttons 1920x1080, 1280x1024, 1280x720, 1024x768, 640x480 (design section 3; the owner did not object, a 16:10 mode
   can replace one later).
2. Editing rules: design section 6. The selected button follows the file, "Now:" the running size.
3. The choice joins the normal *Save*: same question with the list of changes, same status line. `CMDLINE.TXT` is
   written first, then `CONFIG.TXT`; each file only if its content changes. Backup `C:\CONFIG.BAK`, written before.
   The backup is the last configuration that ran (lead, 2026-12-22): an existing one is replaced only if the size in the
   present `CONFIG.TXT` equals the running size, or if the two cannot be compared; otherwise it stays, and the status line
   says so. Without a backup one is always written.
   A file of which fewer bytes are read than its size in the directory counts as unreadable (lead, 2026-12-22), also
   `CMDLINE.TXT`: nothing is written and no backup is touched. A file that really has 0 bytes is not an error.
4. Help text, instead of the one in design section 7:

```text
How many dots the screen shows. With fewer dots, text and
windows look larger.
Choose only a size your monitor can show.
Change it: if 1920 x 1080 looks too small.
Default: 1920 x 1080.
Risk: if the screen stays black, copy CONFIG.BAK over
CONFIG.TXT on another computer.
```

5. Alerts: REFUSED of design section 7, and "CONFIG.TXT could not be written" in the form of the failure alerts the panel
   has for `CMDLINE.TXT`. TRY, QUESTION, NOTKEPT and NOTRIAL fall away.

## Work

1. Researcher: done (`b44b4ec18`).
2. Developer: host-tested editor for the two keys, the setting on the Display page, saving. Then tester.

## Acceptance

- Host test: only the values of `hdmi_group` and `hdmi_mode` change, every other byte is kept, a backup is written first;
  every refusal of design section 6.2 leaves the file untouched; the shipped `boot/rpi4/config.txt` goes through all
  five modes and back to its original bytes.
- QEMU raspi4b: choose, save, read the files back; the page at 640x480 and 1920x1080 (QEMU does not evaluate
  `config.txt`).
- Real Pi 4 (owner): switch to a second resolution and back. (Trying a mode the monitor cannot show was dropped by the
  lead on 2026-12-23; the owner was told so and did not object. The behaviour stays undocumented.)

## Owner's report from the real Pi 4 (2026-12-22)

Panel `CPANEL.NAC` b5f0daae738796ca34aeb3f268887cfe1ad8e3c5051962995f98da9b178af20f (tested on 93b6f0d2e, landed in
`5726ea521`), kernel 4991649e8ac8892252a58b84468443cfbded45f1dd32274b29feda6169f5053b (of `b78fa68db`), in `C:\ACC` beside
System Info. In the owner's words:

- "das control panel funktioniert wunderbar aber das design sieht nicht toll aus" (the look: TASK/CPANEL09.md)
- on the resolution: "umgestellt ja und fbench durchlaufen lassen"
- on 32 planes: "32 läuft auch alles auch das cookie stimmt"

The resolution tried was 1280x720 (owner, same day). The files read back from the card are evaluated in
`measurements/measurement-2026-12-22-cpanel07/RUNINFO.TXT`.

Back to 1920x1080 was done as well, the picture came (owner 2026-12-23, TASK/CPANEL07.md).
