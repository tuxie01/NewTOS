# Control Panel: choosing the screen resolution, and the way back (CPANEL02)

Researcher, 2026-12-22, ticket [CPANEL02](../../TASK/CPANEL02.md) work items 1 and 2, base `0572ed704`. Design only, for
an owner decision: no product code, nothing was run. The firmware facts and their sources are in
[`docs/hardware/config-txt-display.md`](../hardware/config-txt-display.md) ("the hardware page"). Marks: **[C]** cited,
**[I]** inferred, **[D]** design choice of this note.

## 1. Recommendation

The panel offers five resolutions as buttons. It does **not** change `config.txt` first: it writes the new values into
`TRYBOOT.TXT` and restarts the Pi "for one trial" (the firmware's `tryboot`, hardware page section 6). Only after the
user answers *Keep* does it write `config.txt`. Every other outcome, including a power cut and a hanging system, ends at
the old `config.txt` at the next start, without any program having to do something.

This needs one small kernel change (setting the trial flag) that rests on a mailbox tag known from Linux only, and it
must first be shown to work on the real Pi (section 9, M1). If it does not work there, the fallback is way B.

## 2. Questions for the owner

| No. | Question | Recommended | The other choice, and what the user notices |
|---|---|---|---|
| Q1 | Way back (section 5) | **A, trial start** | **B**, write `config.txt` at once: no kernel change, but if the panel accessory does not run or the system hangs in the new mode, the Pi stays black until the card is edited on another computer |
| Q2 | Mode list (section 3) | **1920x1080, 1280x1024, 1280x720, 1024x768, 640x480** | a 16:10 monitor (1280x800, 1680x1050, 1920x1200) gets no fitting button; more than five buttons need a change of the panel core |
| Q3 | How long the question waits | **15 seconds** | 30 seconds: more time to read, and a black screen lasts twice as long |
| Q4 | May the panel restart the Pi? | **Yes, for this one case, after an alert** (this changes E8 of the CPANEL01 design, "no restart button") | No: the user restarts by hand, and way A cannot work (only the kernel call can ask for the trial start) |
| Q5 | Accept a mailbox tag sourced from Linux only? | **Yes, after measurement M1**, as for the watchdog restart (`kernel/src/drivers/bcm2711/pm.rs:51@reboot`, its header records the same kind of acceptance) | No: way B |
| Q6 | A NewTOS update replaces `config.txt`, so the chosen resolution returns to 1920x1080 | **Say so in the release notes** | the release ships no `config.txt` to existing cards (then firmware settings cannot be updated), or the panel re-applies the choice (more code) |

## 3. Modes, and what each does to the system

All DMT (`hdmi_group=2`), 60 Hz; rows in hardware page section 4.1.

| Button | `hdmi_mode` | Why | Screen store (2 pages) | AES save buffer, 16 planes |
|---|---:|---|---:|---:|
| 640x480 | 4 | smallest; the Atari TT size; the panel still fits | 2 457 600 | 614 400 |
| 1024x768 | 16 | 4:3 monitors | 6 291 456 | 1 572 864 |
| 1280x720 | 85 | same shape as 1080p, everything 1.5 times larger | 7 372 800 | 1 843 200 |
| 1280x1024 | 35 | 5:4 monitors | 10 485 760 | 2 621 440 |
| 1920x1080 | 82 | today's setting (`boot/rpi4/config.txt:16@hdmi_mode`) | 16 588 800 | 4 147 200 |

Left out: 1366x768 (the Pi 4 cannot); 800x600 and 1600x900 (between two entries); 16:10 (Q2); larger than 1080p
(not tried, much more to draw); "automatic" (`hdmi_group=0`: the size then depends on the monitor, so the panel could
not check the result). A current value outside the list selects no button and is shown after "Now:", as the panel does
for other settings (CPANEL01 design, section 3).

Effects, from the code:

* The kernel asks the firmware for the size and renders at it; no size is compiled in for the Pi except the fallback
  1920x1080 when the answer is zero (`kernel/src/drivers/bcm2711/framebuffer.rs:476@init`,
  `kernel/src/drivers/mod.rs:31@BOOT_WIDTH`) **[C]**. No upper or lower limit is checked there.
* It asks for two screen pages (`kernel/src/drivers/bcm2711/framebuffer.rs:467@WANTED_PAGES`) in the memory of
  `gpu_mem=256` (`boot/rpi4/config.txt:25@gpu_mem`) **[C]**; the table's store column is width x height x 4 x 2 and
  assumes the firmware adds no row padding **[I]**.
* The AES takes one screen-sized buffer at `width x height x 2` bytes (rounded to 16 pixels;
  `tos-api/src/aes/gsxif.rs:358@gsx_mcalc`) **[C]**, twice that at 32 planes.
* AES and VDI coordinates are 16-bit (`tos-api/src/aes/gsxif.rs:349@dim`); all entries fit.
* Fonts: 8x16 from 400 lines on, so all five look alike (`tos-api/src/vdi/font.rs:349@font_set_default`). The one
  width special case is below 640 (`tos-api/src/aes/window.rs:146@adj_wbox`).
* **Minimum:** the Control Panel with settings needs 640x480 (`sdk/cpanel/core/panel.c:125@open_window`); 640x480 is the smallest
  entry.
* Desktop: saved windows that lie outside are pulled in (`programs/desktop/src/main.rs:3028@x_save`, as EmuTOS
  `desk/deskmain.c:1468-1485`); desktop icons are moved to the last column or row of the smaller grid
  (`programs/desktop/src/app.rs:136@snap_icon_grid`) and can then cover each other **[I]**.

## 4. The monitor's own modes

The monitor describes itself in its EDID; the firmware reads it with mailbox tag `0x00030020` (hardware page section 7).
Only the kernel can use the mailbox. NewTOS has the transport and the geometry query, no EDID tag and no call that
hands it to a program **[C]**. Showing only the modes a monitor offers would need: a mailbox function, a new `Ssystem`
mode, and an EDID decoder written from the VESA standard, which is not in `references/`. **[D]** Not in this step: with
a trial start, a mode the monitor cannot show costs 15 seconds and nothing else. The monitor's own menu or manual
tells its resolution.

## 5. The way back

### 5.1 Three ways

| | A: trial start (`tryboot`) | B: write at once, the accessory undoes | C: B plus a program in `C:\AUTO` |
|---|---|---|---|
| What is changed before the restart | `TRYBOOT.TXT` only | `config.txt` | `config.txt` |
| No answer, or black screen with the system running | accessory restarts, old mode | accessory restores and restarts | same, also without the accessory |
| Hang or crash in the new mode | power off and on: old mode | **card must be edited elsewhere** | same as B if it hangs before `AUTO` |
| Accessory missing | old mode at the next start | **new mode stays** | restored by the `AUTO` program |
| Kernel change | set the trial flag | none | none |
| Unproven on this Pi | `tryboot` with this boot chain; the tag (Linux source only) | nothing new in the firmware | the keyboard in an `AUTO` program |
| Cost | accessory, one kernel function, one argument | accessory | accessory and a second program on every card |

**Recommended: A** **[D]**. It is the only way in which the safe state needs no working software in the new mode.

### 5.2 Way A in detail

Files on C: `CONFIG.TXT` (kept until *Keep*), `CONFIG.BAK` (copy of it), `TRYBOOT.TXT` (the full text of `config.txt`
with the new values), `CPVIDEO.DAT` (the marker: old and new values, expected width and height). The names are **[D]**.

Normal course: *Save* on the page, alert "Try", write `CONFIG.BAK`, `TRYBOOT.TXT`, the marker, ask the kernel for the
trial restart. The firmware reads `TRYBOOT.TXT` and clears the flag. After the desktop is up the accessory finds the
marker and:

1. `config.txt` already holds the new values: delete marker and `TRYBOOT.TXT`, say nothing (a *Keep* that was
   interrupted after its last rename).
2. The running size (`Ssystem` 2013/2014, `tos-api/src/gemdos/ssystem.rs:190@S_NEWTOS_SCRWIDTH`) differs from the
   expected one: alert "not kept", delete marker and `TRYBOOT.TXT`.
3. Otherwise: the question with a countdown.

The six cases of the ticket:

| Case | What happens | Accessory alone | Kernel change |
|---|---|---|---|
| User confirms | `CONFIG.NEW` is written, `CONFIG.TXT` renamed away, `CONFIG.NEW` renamed to it; marker and `TRYBOOT.TXT` deleted | yes: GEMDOS calls, as `sdk/cpanel/platform/newtos/startfile.c:288@plat_save` | none |
| No answer | countdown ends; marker and `TRYBOOT.TXT` deleted; `Ssystem(2021, 0, 0)` restarts, and the firmware reads `config.txt` | yes: the call exists (`tos-api/src/bios/reset.rs:181@s_newtos_reset`, `kernel/src/reset.rs:26@restart`), and the dispatcher does not restrict who calls it (`tos-api/src/gemdos/ssystem.rs:139@S_NEWTOS_RESET`) | none |
| Black screen | as "no answer": the countdown runs although nothing is visible. Ctrl+Alt+Del (`kernel/src/reset.rs:13@kbd_int`) or power off and on also give the old mode | yes | none |
| Hang or crash in the new mode | power off and on: the flag is used up, the old mode comes | no program needed | none |
| Power cut while writing before the restart | `config.txt` was not touched; a partial `TRYBOOT.TXT` is never read without the flag. An incomplete marker is deleted at the next start | yes | none |
| Power cut while writing after *Keep* | between the two renames there is **no `config.txt`**. The window is two directory updates; what the Pi does then is not documented (M4). `CONFIG.BAK` holds the old text | yes, but the window cannot be closed this way | none |
| Accessory not loaded (not installed, seventh accessory, Control held: `kernel/src/launch.rs:340@skip_auto_acc`) | no question; the trial mode lasts until the next restart, then the old one. A marker left over gives case 2 later | nothing to do | none |
| Start before the desktop | `AUTO` programs run first (`kernel/src/lib.rs:551@run_auto_folder`), accessories are loaded next (`kernel/src/lib.rs:606@load_accs`). The accessory must not block at start: it arms a timer and asks from its event loop. An `AUTO` program that waits for a key, or an autostarted program that never waits in the AES, delays the question; on a black screen the user then switches off and on | yes | none |

The only kernel change of way A is the first step, "restart for one trial" **[D]**:

* `Ssystem(2021, 1, 0)`. Today `arg1 != 0` returns `EINVAL` and nothing happens
  (`tos-api/src/bios/reset.rs:181@s_newtos_reset`), so an older kernel refuses safely **[C]**.
* The host hook (`tos-api/src/host.rs:149@system_restart`) passes the wish to `kernel/src/reset.rs:26@restart`, which
  sends tags `0x00038064` (value 1) and `0x00030048` through `kernel/src/drivers/bcm2711/mailbox.rs:138@call_property`
  (a function like `kernel/src/drivers/bcm2711/mailbox.rs:164@notify_xhci_reset`) and then restarts.
* If the firmware does not mark tag `0x00038064` as answered, the call returns an error and does **not** restart.
* The kernel does not need to know whether it is in a trial start: the marker and the running size tell the accessory.
  (If it ever must: the firmware puts the value in the device tree, hardware page section 6.)

### 5.3 Way B, where it differs

`config.txt` is rewritten before the restart. The marker counts starts: the accessory raises the count when it first
sees it; a start that finds a count of 1 (power was cut while the question was open, or the screen was black and the user
switched off early) restores `CONFIG.BAK` at once and restarts. Restoring rewrites `config.txt` a second time, with the
same rename window. No kernel change; the restart itself is `Ssystem(2021, 0, 0)`.

## 6. Editing `config.txt`

### 6.1 Which drive, which file

The firmware reads the first bootable FAT partition (hardware page section 5). NewTOS gives the primary partitions the
letters from C: in MBR order (`tos-api/src/bios/drive.rs:65@mount`), and a program reads the boot drive from `_bootdev`
(`$446`, `tos-api/src/bdos/process/loader.rs:1234@bootdev`; `tos-api/src/bdos/fs/drive.rs:55@boot_drive`) **[C]**. On the
supported card (first partition FAT16, holding the firmware) both are C: **[I]**. **[D]** The panel uses C:, as for
`CMDLINE.TXT` (`sdk/cpanel/platform/newtos/startfile.c:44@start_file`), and shows the resolution buttons only if
`C:\CONFIG.TXT`, `C:\START4.ELF` and `C:\KERNEL8.IMG` exist. The QEMU image has a one-line placeholder
`CONFIG.TXT` (`tools/make-sd-image.sh:233@placeholder`) and QEMU does not evaluate the file, so a QEMU test needs its
own card files and can show the file edits, not the mode.

### 6.2 Rules

All **[D]**. The panel changes only the values of `hdmi_group` and `hdmi_mode`, and refuses what it cannot be sure of,
because the firmware's rules for those cases are not documented.

| Case | Treatment |
|---|---|
| Comment line (`#` first) | kept byte for byte, also a commented-out `#hdmi_mode=16` |
| Every other line, line ends (CR LF or LF), non-ASCII bytes | kept byte for byte |
| Lines before any section, under `[all]`, under `[pi4]` | these apply to this Pi: the key is changed where it stands |
| Display keys inside any other section (`[EDID=...]`, `[HDMI:...]`, `[pi400]`, `[none]`, ...) | refuse, unless it is `[none]` or another Pi model (`[pi1]`, `[pi2]`, `[pi3]`, `[pi5]`): those are kept and ignored |
| `hdmi_group` or `hdmi_mode` active twice | refuse |
| `include` line | refuse |
| `hdmi_group:0`, `hdmi_mode:0`, `hdmi_safe`, `hdmi_cvt`, `hdmi_timings`, `hdmi_edid_file`, `framebuffer_width`, `framebuffer_height`, `max_framebuffer_*`, `overscan_*` active | refuse and name the key: it would change or override the size |
| Key missing | add `[all]`, `hdmi_group=2`, `hdmi_mode=N` at the end (only the missing lines) |
| Unreadable, or 4 KB and more | refuse, as for `CMDLINE.TXT` (the shipped file has 2844 bytes) |

The comment above the keys in `boot/rpi4/config.txt` names "group 2 / mode 82" and would become stale: the developer
should word it without a number.

## 7. The page and its texts

Display page, in the block reserved for this ticket (`sdk/cpanel/pages/pg_display.c:68@infos`): label "Resolution",
"Now: 1920 x 1080", five buttons (five is the core's limit, `sdk/cpanel/core/page.h:27@CP_CHOICES`). The read-only line
"Resolution" and the two gaps go away.

Help box (drafted as 7 lines of at most 58; since CPANEL09 wrapped at 52, `sdk/cpanel/core/page.h:22@CP_HELP_CHARS`):

```text
How many dots the screen shows. With fewer dots, text and
windows look larger. Save restarts the Pi to try it; then
answer Keep within 15 seconds, or the old one returns.
Black screen: wait, or switch the Pi off and on.
Change it: if your monitor shows 1920 x 1080 too small.
Default: 1920 x 1080.
Risk: programs lose work you have not saved.
```

Alerts (lines of at most 30, buttons of at most 10; EmuTOS `aes/gemfmalt.c:44-45`):

```text
TRY      [2][Try 1280 x 720 now?|The Pi restarts. Unsaved|work in programs is lost.][Try|Cancel]
QUESTION Keep 1280 x 720?
         Without an answer the old
         resolution returns in 15 s.          buttons: Keep, Restore
NOTKEPT  [1][1280 x 720 was not kept.|The old resolution is|in use.][ OK ]
REFUSED  [3][CONFIG.TXT has a line the|panel does not change:|<key>|Nothing was changed.][ OK ]
NOTRIAL  [3][This system cannot try a|resolution. Nothing was|changed.][ OK ]
NOWRITE  [3][CONFIG.TXT could not be|written. The old resolution|returns at the next start.][ OK ]
```

QUESTION is the accessory's own dialog, not `form_alert`, which has no time limit. The seconds count down in the third
line. Return selects **Restore**, so a key pressed blindly is safe; *Keep* needs the mouse or the key K. *Save* writes
`CMDLINE.TXT` first, then shows TRY when the resolution changed, so the trial start already has the other new settings.

## 8. Proposed amendment of ADR-017

Text for `docs/MEMORY.md`, to be applied only after the owner decides:

> ### Revision 4 (date of the decision): the Control Panel may write the resolution keys of `config.txt`
>
> `config.txt` still owns the HDMI mode, and there is still no run-time switch. New: the Control Panel may change
> `hdmi_group` and `hdmi_mode` in it for a fixed list of DMT modes, and no other key (this replaces "`config.txt` is
> never touched" of TASK/SYSINFO02 for these two keys). A new mode is first tried with the firmware's `tryboot`
> (`TRYBOOT.TXT`, one start); `config.txt` changes only after the user confirms. For the trial the kernel offers
> `Ssystem(2021, 1, 0)`, which sets the firmware's reboot flag (mailbox tags `0x00038064`, `0x00030048`, sourced from
> Linux only, accepted by the owner) and restarts. The panel may call `Ssystem` 2021 for this. The "exactly two files"
> of Revision 2, as amended by ADR-038 (`cmdline.txt`), gain the temporary `TRYBOOT.TXT`. `Setscreen`, `Getrez` and
> `shel_write(SHW_RESCHNG)` are unchanged.

## 9. Measurements on the real Pi (owner)

| No. | What to see | Needs | Decides |
|---|---|---|---|
| M1 | With `TRYBOOT.TXT` holding mode 85: the trial restart shows 1280x720, the next restart 1920x1080; the memory size in the boot log is the same (`gpu_mem` honoured); also without tag `0x00030048` | a developer probe (kernel call only); first step of the implementation | way A or B |
| M2 | For each of the five modes, set by hand in `config.txt`: the size the Display page reports, and the picture | nothing new | the list |
| M3 | What your monitor does with a mode it cannot show (black, message, scaled) | nothing new | wording |
| M4 | A start with `CONFIG.TXT` renamed away: does the Pi come up? | nothing new, a card reader to rename it back | how bad the window after *Keep* is |
| M5 | The firmware reads a `CONFIG.TXT` and `TRYBOOT.TXT` written by NewTOS | part of M1 and the first acceptance | - |

M2 to M4 need no code and can be done before the decision.

## 10. Build steps after the decision

1. Developer: the kernel call and the probe for M1 (host test: `EINVAL`/error paths, no restart without the flag).
2. Developer: host-tested `config.txt` editor (section 6.2), page, question dialog, marker.
3. Tester: host test and QEMU card (file changes only). Real Pi: the two acceptance items of the ticket, plus the black
   screen and the power cut during the question.

## Open points

* STOP, needs deeper analysis: `tryboot` started from bare metal (tags from Linux only; EEPROM version, device tree and
  survival across the watchdog restart unknown): measurement M1.
* STOP, needs deeper analysis: start without `config.txt` (M4) and the monitor's reaction to an unsupported mode (M3).
* STOP, needs deeper analysis: whether tag `0x00040003` reports each listed mode's size on the Pi 4 (M2); the question
  logic of section 5.2 depends on it.
* Inferred: C: is the firmware's partition on the supported card; no row padding in the screen store; icons may overlap
  after a change to a smaller screen; an autostarted or `AUTO` program delays the question.
* Out of scope: an EDID-based mode list (section 4); `docs/HW-TEST-LOG.md` section 3 still describes a FAT32 boot
  partition.
