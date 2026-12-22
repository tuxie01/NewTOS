# SYSINFO02 — receipt (DONE in QEMU, one open point): System Info, version 2

Date 2026-10-08 · base `desk-rebuild` `7615ed6` + this change (not committed)
· evidence: [measurement-2026-10-08-sysinfo2](../measurements/measurement-2026-10-08-sysinfo2/RUNINFO.TXT)
· ticket: [SYSINFO02](SYSINFO02.md) · predecessor: [SYSINFO01](SYSINFO01-STATUS-DONE.MD)

(Translated from German and the paths of the two moved files updated on 2026-12-22, CPANEL04; content unchanged.)

## Result

Below the machine values the accessory ` System Info` shows the group
**Settings**: eight rows (Memory protection, Address-space IDs, SD card mode,
CPU clock, Block cache, Cache share, Mouse while busy, Serial console), each with
**Running now** (Ssystem, the state in effect) and **Next start** (from
`C:\CMDLINE.TXT`, read the way the kernel reads its boot arguments). A click
on a next-start value opens a small list of choices (its own object tree, 3D,
a check mark at the current value, a highlight under the pointer); a click on
an entry chooses it, a click beside it cancels. The raw text of the file
appears nowhere. Buttons **Save** (write, the dialog stays open), **OK**
(close; unsaved changes are saved first), **Cancel** (close without saving);
before every write one `form_alert` question with the changes in words; the
note "Changes take effect after restart." is always visible.

Saving: tokens that are not managed stay in their order, managed ones are
replaced in place or removed, defaults are omitted, one line; backup
`C:\CMDLINE.BAK`, then `CMDLINE.NEW` → `Fdelete` → `Frename`. `config.txt`
untouched. Toolchain only, no kernel code.

## Files

* `sdk/examples/sysacc.c` — dialog version 2, list of choices, saving
* `sdk/cpanel/platform/newtos/cmdline.h` (new) — parse + merge, pure byte logic
* `sdk/cpanel/tests/cmdline-host.c` (new) — host test, 80 checks
* `sdk/run-host-tests.sh` — runs it

## Checks

* QEMU raspi4b from EmuDESK: Memory protection → Strict, Block cache → 8 MB,
  a third list cancelled by a click beside it, Save, the question lists exactly
  the two changes; `CMDLINE.TXT` = old line + `memprot=strict bcache=8192`,
  `CMDLINE.BAK` = old bytes. Restart with this line as `-append` (QEMU
  reads `-append`, not the file): Running now Strict / 8 MB, the boot lines
  agree. Opened from TeraDesk and QED (without a file: "No C:\CMDLINE.TXT
  yet").
* Regression: APITEST 106/0/5; LDGDEMO and the accessory title path
  pixel-identical to SYSINFO01 except for the dialog itself.
* Static: SDK host tests 19/0/0 (18 + 1 new); `sysacc.c` without a warning.
  Rust not touched.

## Card package (not copied)

`measurements/measurement-2026-10-08-sysinfo2/bin/`: `SYSACC.NAC`
(`db2e325c…`), `LIESMICH.TXT`. No new kernel needed (it needs Ssystem
2003–2019, so the SYSINFO01 kernel or a newer one).

## Open

* **Esc has no effect in the list of choices** (nor have Return and the cursor
  keys there): while the accessory sleeps in `evnt_multi`, EmuDESK runs and
  takes the key from the one global key buffer; EmuTOS gives it only to the
  owner of the mouse (`geminput.c:288-307`). Needs a kernel AES change → not
  done (ticket rule), a ticket of its own. The accessory's code for it is there.
* "Mouse while busy" Running now = "not available": no Ssystem number for
  `input=aes` (kernel change, a ticket of its own if wanted).
* Not run on a real Pi 4: the firmware reads the saved file at the
  next start; the file name afterwards is `CMDLINE.TXT`; writing to the
  boot partition of the real card.
* `menu_popup` (36) exists in the kernel by now (A59); not used, as the
  ticket says.
