# Raspberry Pi 4: the display keys of `config.txt`

Live hardware reference (Track B) for [CPANEL02](../../TASK/CPANEL02.md). It records what official sources say about
the HDMI keys, the file rules, `tryboot` and reading the monitor's EDID. What no source says is listed under "Not
documented". Nothing here was tried on a Pi for this page.

## 1. Sources

All fetched 2026-12-22. "Line n" below is the line in that file at that revision.

| Short | URL | Revision |
|---|---|---|
| D | `https://github.com/raspberrypi/documentation`, folder `documentation`, `asciidoc`, `computers` | commit `691dd2728542b8fe9942d92e195616a04547ee27` |
| W | `https://github.com/raspberrypi/firmware/wiki/Mailbox-property-interface` | unversioned wiki; sha256 of the fetched text `1197d7f52ae2ce6b731bb1ea8e1fce93df4395983629994069e71d498160dd8b` |
| L | `https://github.com/raspberrypi/linux`, branch `rpi-6.12.y` | head `d606a0f4ae279a0daa09986537c0f4a9e0bec0b6`; **cross-reference only**, not an authority (`docs/SOURCE-ANALYSIS-PROTOCOL.md`, Track B) |

File abbreviations for D (folder, then file name):

| Short | Folder | File |
|---|---|---|
| LL | `legacy_config_txt` | `legacy.adoc` |
| LP | `legacy_config_txt` | `pi4-hdmi.adoc` |
| CW | `config_txt` | `what_is_config_txt.adoc` |
| CC | `config_txt` | `conditional.adoc` |
| LC | `legacy_config_txt` | `conditional.adoc` |
| LV | `legacy_config_txt` | `video.adoc` |
| CV | `config_txt` | `video.adoc` |
| CA | `config_txt` | `autoboot.adoc` |
| CB | `config_txt` | `boot.adoc` |
| BF | `raspberry-pi` | `bootflow-eeprom.adoc` |

The HDMI keys are in D's "Legacy config.txt options". LL line 5: "they remain documented
here as they can still be of benefit to you if you're doing bare-metal development."
LP line 4: "These settings only apply to the legacy FKMS and firmware-based graphics
driver." NewTOS uses the firmware's framebuffer through the mailbox (`docs/hardware/mailbox-framebuffer.md`).

## 2. File format

| Rule | Source, quoted |
|---|---|
| One setting per line | CW line 19: "a single `property=value` statement on each line, where `value` is either an integer or a string" |
| Comments | same line: "comment out existing config values, by starting a line with the `#` character" |
| Line length | line 21: "There is a 98-character line length limit for entries. Raspberry Pi OS ignores any characters past this limit." |
| When read | line 7: "Changes to `config.txt` only take effect after a reboot." |
| `include` | line 46: "adding the line `include extraconfig.txt` to `config.txt` will include the content of `extraconfig.txt`" |
| `include` and the boot loader | line 51: "The `bootcode.bin` or EEPROM bootloaders do not support the `include` directive." Lines 53 to 61: `gpu_mem`, `total_mem`, `sdram_freq`, `start_file`, `uart_2ndstage` and some others "will only take effect if they are specified in `config.txt`". No HDMI key is in that list. |

## 3. Sections (conditional filters)

| Filter | Source, quoted |
|---|---|
| `[all]` | CC line 10: "It resets all previously set filters and allows any settings listed below it to be applied to all hardware." |
| `[pi4]` | table from line 17: `[pi4]` applies to "4B, 400, Compute Module 4, Compute Module 4S" |
| Combining | line 369: "Filters of the same type replace each other"; line 371: "Filters of different types can be combined by listing them one after the other" |
| `[EDID=name]` | from line 264: applies only when that monitor is connected at boot |
| `[HDMI:0]`, `[HDMI:1]` | LC from line 4: per port, Pi 4 only; from line 20 the same as `hdmi_mode:0=` |
| Port default | LV line 6: "If no port is specified, the default is 0." |

## 4. Display keys

All in LV unless another file is named.

| Key | Meaning | Source |
|---|---|---|
| `hdmi_group` | 0 "Auto-detect from EDID", 1 "CEA", 2 "DMT" | table from line 143 |
| `hdmi_mode` | mode number inside the group; "Not all modes are available on all models." | lines 157 to 161 |
| `hdmi_force_hotplug=1` | "pretends that the HDMI hotplug signal is asserted, so it appears that a HDMI display is attached" | line 1653 |
| `hdmi_pixel_encoding` | 0 default, 1 RGB limited, 2 RGB full, 3 and 4 YCbCr | table from line 73 |
| `hdmi_safe=1` | stands for `hdmi_group=2`, `hdmi_mode=4`, forced hotplug, ignored EDID and overscan 24 | lines 8 to 22 |
| `hdmi_ignore_edid=0xa5000080` | "enables the ignoring of EDID/display data" | line 27 |
| `hdmi_edid_file=1` | "read EDID data from the `edid.dat` file, located in the boot partition" | line 31 |
| `hdmi_force_mode=1` | "remove all other modes except the ones specified by `hdmi_mode` and `hdmi_group`" | line 1418 |
| `hdmi_cvt`, `hdmi_timings` | custom mode, group 2 mode 87 | lines 1346, 1445 to 1489 |
| `framebuffer_width`, `framebuffer_height` | "The default is the display width minus the total horizontal overscan." (height alike) | lines 1697, 1701 |
| `disable_overscan`, `overscan_*` | default overscan is "`48` for HD CEA modes, `32` for SD CEA modes, and `0` for DMT modes" | line 1661 |

So a **DMT** mode (group 2) gives a framebuffer of the mode's full size by default; a CEA mode (group 1) gives a
smaller one unless `disable_overscan=1` is set. [Inferred from lines 1661 and 1697.]

### 4.1 DMT mode numbers (`hdmi_group=2`)

LV, table from line 820. All rows are 60 Hz.

| `hdmi_mode` | Size | Aspect | Note in the table | Line of the row |
|---:|---|---|---|---:|
| 4 | 640x480 | 4:3 | | 843 |
| 9 | 800x600 | 4:3 | | 873 |
| 16 | 1024x768 | 4:3 | | 915 |
| 28 | 1280x800 | 16:10 | | 987 |
| 35 | 1280x1024 | 5:4 | | 1029 |
| 47 | 1440x900 | 16:10 | | 1101 |
| 51 | 1600x1200 | 4:3 | | 1125 |
| 58 | 1680x1050 | 16:10 | | 1167 |
| 69 | 1920x1200 | 16:10 | | 1233 |
| 82 | 1920x1080 | 16:9 | 1080p | 1311 |
| 83 | 1600x900 | 16:9 | reduced blanking | 1317 |
| 85 | 1280x720 | 16:9 | 720p | 1329 |

1366x768: CV line 15 names DMT mode 81 as the one mode the Pi 4 cannot produce; line 17 says
such a monitor gets "the next mode advertised by the monitor; typically 1280x720".

Pixel clock limit (line 1342): the Pi 4 "can support up to 4096×2160 (colloquially 4k) at 60Hz".

## 5. Which partition, which file

* CA line 17: the default partition "resolves to the first bootable FAT partition (normally
  partition 1)"; line 19: it must be FAT12, FAT16 or FAT32 and contain `start.elf`. `autoboot.txt` can name another
  partition. The line-19 wording names `start.elf`; the Pi 4 files are `start4.elf` and `fixup4.dat`.
* Default kernel on a Pi 4 is `kernel8.img` (CB line 22).

## 6. `tryboot`: one start with another file

BF:

* line 82: "a one-shot flag which, if set, is cleared but causes `tryboot.txt` to be loaded instead of `config.txt`
  [...] Since the flag is cleared before starting the firmware, a crash or reset will cause the original `config.txt`
  file to be loaded on the next reboot."
* line 91: "All Raspberry Pi models support `tryboot`, however, on Raspberry Pi 4 Model B revision 1.0 and 1.1 the
  EEPROM must not be write protected."
* line 93: with `secure-boot`, `tryboot.img` is loaded instead (not our case).
* The documented way to set the flag is the Linux command `reboot '0 tryboot'` (line 88). D
  CC line 262: the value at boot is in the device tree,
  `/proc/device-tree/chosen/bootloader/tryboot`.

How the flag is set below Linux is **not in any official document** read here. L only:
the header `raspberrypi-firmware.h` defines `RPI_FIRMWARE_NOTIFY_REBOOT = 0x00030048`,
`RPI_FIRMWARE_GET_REBOOT_FLAGS = 0x00030064`, `RPI_FIRMWARE_SET_REBOOT_FLAGS = 0x00038064`;
the driver `raspberrypi.c`, function `rpi_firmware_notify_reboot`, sends tag `0x00038064` with the `u32` value
`1` for "tryboot" and then tag `0x00030048` without a value, before the machine reboots.

## 7. Reading the monitor's modes (EDID)

W, "Get EDID block": tag `0x00030020`; request "u32: block number" (4 bytes); response 136 bytes: "u32: block number",
"u32: status", "128 bytes: EDID block". "There will always be at least one block of 128 bytes, but there may be
additional blocks. You should keep requesting blocks (starting from 0) until the status returned is non-zero."
L also defines `0x00030023` (EDID of a given display).

The mailbox is a kernel-only interface in NewTOS. In the tree today: the property transport
(`kernel/src/drivers/bcm2711/mailbox.rs:138@call_property`) and the geometry query
(`kernel/src/drivers/bcm2711/framebuffer.rs:311@query_physical_size`, tag `0x00040003`). No EDID tag and no program
call for it exist (searched `kernel/src` and `tos-api/src`). Decoding the 128 bytes needs the VESA E-EDID standard,
which is not in `references/` and was not read.

## 8. Not documented

| Question | State |
|---|---|
| Two active lines with the same key: which wins | not stated in D |
| Spaces around `=`, leading spaces, trailing spaces, upper case | not stated |
| `include` of a missing file | not stated |
| Start with no `config.txt` at all on a Pi 4 (beyond the default kernel name) | not stated |
| Default value of `hdmi_group` when the line is missing | not stated; 0 means auto |
| Mode asked for that the monitor cannot show: black screen, fallback or scaled | not stated (only the 1366x768 case, section 4.1) |
| What tag `0x00040003` reports for each mode on a Pi 4 | not stated; measure |
| How the tryboot flag survives a watchdog reset started by bare metal | not stated; measure |

## Open points

* STOP, needs deeper analysis: mailbox tags `0x00038064` and `0x00030048` are sourced from Linux only (section 6).
* STOP, needs deeper analysis: EDID decoding (VESA standard not read).
* Inferred: a DMT mode yields a framebuffer of full mode size (section 4).
* Out of scope: `docs/HW-TEST-LOG.md` section 3 still describes a FAT32 boot partition; the release notes require FAT16.
