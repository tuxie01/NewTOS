# XBIOS — complete function and sub-function inventory

**As of:** 2026-09-14 · **Source:** `references/emutos` @
`1a7484aba1bfba23e2c0899e243b6d8177fe41df` (confirmed with `git -C references/emutos log -1`)
· **Target profile:** `make 512`, Falcon030/TOS4 · **NewTOS side:**
HEAD `19871c0`.

> Translated to English in SPEC08 (2026-12-17). The content is the snapshot of
> 2026-09-14 and has **not** been re-read against NewTOS at main: the NewTOS
> columns ("N", the `tos-api/src/xbios/mod.rs` line numbers, the counts of
> section 1.3) are history. The only content change is the `NVMaccess` row of
> section 2.9. Live per-function state: the per-function files in
> `docs/api/xbios/`.

Template: `docs/api/aes/_full-function-inventory.md`.

> **Completeness.** The **opcode level is complete** (all 142 table
> slots, both sides). The **sub-function level is not**: for the
> big device groups — TT shifter (0x50–0x57), Videl (0x58–0x5F),
> DSP (0x60–0x7F) and DMA sound (0x80–0x8D) — the sub-functions are
> **not surveyed**. They are marked open in §2.9, not
> left out.

---

## 0. Method and scope

**The list comes from the vector table, not from header files.**

* `bios/xbios.c:1285-1515` — `xbios_vecs[]`;
  `const UWORD xbios_ent = ARRAY_SIZE(xbios_vecs);` (`:1517`),
* `bios/xbios.c:1273-1283` — `LAST_ENTRY`, which sets the table length,
* `bios/vectors.S:1275-1277` — the trap 14 entry `_xbiostrap`, and
  `biosxbios` (`:1282-1333`), the same dispatcher as for the BIOS.

### The table length depends on the profile

```c
#if CONF_WITH_DMASOUND
# define LAST_ENTRY 0x8d
#elif CONF_WITH_DSP
# define LAST_ENTRY 0x7f
#elif CONF_WITH_VIDEL
# define LAST_ENTRY 0x5f
#elif CONF_WITH_TT_SHIFTER
# define LAST_ENTRY 0x57
#else
# define LAST_ENTRY 0x40
#endif
```

`bios/xbios.c:1273-1283`. Measured with `cc -E -dM -Iinclude -DTARGET_512` against
`include/config.h`, `CONF_WITH_DMASOUND = 1`, so
**`LAST_ENTRY = 0x8d`** and the table has **142 slots** (0x00…0x8D).

### The two non-paths

| Case | EmuTOS | Evidence |
|---|---|---|
| Number **inside** the table, slot = `xbios_unimpl` | `_xbios_unimpl` → `xbios_do_unimpl(d0)` → **`return number;`** | `bios/vectors.S:1366-1370`, `bios/xbios.c:1251-1257` |
| Number **≥ `xbios_ent`** | `cmp.w d1,d0` / `jhs bx_ret_exc` — `d0` still holds the number → **the number is returned** | `bios/vectors.S:1324-1326,1334` |

**Both non-paths return the same value: the function number.**
The XBIOS has **no** `EINVFN`. A test program can tell an
unimplemented function from an implemented one only if the
latter's success return is ≠ the number.

NewTOS reproduces this: `other => other as i64`
(`tos-api/src/xbios/mod.rs`, catch-all arm).

### Profile gates — checked for `make 512`

| Switch | Value | XBIOS consequence |
|---|---|---|
| `CONF_WITH_DMASOUND` | **1** | 0x80–0x8D exist; `LAST_ENTRY = 0x8d` |
| `CONF_WITH_DSP` | **1** | 0x60–0x7F exist |
| `CONF_WITH_VIDEL` | **1** | 0x58–0x5B, 0x5D–0x5F exist |
| `CONF_WITH_TT_SHIFTER` | **1** | 0x50–0x57 exist |
| `CONF_WITH_MFP` | **1** | 0x0D `Mfpint`, 0x1A `Jdisint`, 0x1B `Jenabint`, 0x1F `Xbtimer` exist |
| `CONF_WITH_PRINTER_PORT` | **1** | 0x21 `Setprt` exists |
| `CONF_WITH_NVRAM` | **1** | 0x2E `NVMaccess` exists |
| `CONF_WITH_ACSI` / `CONF_WITH_FDC` | **1** | 0x08–0x0A, 0x13, 0x29–0x2B do real work |

**In the target profile not a single XBIOS slot is switched off by a `CONF_WITH_*`
switch.** All 39 empty slots are plain `xbios_unimpl`.

### What "wired" means

**yes** = real implementation · **HW adapter** = a fixed value, defined in the
contract, for absent Atari peripherals · **number** = falls into the catch-all arm and
returns the function number (so "honestly absent", the same path as
EmuTOS' `xbios_unimpl`).

---

## 1. Opcode level: 142 slots, 103 occupied

NewTOS dispatcher: `tos-api/src/xbios/mod.rs::dispatch` (`:64-138`).

### 1.1 The 103 occupied slots

| No | Name | EmuTOS table | Gate | N | NewTOS |
|---|---|---|---|---|---|
| 0x00 | `Initmous` | `bios/xbios.c:1286` | — | **number** | `tos-api/src/xbios/mod.rs` (catch-all arm) |
| 0x02 | `Physbase` | `:1288` | — | yes | `tos-api/src/xbios/mod.rs` (`Physbase` arm) |
| 0x03 | `Logbase` | `:1289` | — | yes | `:68` |
| 0x04 | `Getrez` | `:1290` | — | yes | `:69` |
| 0x05 | `Setscreen` | `:1291` | — | yes | `:70` |
| 0x06 | `Setpalette` | `:1292` | — | yes | `:71` |
| 0x07 | `Setcolor` | `:1293` | — | yes | `:72` |
| 0x08 | `Floprd` | `:1294` | — | HW adapter `EUNDEV` | `:80` |
| 0x09 | `Flopwr` | `:1295` | — | HW adapter `EUNDEV` | `:80` |
| 0x0A | `Flopfmt` | `:1296` | — | HW adapter `EUNDEV` | `:80` |
| 0x0C | `Midiws` | `:1298` | — | HW adapter (no-op) | `:89` |
| 0x0D | `Mfpint` | `:1300` | `CONF_WITH_MFP` | warning + EmuTOS `d0` (BIOS15, `0d-mfpint.md`) | `tos-api/src/xbios/mfp.rs` |
| 0x0E | `Iorec` | `:1304` | — | **number** | `:138` |
| 0x0F | `Rsconf` | `:1305` | — | yes (PL011 adapter) | `:93` |
| 0x10 | `Keytbl` | `:1306` | — | yes | `:99` |
| 0x11 | `Random` | `:1307` | — | yes | `:100` |
| 0x12 | `Protobt` | `:1308` | — | yes | `:81` |
| 0x13 | `Flopver` | `:1309` | — | HW adapter `EUNDEV` | `:80` |
| 0x14 | `Scrdmp` | `:1310` | — | HW adapter (no-op) | `:88` |
| 0x15 | `Cursconf` | `:1311` | — | yes | `:73` |
| 0x16 | `Settime` | `:1312` | — | yes | `:104` |
| 0x17 | `Gettime` | `:1313` | — | yes | `:108` |
| 0x18 | `Bioskeys` | `:1314` | — | yes (XBIOS02, `18-bioskeys.md`) | `tos-api/src/xbios/keytbl.rs` |
| 0x19 | `Ikbdws` | `:1315` | — | HW adapter (no-op) | `:111` |
| 0x1A | `Jdisint` | `:1317` | `CONF_WITH_MFP` | **number** | `:138` |
| 0x1B | `Jenabint` | `:1318` | `CONF_WITH_MFP` | **number** | `:138` |
| 0x1C | `Giaccess` | `:1323` | — | HW adapter `0` | `:114` |
| 0x1D | `Offgibit` | `:1324` | — | HW adapter (no-op) | `:115` |
| 0x1E | `Ongibit` | `:1325` | — | HW adapter (no-op) | `:116` |
| 0x1F | `Xbtimer` | `:1327` | `CONF_WITH_MFP` | warning + EmuTOS `d0` (BIOS15, `0d-mfpint.md`) | `tos-api/src/xbios/mfp.rs` |
| 0x20 | `Dosound` | `:1331` | — | HW adapter `0` | `:117` |
| 0x21 | `Setprt` | `:1333` | `CONF_WITH_PRINTER_PORT` | yes (pure software) | `:121` |
| 0x22 | `Kbdvbase` | `:1337` | — | yes (table of null vectors) | `:109` |
| 0x23 | `Kbrate` | `:1338` | — | yes (software shadow) | `:124` |
| 0x25 | `Vsync` | `:1340` | — | yes | `:125` |
| 0x26 | `Supexec` | `:1341` | — | **number** | `:138` |
| 0x29 | `Floprate` | `:1344` | — | HW adapter `EUNDEV` | `:80` |
| 0x2A | `DMAread` | `:1345` | — | HW adapter `EUNDEV` | `:80` |
| 0x2B | `DMAwrite` | `:1346` | — | HW adapter `EUNDEV` | `:80` |
| 0x2C | `Bconmap` | `:1347` | — | HW adapter (`0x2c` = "not present") | `:90` |
| 0x2E | `NVMaccess` | `:1350` | `CONF_WITH_NVRAM` | **number** | `:138` |
| 0x40 | `Blitmode` | `:1371` | — | HW adapter `0x0000` | `:128` |
| 0x50 | `EsetShift` | `:1392` | `CONF_WITH_TT_SHIFTER` | **number** | `:138` |
| 0x51 | `EgetShift` | `:1393` | ditto | **number** | `:138` |
| 0x52 | `EsetBank` | `:1394` | ditto | **number** | `:138` |
| 0x53 | `EsetColor` | `:1395` | ditto | **number** | `:138` |
| 0x54 | `EsetPalette` | `:1396` | ditto | **number** | `:138` |
| 0x55 | `EgetPalette` | `:1397` | ditto | **number** | `:138` |
| 0x56 | `EsetGray` | `:1398` | ditto | **number** | `:138` |
| 0x57 | `EsetSmear` | `:1399` | ditto | **number** | `:138` |
| 0x58 | `VsetMode` | `:1412` | `CONF_WITH_VIDEL` | **number** | `:138` |
| 0x59 | `VgetMonitor` (`vmontype`) | `:1413` | ditto | **number** | `:138` |
| 0x5A | `VsetSync` | `:1414` | ditto | **number** | `:138` |
| 0x5B | `VgetSize` | `:1415` | ditto | **number** | `:138` |
| 0x5D | `VsetRGB` | `:1417` | ditto | **number** | `:138` |
| 0x5E | `VgetRGB` | `:1418` | ditto | **number** | `:138` |
| 0x5F | `Vfixmode` | `:1419` | ditto | **number** | `:138` |
| 0x60–0x7F | 32 × `Dsp_*` | `:1432-1463` | `CONF_WITH_DSP` | **number** (all 32) | `:138` |
| 0x80–0x8D | 14 × DMA sound (`Locksnd`…`Buffptr`) | `:1500-1513` | `CONF_WITH_DMASOUND` | **number** (all 14) | `:138` |

The DSP names in detail (`bios/xbios.c:1432-1463`): `Dsp_DoBlock` 0x60,
`Dsp_BlkHandShake` 0x61, `Dsp_BlkUnpacked` 0x62, `Dsp_InStream` 0x63,
`Dsp_OutStream` 0x64, `Dsp_IOStream` 0x65, `Dsp_RemoveInterrupts` 0x66,
`Dsp_GetWordSize` 0x67, `Dsp_Lock` 0x68, `Dsp_Unlock` 0x69,
`Dsp_Available` 0x6A, `Dsp_Reserve` 0x6B, `Dsp_LoadProg` 0x6C,
`Dsp_ExecProg` 0x6D, `Dsp_ExecBoot` 0x6E, `Dsp_LodToBinary` 0x6F,
`Dsp_TriggerHC` 0x70, `Dsp_RequestUniqueAbility` 0x71,
`Dsp_GetProgAbility` 0x72, `Dsp_FlushSubroutines` 0x73,
`Dsp_LoadSubroutine` 0x74, `Dsp_InqSubrAbility` 0x75,
`Dsp_RunSubroutine` 0x76, `Dsp_Hf0` 0x77, `Dsp_Hf1` 0x78, `Dsp_Hf2` 0x79,
`Dsp_Hf3` 0x7A, `Dsp_BlkWords` 0x7B, `Dsp_BlkBytes` 0x7C, `Dsp_HStat` 0x7D,
`Dsp_SetVectors` 0x7E, `Dsp_MultBlocks` 0x7F.

The DMA sound names (`bios/xbios.c:1500-1513`): `Locksnd` 0x80, `Unlocksnd` 0x81,
`Soundcmd` 0x82, `Setbuffer` 0x83, `Setsndmode` 0x84, `Settracks` 0x85,
`Setmontracks` 0x86, `Setinterrupt` 0x87, `Buffoper` 0x88, `Dsptristate` 0x89,
`Gpio` 0x8A, `Devconnect` 0x8B, `Sndstatus` 0x8C, `Buffptr` 0x8D.

### 1.2 The 39 `xbios_unimpl` slots

| No | Comment in the table | Line |
|---|---|---|
| 0x01 | `ssbrk` | `bios/xbios.c:1287` |
| 0x0B | `used_by_bios` | `:1297` |
| 0x24 | `prtblk` | `:1339` |
| 0x27 | `puntaes` | `:1342` |
| 0x28 | — | `:1343` |
| 0x2D | — | `:1348` |
| 0x2F–0x3F | 17 filler slots | `:1354-1370` |
| 0x41–0x4F | 15 filler slots | `:1374-1388` |
| 0x5C | — | `:1416` |

**All 39 return the function number** (`xbios_do_unimpl`,
`bios/xbios.c:1251-1257`). NewTOS likewise, through the same catch-all arm (`tos-api/src/xbios/mod.rs`, catch-all arm).

> **Note.** `Ssbrk` (0x01) and `Puntaes` (0x27) are occupied in real TOS.
> In the pinned EmuTOS they are **not** implemented — the table says
> `xbios_unimpl`. What real TOS does there cannot be
> shown from this source and belongs, if it is needed, to Compendium/Profibuch.

### 1.3 Totals

| | Slots |
|---|---|
| `xbios_vecs[]` (0x00…0x8D, `LAST_ENTRY = 0x8d`) | **142** |
| of which occupied | **103** |
| of which `xbios_unimpl` | **39** |

| | Count |
|---|---|
| EmuTOS occupied (target profile) | **103** |
| of which answered in NewTOS | **33** |
| — with a real implementation | **17** (0x02–0x07, 0x0F, 0x10, 0x11, 0x12, 0x15, 0x16, 0x17, 0x21, 0x22, 0x23, 0x25) |
| — as HW adapter with a contract value | **16** (0x08, 0x09, 0x0A, 0x0C, 0x13, 0x14, 0x19, 0x1C, 0x1D, 0x1E, 0x20, 0x29, 0x2A, 0x2B, 0x2C, 0x40 — of which 7 on a shared `EUNDEV` arm) |
| **not** answered in NewTOS (catch-all arm, returns the number) | **70** |
| under a switch that is off for us | **0** |
| NewTOS extensions beyond EmuTOS | **0** |

The 70 not answered: `Initmous` 0x00 · `Mfpint` 0x0D · `Iorec` 0x0E ·
`Bioskeys` 0x18 · `Jdisint` 0x1A · `Jenabint` 0x1B · `Xbtimer` 0x1F ·
**`Supexec` 0x26** · `NVMaccess` 0x2E · TT shifter 0x50–0x57 (8) ·
Videl 0x58–0x5B, 0x5D–0x5F (7) · DSP 0x60–0x7F (32) ·
DMA sound 0x80–0x8D (14).

**Counted back:** `tos-api/src/xbios/mod.rs` (the `match` of the 2026-09-14 snapshot) had 27 `match` arms; the
collective arm `:79` covers 7 numbers, all others one each → **33 numbers**.
142 − 33 = 109 numbers fall to `:136` (39 of them are also empty in EmuTOS).

> **`Supexec` (0x26) is the only one of the 70 that needs no Atari
> peripheral.** It is pure execution semantics ("call this function in
> supervisor mode"). Noted here as a **fact**, not assessed.

---

## 2. Sub-functions

### 2.1 `Setscreen` (0x05) — `rez` and the special pointer values

`setscreen`, `bios/screen.c:1102-1166`.

| Parameter | Class | Effect | Evidence |
|---|---|---|---|
| `logLoc` | `> 0` | `v_bas_ad = logLoc` | `:1106-1109` |
| `logLoc` | `≤ 0` (also `-1`) | unchanged | ditto |
| `physLoc` | `> 0` | `setphys` | `:1110-1112` |
| `physLoc` | `≤ 0` | unchanged | ditto |
| `rez` | **`-1`** | **at once `0`**, no resolution change | `:1115-1117` |
| `rez` | `< MIN_REZ (0)` or `> MAX_REZ (7)` | **`-1`** = error | `:1120-1122` |
| `rez` | 0…7 | set resolution, Line-A + VT-52 re-initialised | `:1148-1163` |
| `videlmode` | `-1` with `rez == FALCON_REZ` (3) | mode **not** changed | `:1131-1143` |
| `videlmode` | ≠ `-1` with `rez == 3` | `vfixmode` + `Srealloc` if needed | ditto |
| special case | `logLoc == 0 && physLoc == 0 && rez == 3` | screen memory is **reallocated** | `:1134-1141` |

The resolution values (`include/biosdefs.h:124-133`): `ST_LOW` 0, `ST_MEDIUM` 1,
`ST_HIGH` 2, `FALCON_REZ` 3, `TT_MEDIUM` 4, **5 not assigned**, `TT_HIGH` 6,
`TT_LOW` 7.

→ 8 `rez` values + 2 error classes + 2 pointer classes × 2 + 2 `videlmode` classes
= **16 values**.

### 2.2 `Cursconf` (0x15) — `function`

`cursconf`, `bios/vt52.c:893-915`. A `switch` **without `default`**; an
unknown value is a no-op returning 0.

| Value | Effect | Evidence |
|---|---|---|
| 0 | cursor invisible | `:896-898` |
| 1 | cursor visible | `:899-901` |
| 2 | blinking **off** (`v_stat_0 &= ~M_CFLASH`) | `:902-904` |
| 3 | blinking **on** | `:905-907` |
| 4 | set blink period = `LOBYTE(operand)` | `:908-910` |
| 5 | **return** blink period (`v_period`) | `:911-912` |
| other | no-op, returns 0 | `:913-914` |

→ 6 values + 1 fallback class.

### 2.3 `Setcolor` (0x07) — `color`

`setcolor`, `bios/screen.c:1192-1202` → `atari_setcolor`. The
query convention: `color == -1` only reads; any other value writes and returns
the **old** one. `colorNum` is an index into the ST-compatible
palette registers.

→ 2 classes (`-1` / write).

### 2.4 `Keytbl` (0x10) — the three `-1` pointers

`keytbl`, `bios/ikbd.c:122-134`: each of the three pointers is checked
**individually** against `(UBYTE*)-1` (`:124,127,130`); only a pointer ≠ `-1` overwrites.
The return value is **always** `&current_keytbl`.

→ 2 classes × 3 pointers = **6 values**, so 8 combinations.

### 2.5 `Iorec` (0x0E) — `devno`

`iorec`, `bios/xbios.c:336-348`:

| Value | Device |
|---|---|
| 0 | RS-232 (`rs232iorecptr`) |
| 1 | IKBD (`&ikbdiorec`) |
| 2 | MIDI (`&midiiorec`) |
| other | **`-1`** (`:345-346`) |

→ 3 values + 1 error class. **Not answered at all in NewTOS** — `Iorec(0)`
returns `0x0E` there.

### 2.6 `Bconmap` (0x2C) — `dev`

`bconmap`, `bios/serport.c:1082-...`:

| Value | Effect | Evidence |
|---|---|---|
| **−1** | return the currently mapped device number | `:1089-1090` |
| **−2** | return a pointer to `bconmap_root` | `:1092-1093` |
| `dev − 6 < 0` or `≥ maptabsize` | **`0`** = invalid | `:1095-1097` |
| 6 … 6+`maptabsize`−1 | switch, return the old number | `:1099-...` |

→ 2 special values + n device numbers + 1 error class.
NewTOS **always** returns `0x2c` (`system.rs:94-...`), the
"not present" value — also for −1 and −2.

### 2.7 `Kbrate` (0x23) / `Setprt` (0x21) / `Blitmode` (0x40) / `Dosound` (0x20)

All four follow the TOS query convention "negative value = read only":

| Opcode | Query value | Return |
|---|---|---|
| 0x23 `Kbrate(initial, repeat)` | each `< 0` | packed **old** value `(initial<<8)\|repeat` |
| 0x21 `Setprt(config)` | `-1` | **old** configuration value |
| 0x40 `Blitmode(mode)` | `-1` | status word |
| 0x20 `Dosound(ptr)` | `-1` | pointer to the running sound pointer |

NewTOS: `Kbrate` and `Setprt` real (`system.rs:206-...`, `:242-...`),
`Blitmode` fixed `0x0000` (`:52-55`), `Dosound` fixed `0` (`:162-165`).

→ 2 classes × 4 opcodes = **8 values**.

### 2.8 `Giaccess` (0x1C) — register + write bit

`Giaccess(data, register)`: bit 7 of `register` = write, else read;
bits 0–3 select one of the 16 PSG registers. **Fixed `0` in NewTOS**
(`system.rs`, 2026-09-14 snapshot) — there is no YM2149.

→ 16 registers × 2 directions = **32 values**.

### 2.9 **Not surveyed** — the device groups

For the following groups the opcode level is complete (§1.1), the
sub-function level is **not examined**:

| Group | Opcodes | open question |
|---|---|---|
| TT shifter | 0x50–0x57 | `EsetShift`/`EsetBank`/`EsetGray`/`EsetSmear` each have a `-1` query; value ranges not surveyed |
| Videl | 0x58–0x5B, 0x5D–0x5F | `VsetMode` has a bit mask (resolution, colour depth, interlace …); `VsetSync` a mode mask; not surveyed |
| DSP | 0x60–0x7F | 32 opcodes, each with its own parameters; not surveyed |
| DMA sound | 0x80–0x8D | `Soundcmd`, `Setsndmode`, `Devconnect`, `Buffoper`, `Sndstatus` each have a mode value; not surveyed |
| Floppy/DMA | 0x08–0x0A, 0x13, 0x29–0x2B | parameters are geometry values; `Flopfmt`'s `virgin`/`interlv` are modes; not surveyed |
| MFP | 0x0D, 0x1A, 0x1B, 0x1F | `Mfpint`/`Jdisint`/`Jenabint` take an interrupt number 0…15; `Xbtimer` a timer number 0…3. **Only the range is surveyed, not the handling.** |
| `NVMaccess` 0x2E | — | `type` 0 = read, 1 = write, 2 = **reset** (zeroes the user area, then rewrites the checksum on the TT or writes the init block `nvram_init` on other machines; it runs before the argument check but after the `has_nvram` test): `references/emutos/bios/nvram.c:146-170`; spec `docs/api/xbios/2e-nvmaccess.md` (corrected in SPEC08; this row said "2 = delete, not checked against the source") |
| `Protobt` 0x12 | — | `serialno`/`disktype`/`execflag` each have a `-1` special value (not checked against the source; NewTOS implements the function, `floppy.rs`) |
| `Rsconf` 0x0F | — | six parameters, each with a `-1` query (not checked against the source; NewTOS implements it, `system.rs:279-...`) |
| `Initmous` 0x00 | — | `type` 0…4 (not checked against the source) |

**This is the honest limit of this inventory.** Whoever builds the case table
must survey these groups afterwards — the opcode list above is complete for that.

### 2.10 Sum of the **surveyed** sub-function values

| Carrier | Values | Fallback classes |
|---|---|---|
| `Setscreen` `rez` + pointers + `videlmode` | 16 | 2 |
| `Cursconf` `function` | 6 | 1 |
| `Giaccess` (16 registers × read/write) | 32 | — |
| `Keytbl` (3 pointers × `-1`/set) | 6 | — |
| `Bconmap` `dev` (−1, −2) | 2 | 1 |
| `Iorec` `devno` | 3 | 1 |
| `Kbrate`/`Setprt`/`Blitmode`/`Dosound` query convention | 8 | — |
| `Setcolor` `color` (−1 / write) | 2 | — |
| **Sum (surveyed)** | **75** | **5** |
| **not surveyed** | **≥ 60 opcodes of the device groups** (§2.9) | — |

**So: 142 slots, 103 occupied; for 8 of them the sub-functions are
surveyed (75 values + 5 fallback classes), for the remaining device groups
they are not. Plus 1 error class of the opcode level — and it is
unusual in the XBIOS: it returns the function number, not `EINVFN`.**

---

## 3. What a complete case table must cover

1. **All 103 occupied numbers** on the success path — with the caveat that a
   function whose success return happens to equal its number cannot be told from
   "not implemented".
2. **All 39 `xbios_unimpl` slots** — they must return the number.
3. **At least two numbers > 0x8D** — likewise the number.
4. The surveyed sub-functions of §2.1–2.8.
5. The groups not surveyed in §2.9 — **only after a re-survey**.

### Sections for the measurement table

**A — freely measurable.** `Physbase` 0x02, `Logbase` 0x03, `Getrez` 0x04,
`Setcolor(n,-1)` 0x07, `Random` 0x11, `Cursconf(5,0)` 0x15, `Gettime` 0x17,
`Giaccess` 0x1C, `Kbdvbase` 0x22, `Kbrate(-1,-1)` 0x23, `Bconmap(-1)` 0x2C,
`Blitmode(-1)` 0x40, `Setprt(-1)` 0x21, `Iorec(0..3)` 0x0E, all
`xbios_unimpl` slots, all numbers > 0x8D.

**B — blocking.** `Vsync` 0x25 (waits up to one frame — finite, but
time-dependent).

**C — changes the state fundamentally.** `Setscreen` 0x05, `Setpalette` 0x06,
`Setcolor` with a value, `Settime` 0x16, `Bioskeys` 0x18, `Keytbl` with pointers,
`Bconmap` with a device number, `Supexec` 0x26 (runs foreign code),
`Floprd`/`Flopwr`/`Flopfmt` 0x08–0x0A, `Protobt` 0x12, `NVMaccess` 0x2E,
all Videl and TT shifter opcodes (resolution change).

**D — only by screen dump or on real hardware.** `Cursconf` 0–4,
`Scrdmp` 0x14, all sound and DSP opcodes.

---

## 4. Evidence

* Vector table: `bios/xbios.c:1285-1515`; `xbios_ent` `:1517`;
  `LAST_ENTRY` `:1273-1283`; `DBG_XBIOS` wrapper `:1267-1271`
* `xbios_do_unimpl`: `bios/xbios.c:1251-1257`; call `bios/vectors.S:1366-1370`
* Trap 14 entry: `bios/vectors.S:1275-1277`; common dispatcher
  `:1282-1333`; range check `:1324-1326`; return path `:1334-1359`
* `Setscreen`: `bios/screen.c:1102-1166`; resolution constants
  `include/biosdefs.h:124-133`
* `Cursconf`: `bios/vt52.c:893-915`
* `Setcolor`: `bios/screen.c:1192-1202`
* `Keytbl`: `bios/ikbd.c:122-134`
* `Iorec`: `bios/xbios.c:336-348`
* `Bconmap`: `bios/serport.c:1082-...`; `BCONMAP_START_HANDLE`
  `bios/serport.h:121`
* Profile gates: `include/config.h` (evaluated with `cc -E -dM -Iinclude -DTARGET_512`)
* NewTOS dispatcher: `tos-api/src/xbios/mod.rs` (`dispatch`)

## Open points

* The NewTOS columns, line numbers and counts are the snapshot of 2026-09-14
  (HEAD `19871c0`), not re-read at main (inferred stale: for example
  `Iorec`, `Giaccess`, `Dosound`, `Bioskeys`, `Mfpint` have since been
  implemented; see their per-function files). Not corrected in SPEC08 (scope: the
  `NVMaccess` row).
* The `nvram.c` cite in the `NVMaccess` row was read in this run
  (`references/emutos/bios/nvram.c:146-170`); the other "not checked against the
  source" rows of §2.9 are unchanged.
