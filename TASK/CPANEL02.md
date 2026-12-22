# CPANEL02 — Control Panel: choose the screen resolution, no editing of `config.txt`

Status: OPEN (2026-12-22) | Priority: P2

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

## Work

1. Researcher: fetch the official documentation of the HDMI keys, name the keys and values for a short list of
   modes with their source, say how the monitor's own modes can be read, and which part of ADR-017 needs an amendment.
2. Researcher: design of the way back when the monitor stays black: after a change the panel asks whether to keep the
   resolution, and without an answer the previous `config.txt` returns and the board restarts. Say what works from the
   accessory alone and what needs the kernel.
3. Owner decides mode list, way back and the ADR amendment. Then developer, then tester.

## Acceptance (to be confirmed with the design)

- Host test: only the resolution keys of `config.txt` change, every other line and comment is kept, a backup is
  written first.
- Real Pi 4: the owner switches between two resolutions from the panel; an unanswered question brings the old one
  back. QEMU does not evaluate `config.txt`.
