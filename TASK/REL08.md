# REL08 — Release NewTOS 0.8

Status: OPEN (2026-12-25) | Priority: P2

Type: developer, tester, then the owner at the Pi. Owner decision 2026-12-25: the next release is 0.8, and this ticket collects
what is missing for it. Model: TASK/REL072.md; package script `tools/release/package-release.sh`.

## Facts

- `docs/release/v0.8/README.TXT` and `docs/release/v0.8/LIESMICH.TXT` are on `main` (TASK/CPANEL08.md, `a26a26c9a`) and name
  only the Control Panel as new.
- The full list of what is missing, with candidate news and their tickets, is in `TASK/CPANEL08-STATUS-UNFINISHED.MD`, section
  "What the release itself must still add".
- Release texts are split by layer (owner 2026-11-07): README and LIESMICH hold the operating system and the SDK, changes of a
  program go into its own `CHANGES.TXT`.
- Unlike 0.7.2, the kernel changed in many places since the last release (sound, 32 planes, BIOS and XBIOS), so the shortcut
  "same kernel, no run from the ZIP" of 0.7.2 does not apply.

## Work

1. News since 0.7.2 in section 4 of README and LIESMICH, same content in both, each entry backed by a landed ticket.
2. Section 5 "No printing, no serial port": state precisely what works. The Control Panel offers "Serial console", and AUX input
   reads the Pi's UART while AUX output is discarded (`measurements/measurement-2026-12-25-cpanel08/RUNINFO.TXT`).
3. Program notes for zView (TASK/ZVIEW06.md) and TeraDesk (TASK/V69.md) in the folder `apps` of the 0.8 texts.
4. TESTING, TESTANLEITUNG, FEEDBACK and FEEDBACK-EN for 0.8; the "please try" list covers the Control Panel, the resolution and sound.
5. Workspace version 0.8.0 at its one source and both lock files; versions visible to TOS programs stay unchanged.
6. The package, compared with the published 0.7.2 ZIP, with the name changes listed in the receipt of TASK/CPANEL08.md.

## Acceptance

- The owner has approved the texts.
- The packager's checks all pass; host tests are at the baseline of `docs/STATUS.md`; both boards build and boot.
- The packaged card folder boots in QEMU raspi4b to the desktop and shows version 0.8.
- The owner has run the card made from the ZIP on the real Pi 4: everyday use, Control Panel, sound.

## Limits

No tag, no GitHub release and no message to the testers before the owner's explicit go. The card is written only when the owner says so.

## Start

Waits for the owner's word on whether anything else is to go into 0.8 first.
