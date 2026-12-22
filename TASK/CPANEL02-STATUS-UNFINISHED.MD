# CPANEL02 — receipt (developer): Control Panel, choice of the screen resolution

Role: developer
Agent: agent-a623219af440e3aca

Date 2026-12-22. Branch `cpanel02` from `main` @ `833389035`. Spec: `TASK/CPANEL02.md` "Decided 2026-12-22"; ADR-017 revision 4;
`docs/analysis/cpanel02-resolution-design-2026-12-22.md` sections 3, 6, 7 (REFUSED); `docs/hardware/config-txt-display.md` sections 2 to 4.
SDK C and one comment in `boot/rpi4/config.txt`: no Rust file, no kernel change, no trial start, no restart.

## Changes

- `sdk/cpanel/platform/newtos/configtxt.c`, `sdk/cpanel/platform/newtos/configtxt.h` (new): the editor. `cf_parse` reads or refuses, `cf_merge` writes.
- `sdk/cpanel/platform/newtos/startfile.c`: one read and one replace routine for both files; `plat_load`, `plat_refusal` (new), `plat_save`.
  `sdk/cpanel/platform/newtos/startfile.h` (new): `resolution_in_file`.
- `sdk/cpanel/platform/newtos/plat_newtos.c`, `sdk/cpanel/platform/tos/plat_tos.c`, `sdk/cpanel/platform/plat.h`: the running size, `plat_refusal`.
- `sdk/cpanel/pages/pg_display.c`: the setting. `sdk/cpanel/core/page.h`, `sdk/cpanel/core/model.c`: value and text of a size, status line.
  `sdk/cpanel/core/draw.c`: spacing of a long button line. `sdk/cpanel/core/panel.c`: the refusal alert after a click.
- `sdk/cpanel/tests/configtxt-host.c` (new), `sdk/cpanel/tests/startfile-host.c`, `sdk/cpanel/tests/cpanel-host.c`, `sdk/run-host-tests.sh`, `sdk/cpanel/Makefile`.
- `boot/rpi4/config.txt`: the comment only. Both design documents: raster, status texts, shifted cites.

## To know: the button line did not fit at the usual spacing

The usual spacing (text and 3 characters, 16 pixels between) needs 512 pixels for the five buttons: x 160 to 672 in a work
area of 632. The words are unchanged; **a line that would pass the right edge of the help box now gets text and 2 characters
and 12 pixels between**: x 160 to 616, flush with Close, 6 pixels between the frames. No other line is affected; the limits
of the raster test are unchanged. If the lead prefers another form: four buttons at the usual spacing (without 1280x1024)
need 400 pixels.

## Decisions within the ticket

1. **When it refuses:** at the click on a size, so an impossible choice never stands beside others; checked again at Save,
   before either file is written. The other settings can still be saved. "next:" then reads `unknown`.
2. **Cases the rules of design section 6.2 do not name; all refused:** `hdmi_group:1`, `hdmi_mode:1` and any port form of the
   listed keys; blanks around the key or value, upper case, text behind the value, a value that is not 1 to 3 plain digits;
   a `[..]` line not spelled exactly as documented, until the next `[all]`; `[pi4]` after `[none]` without `[all]`; a control
   character (a CR without LF, NUL, Ctrl-Z; the alert says "a control character"); `include` in every section.
3. **No firmware files on C:** (`CONFIG.TXT`, `START4.ELF`, `KERNEL8.IMG`): the read-only line stays, as before. The standard QEMU
   image is such a card.
4. **A failed last rename** of `CONFIG.NEW` puts the old file back as `CONFIG.TXT`, because a start without that file is not
   documented. If that fails too, the alert names `CONFIG.OLD` and saving again restores the file. `CMDLINE.TXT` as before.
5. If `CMDLINE.TXT` was written and `CONFIG.TXT` then fails, the first stays saved and the resolution stays "Not saved yet".
6. **Texts that were not given:** `Saved. The old file is C:\CONFIG.BAK.`; `Saved. Old files: C:\CMDLINE.BAK and C:\CONFIG.BAK.`;
   `C:\CONFIG.TXT cannot be read. Nothing was changed.`; `C:\CONFIG.TXT is 4 KB or larger. Nothing was changed.`; after "next:"
   a size without a button, `automatic`, `not set`, `unknown`, `CEA <n>`, `DMT <n>`.
7. While `CMDLINE.TXT` cannot be read, saving is off as before, the resolution included.
8. Two old checks in `sdk/cpanel/tests/startfile-host.c` saved without any change and expected a write; they now change a setting first,
   because a file without a change is no longer written.

## Rework 2026-12-22: `CONFIG.BAK` is the last configuration that ran

Closes the open point of `8f4e46dac` (two saves without a restart left a size in the backup that was never tried). The lead
also confirmed the button line and the texts of decision 6. Changed: `sdk/cpanel/platform/newtos/startfile.c`,
`sdk/cpanel/platform/plat.h`, `sdk/cpanel/core/model.c`, both host tests, point 3 of the ticket, one row of the design.

- An existing backup is replaced only if the size in `CONFIG.TXT` equals the running size, or if no comparison is possible: the
  file names no size, or the system does not report one (the second case is mine, not in the decision).
- **New temporary name `C:\CONFIG.OLD`:** the backup can now be an older file, so it can no longer be what is put back after a
  failed last rename. The present file is renamed to `CONFIG.OLD`, not deleted, renamed back on a failure and deleted at the
  end. If putting back fails too, the alert names `CONFIG.OLD`. `CMDLINE.TXT` and its backup are handled as before.
- Status line when the backup stays: `Saved. C:\CONFIG.BAK keeps the last size that ran.`, also if `CMDLINE.TXT` was saved with it;
  `CMDLINE.BAK` is then not mentioned.
- QEMU, raspi4b, card with an older `CONFIG.BAK`, files read back, 0 exceptions. Run `two`, 1920x1080: 1280x720 saved, backup is the
  shipped file; 640x480 saved at once, backup still the shipped file, status line as above. Run `two2`, the same card started at
  640x480: 1024x768 saved, backup is the 640x480 file. sha256 after the run: two.sd
  75ccffa6cd705b34da78d8cda2f84f4015ca4cf70a3c84ce4c9e3f39e77adc23, two2.sd
  c238db8c35ed985bf4e8ca12f630a84c5af81f90e5ef9736268c350dee408e26.
- The smoke runs of the table below are from `8f4e46dac` and were not repeated. Expected with this commit, from the host test:
  after the second save of run `r` (640x480 with 32 planes) `CONFIG.BAK` is still the shipped file and the status line is the new
  one, because QEMU runs at 640x480 and the file said 1280x720; run `ro` reports "Renaming C:\CONFIG.TXT failed".

## Rework 2, 2026-12-22: a short read never leads to a rewritten file

From the tester's run (run of 2026-12-22 for this ticket, commit `8f04bbc6c` on `main`, not on this branch; card `ref_bad`, commit `0b7faf57a`).

- `sdk/cpanel/platform/newtos/startfile.c`, `read_file`: after `Fread`, `Fseek` to the end on the same handle gives the size the directory
  states; if it differs from the bytes read, or `Fseek` fails, the file is unreadable. Texts and behaviour are the existing ones:
  `CONFIG.TXT` the alert "cannot be read. Nothing was changed.", `CMDLINE.TXT` the status line "cannot be read: saving is off."
- Host test `test_short_read` in `sdk/cpanel/tests/startfile-host.c`, now with the panel's own `sdk/cpanel/core/model.c`: half the bytes, no
  bytes, and a failing `Fseek`; at opening and at Save; both files; nothing written, both backups as before; empty files still
  work. Without the comparison 48 checks fail.
- QEMU raspi4b, 640x480, 0 exceptions, screendumps looked at. The damage is the tester's (start cluster 0xFFF0 in the directory).
  `bad`, `CONFIG.TXT` damaged: "next: unknown", the alert at the click, the colour depth can be saved; the directory entry is as
  before (cluster fff0, 2856 bytes), no `CONFIG.BAK`. `badc`, `CMDLINE.TXT` damaged: "saving is off", choices and Save grey, no file
  changed. `ok`, undamaged: 1280x720 and 32 planes in one save, both files and both backups as expected.
- The stale cite in the design is corrected.
- sha256: bad.sd 192b28cb82274b764d7a1b49fa992302286b72e19e3781a38a67aaa6b12beb20, badc.sd
  028e476bb1e15f65eb16cfb9ab971f13679be837421c966ccf724255679c4170, ok.sd
  e0910db503a8c4e8d78c134e00ecb0b849742ec2d1f75ddc1f030becd67a36be (after the runs).

## Checks

- `sdk/run-host-tests.sh`: 41 passed, 0 failed, 0 skipped. `configtxt-host` 187 checks, `startfile-host` 5050, `cpanel-host` 7136. The
  shipped file goes through all five modes and back to its bytes, with LF and with CR LF. Four deliberate defects (usual
  spacing, no put-back, `CMDLINE.TXT` always written, unknown sections accepted) were each caught (tried on `8f4e46dac`).
- `make -C sdk/cpanel clean newtos`: no warning. Core, pages and `sdk/cpanel/platform/tos` link with the m68k cross gcc for 68000 and
  `-mcpu=5475`, no warning; not run.
- `cargo xtask test`: 2658 passed, 0 failed, 7 ignored. `cargo xtask build --release`: `qemu-virt` OK, `rpi4` OK (at `8f4e46dac`; no file of the kernel has changed since). Clippy not run, no
  Rust file touched, 0 new.
- host_clang: Apple clang version 21.0.0 (clang-2100.5.3.3).

## Smoke boot (QEMU raspi4b, mouse injector, EmuDESK; screendumps looked at, 0 exceptions)

The card has the shipped `config.txt` and placeholders for `START4.ELF` and `KERNEL8.IMG`; files read back with mtools.

| Run | Seen |
|---|---|
| `r`, 640x480 | help text, all five buttons, Save without a change does nothing; 1280x720 alone: only `hdmi_mode=85` differs, `CONFIG.BAK` is the shipped file, `CMDLINE.TXT` untouched and no `CMDLINE.BAK`; 640x480 with 32 planes: both files; reopened; back through the closing question: `CONFIG.TXT` is the shipped file again |
| `big`, 1920x1080 | the page, "Now: 1920 x 1080"; 640x480 saved |
| `ref`, `hdmi_mode:0=4` added | REFUSED with the key; the planes can be saved, `CONFIG.TXT` untouched |
| `ro`, `CONFIG.TXT` read-only | "Deleting C:\CONFIG.TXT failed (GEMDOS error -36)", file unchanged, the planes saved |
| `none`, no firmware files | the read-only line; the other pages |

Free pixels (rows.py of the CPANEL05 run): text above a frame 2, below 4, frame to frame 5, frame to border 4: as in CPANEL05.

## Tester handoff

- Host: `sdk/run-host-tests.sh`, `cargo xtask test`. QEMU: a card from `tools/mkcard.sh` with `boot/rpi4/config.txt` as `CONFIG.TXT` and any file as
  `START4.ELF` and `KERNEL8.IMG`; the standard image shows no buttons.
- Click points at 640x480 (at 1920x1080 add 640 and 300): Display 70,170; name "Resolution" 184,162; the five sizes y 183,
  x 208, 308, 404, 496, 584; Save 188,423.
- Expected: the table above, with the differences named in the rework section. QEMU does not evaluate `config.txt`, so "Now:" keeps the size QEMU was started with.
- Real Pi 4 only: the size after a restart, a second resolution and back, a mode the monitor cannot show.
- Not driven: 32 planes running, TeraDesk and QED, 640x400.
- Files, gitignored, in directory agent-a623219af440e3aca under target-agents (6.9 GB; wt 5.9 GB, inj 307 MB): m (scripts), run. sha256: `CPANEL.NAC`
  12d866017dd8dd946befbe7ac4d6a7f617e02952bfddf4f021f13e40e2ef331c (rework 2); cards after the run: r.sd
  4c2285295bcf291bb254f96281e81ea312fbd9f622e51d81a935a704d21fcdcf, big.sd
  081b897da6bec3770ae7d71079818ff47c36a91779e99d5de63f2cb065713da7.

## Proposed STATUS line

2026-12-22: Control Panel, resolution (CPANEL02): five sizes on the Display page; the panel writes `hdmi_group` and `hdmi_mode`
into `C:\CONFIG.TXT` with a backup, refuses a file it cannot judge, and the size applies at the next start. Real Pi open.

## Out-of-scope observations

- `docs/HARDWARE-PROFILE.md` and `docs/MEMORY.md` cite lines of `boot/rpi4/config.txt` without a symbol anchor.
