# YM2149 PSG group — XBIOS 0x1C / 0x1D / 0x1E / 0x20

> Spec for the call-level PSG of NewTOS (SND06, owner decision 2026-11-27: option **A + E**).
> Source: EmuTOS @ `1a7484ab` (`references/emutos/`), the oracle build's configuration from
> `references/emutos-oracle/1a7484ab/`. Cite-never-paste: no C bodies; registers and bytes as data.
> The choices the source does not settle (O1-O8) were decided by the owner on 2026-11-27 ("as
> recommended", `TASK/SND06.md`, "Owner decisions 2026-11-27 (spec for A+E)"); section 1a states them
> as decided. Options and costs: `docs/analysis/snd06-spec-2026-11-27.md` §3.
>
> **Basis labels used below.** **C** = read in the EmuTOS source this run, `file:line` given.
> **M** = measured on the oracle, run cited. **N** = read in the NewTOS tree, `file:line@symbol` given.
> **H** = hypothesis: cross-reference or inference, **not** a contract statement until a measured run
> (section 9) confirms it. A row without C or M is never load-bearing.

## 1. What is decided and what it means

The decision (`TASK/SND06.md`, "Owner decisions 2026-11-27"):

- **A — the four calls answer as the oracle at the call level:** a 16-byte register image behind
  `Giaccess`/`Ongibit`/`Offgibit`, port A and B bits, the `Dosound` pointer and query, and the 50 Hz script
  interpreter running over time. **No renderer:** a chip tone from a register or a script is not played.
- **E — the bell and the key click play a native tone** through the existing sound backend
  (`tos-api/src/xbios/sound.rs`, the PWM jack). Waveform may differ from the oracle's; the difference is a row in
  `docs/DEVIATIONS.md`.
- Programs that write the chip at its bus address (`$FFFF8800`) are not a target; no chip model, no bus address
  (the `CLAUDE.md` non-goal stays; ADR-012 amendment 2026-11-27 in `docs/MEMORY.md`).
- A chip renderer (option B) only when a program needs chip tones.

**Reference build vs. NewTOS today.** The reference build (`make 512`, oracle ROM `COUNTRY=de`) has
`CONF_WITH_YM2149` = 1 (`references/emutos-oracle/1a7484ab/include/config.h:980-981`, the default; the only
0-setting, `:704-705`, sits in the `!CONF_ATARI_HARDWARE` block, and `CONF_ATARI_HARDWARE` defaults to 1,
`:665-667`; the oracle's `emutos.map:749-752` links `_giaccess`, `_ongibit`, `_offgibit`, `_dosound`) — **C**.
Before SND06 NewTOS answered as the `#else` branch (`references/emutos/bios/sound.c:110-112,157-159`): `Giaccess`
and `Dosound` returned 0, `Ongibit`/`Offgibit` did nothing. Measured difference then: `Giaccess(0,7)` oracle `0xC0`,
NewTOS 0; `Giaccess(0,14)` oracle `0xA7` (TT profile) / `0x27` (Falcon-TC profile), NewTOS 0
(`measurements/measurement-2026-11-17-snd05-test/tosdump/bios-r1/tosdiff-EMUTOS-1a7484ab-BIOS.txt:9-13`,
`…-BIOS-falcontc.txt:12-16`) — **M**. **Implemented (SND06):** `tos-api/src/xbios/psg.rs:307@giaccess` and the
other three calls, reached through `tos-api/src/xbios/system.rs:108@giaccess` (the trap arguments) from the
dispatcher `tos-api/src/xbios/mod.rs:130@GIACCESS` — **N**.

**Measured (SND06).** The permanent probe `tosdump/probes/psprobe.c` (section 9) ran on the pinned oracle, profiles
TT and Falcon-TC, and on NewTOS (QEMU raspi4b): `measurements/measurement-2026-11-27-snd06/RUNINFO.TXT`. Every
statement below that was **H** and that a probe line decides is now **M**, with the line id (A01 … F20) of
`PSPROBE.LOG`. No oracle line contradicts a decided statement of this spec.

## 1a. The decisions O1-O8 (owner, 2026-11-27; all as recommended)

| Id | Decision | Where it acts |
|---|---|---|
| O1 | The script is read **in place by the tick**, not copied at the call | §3.4, §8 |
| O2 | A byte outside both BDOS pools **ends the script** (`sndtable = NULL`), checked **per byte**; a **read bound per step** applies (its size is the developer's, recorded as a deviation row) | §3.4, §8 |
| O3 | A `Dosound` argument is a **query** iff negative as a 64-bit value or equal to `0xFFFFFFFF`; a zero-extended `0x80000000..0xFFFFFFFE` is a pointer (differs from the oracle's `(LONG)` test) | §3.3 |
| O4 | The native tone is **summed** into the backend output with saturation, also while DMA sound plays; no `Soundcmd` attenuation is applied to it | §7.3 |
| O5 | `_SND` stays `0x14`, `SND_PSG` clear | §8 |
| O6 | Port A boots as `0x27` (bit 7 clear; `_MCH` is `0xFFFFFFFF`) | §4 |
| O7 | Lost 50 Hz steps are **credited**, with a bound per interrupt | §3.5, §8 |
| O8 | Bell and key click run **through the interpreter** as on EmuTOS **plus** the native tone | §5, §7 |

## 2. Call table

Function numbers and vector order: `references/emutos/bios/xbios.c:1323-1325` (`VEC(xbios_1c, giaccess)`,
`VEC(xbios_1d, offgibit)`, `VEC(xbios_1e, ongibit)`) and `:1331` (`xbios_20`, `dosound`); `VEC` resolves to the
function itself unless `DBG_XBIOS` (`:1267-1271`); the `xbios_1c`…`xbios_20` wrappers exist only under
`DBG_XBIOS` (`:615-684`) — **C**. **Correction (SND06 follow-up):** the earlier text of this file headed the
second section "`Ongibit` / `Offgibit` (0x1D / 0x1E)". The table order above gives **0x1D = Offgibit**,
**0x1E = Ongibit**.

| ID | Name | Args (each a WORD unless stated) | Return | Source |
|---:|------|----------------------------------|--------|--------|
| 0x1C | `Giaccess(data, reg)` | `data`, `reg` | LONG: the register byte read back, zero-extended (0..255) | `references/emutos/bios/sound.c:94-113` |
| 0x1D | `Offgibit(mask)` | `mask` | void | `references/emutos/bios/sound.c:130-143` |
| 0x1E | `Ongibit(mask)` | `mask` | void | `references/emutos/bios/sound.c:115-128` |
| 0x20 | `Dosound(table)` | pointer | LONG: the previous script pointer | `references/emutos/bios/sound.c:145-160` |

The dumper's argument shapes (`"ww"` for `Giaccess`, `"p"` for `Dosound`): `tosdump/core/cases.c:3810-3811@Giaccess` — **N**.
Zero-extension of the return: `PSG->control` is a `UBYTE` (`references/emutos/bios/psg.h:16-20`) assigned to a
`LONG` (`sound.c:98,106`) — **C**; measured `0xC0`, not sign-extended — **M** (above).

## 3. Observables of the four calls (option A)

### 3.1 `Giaccess(data, reg)`

1. Selects register `reg & 0xF` (`sound.c:101`). Bits 4..6 of `reg` and bits above the low byte of `data` are never
   inspected — **C** (`:101-105`).
2. If `reg & 0x80` (`GIACCESS_WRITE`, `references/emutos/bios/sound.h:19`) the low byte of `data` is written
   (`sound.c:102-105`) — **C**.
3. Always returns the byte read from the selected register **after** the write (`:106,109`) — **C**. So a write
   returns the register read back.
4. IPL 7 around the access (`:100,107`) — **C**. NewTOS equivalent: traps run with IRQs masked, so the 50 Hz
   interpreter (section 4) cannot interleave — **N** (`tos-api/src/xbios/sound.rs:418@with` doc; the same
   reasoning as there).
5. **What a read after a write returns, and what bits a register keeps** (unused high bits of registers 1, 3, 5, 6,
   8, 9, 10, 13) is chip behaviour, **not in EmuTOS**. Hatari 2.6.1 is the oracle's chip model
   (`docs/analysis/ORACLE.md:22`). **Measured** (psprobe B00-B15, both profiles): a write returns the written byte
   unmasked; a later `Giaccess` read returns the kept bits only — `& 0x0F` for registers 1, 3, 5, 13, `& 0x1F` for
   6, 8, 9, 10, all eight bits for 0, 2, 4, 7, 11, 12, 15 (14 not written by part B; its eight bits by part D) —
   **M**. The high byte of `data` and bits 4..6 of `reg` are ignored (C01-C04), and without bit 7 nothing is
   stored (C05) — **M**.

### 3.2 `Ongibit(mask)` / `Offgibit(mask)`

- Both: IPL 7; select register 14 (`PSG_PORT_A`, `references/emutos/bios/psg.h:36`); read it into a `WORD`; combine
  with the `WORD` argument; write the low byte back (`sound.c:115-128` for `Ongibit`, `:130-143` for `Offgibit`) — **C**.
- `Ongibit`: `port_a |= mask` (`sound.c:124`). `Offgibit`: `port_a &= mask` (`:139`) — the argument is the mask to
  **keep**, so to clear a bit one passes its complement (`offgibit(~GI_STROBE)`, `references/emutos/bios/parport.c:93`)
  — **C**. Only the low 8 bits of `mask` matter (the register read is a `UBYTE`, the written value is truncated to
  `UBYTE`, `sound.c:123-125`) — **C**.
- Neither touches any register but 14 and returns nothing observable (void) — **C**. NewTOS returns 0 in `x0`
  (`tos-api/src/xbios/psg.rs:323@offgibit`) — **N**. OR / AND on the low byte measured (psprobe D01-D08) — **M**.

### 3.3 `Dosound(table)`

- `oldtable = sndtable`; if `(LONG)table >= 0` then `sndtable = table; snddelay = 0`; returns `oldtable`
  (`sound.c:148-156`) — **C**.
- So: **any negative value is the query** (not only -1) and changes nothing; `table == NULL` is *installed* and stops
  playback; a non-negative pointer starts the script at the next interpreter run; there is no validity check of the
  pointer (`:150-154`) — **C**.
- The returned pointer is the **current script position**, because the interpreter advances `sndtable` (`:212`); it is
  `NULL` when idle and again after a script ended (`:86`, `:208-209`) — **C**. Measured: `Dosound(-1)` at boot is
  equal on oracle and NewTOS (`tosdump/cases/bios-r1.tsv:132@Dosound`, per-case file `measurements/measurement-2026-11-11-bios-full/per-case.tsv`,
  row `bios-r1 BIOS 132` EQUAL) — **M**; the value is NULL (psprobe A02) — **M**. `-2` is a query too, `NULL`
  stops a running script and returns its position (F16, F17) — **M**.
- NewTOS pointer width: the table pointer is an LP64 user address; the `(LONG) < 0` test of the source needs an ABI
  rule. **Decided (O3):** query iff `v as i64 < 0` or `v == 0xFFFF_FFFF` (the rule `Keytbl` uses for its `-1`,
  `tos-api/src/xbios/keytbl.rs:105@is_keep`) — **N**. A zero-extended `0x8000_0000..=0xFFFF_FFFE` is installed as a
  pointer, where the oracle's `(LONG)` test calls it a query: a documented difference; the probe records it (psprobe
  F19: the oracle keeps the running script, NewTOS installs `0x80000000`, which lies outside both pools, so the
  script ends at its first byte, O2) — **M**.

### 3.4 The script interpreter (`sndirq`)

One run per 50 Hz step; reads bytes in place from the program's table (`references/emutos/bios/sound.c:163-213`):

1. `sndtable == NULL`: nothing. `snddelay != 0`: decrement, return (`:168-177`) — **C**.
2. Loop while the instruction byte (unsigned) is `<= 0x80`: read a data byte. `0x80`: store the data byte as `sndtmp`
   and continue (`:178-185`). Any other value is a register number: select it and write the data byte
   (`:187,193`). **Register 7** is written through a mask: `(current & 0xC0) | (data & 0x3F)` — the two port
   direction bits keep their value (`:188-191`; masks `references/emutos/bios/psg.h:26-31`) — **C**.
3. Instruction `0x81`: next three bytes are register, increment, end value; `sndtmp += increment` (a `UBYTE`, wraps at
   8 bits, `sound.c:51,200`); write it to the register; if it differs from the end value rewind the read pointer by 4
   so the same instruction runs at the next step (`:197-204`). One step per 20 ms; the delay counter is **not** set,
   so the commands after it run at the step following the end value — **C**; measured with an 8-bit wrap
   (`f0 + 8` → `f8 00 08 10`, then the commands after it, psprobe F06) — **M**. An increment that never reaches the
   end value repeats forever (F07, 20 steps at `+2`) — **M**. `sndtmp` survives the end of a script: a `0x81`
   without a `0x80` ramps on from the last value (F08) — **M**. The `0x81` write is **not** masked for register 7:
   a ramp there overwrites the port-direction bits (F09) — **M** (`:199` writes `sndtmp` directly, **C**).
4. Instruction `> 0x81`: the next byte is a delay count; `snddelay = byte`; a delay of 0 ends the script
   (`code = NULL`) (`:205-210`) — **C**. With delay `n` the commands after it run at the `n + 1`-th following step
   (reasoned from `:172-176,207`; measured for `n` = 0, 1, 2, 5 and for `0xFE`, psprobe F01-F05) — **M**.
5. `sndtable = code` (`:212`) — **C**.
6. Register numbers 16..0x7F pass the `<= 0x80` test and are written to the selector unmasked (`:187`); what the chip
   does with them is not in EmuTOS. **Measured** (F10/F11): writes to `0x10`, `0x1F`, `0x7F` change no register
   (no alias of 0 or 15) — **M**. NewTOS drops them.
7. The interpreter touches only the registers the script names and `sndtmp`; ports A and B change only when a script
   writes register 14 or 15 (`:178-195`) — **C**.

### 3.5 Timing: 50 Hz out of the 200 Hz counter

- `sndirq` is called from the Timer C handler inside the branch that runs on every 4th interrupt
  (`rol.w _timer_c_sieve` / `jpl timerc_end`, `references/emutos/bios/vectors.S:521`; `jsr _sndirq` under
  `#if CONF_WITH_YM2149`, `:536-538`) — **C**. The sieve is `0x1111` after boot step "Enable 50 Hz processing"
  (`references/emutos/bios/bios.c:463`), so the first run is the 3rd interrupt after that line (reasoned from
  the rotate, **H**), and **no step runs before it** (`WORD timer_c_sieve;` is 0, `references/emutos/bios/mfp.c:191`)
  — **C**. A run is thus 20 ms of `_hz_200` ticks.
- NewTOS: the 200 Hz counter is `tos-api/src/bios/tick.rs:80@advance`; the interpreter runs from the kernel's timer
  interrupt on every board (`kernel/src/drivers/gic.rs:230@psg`), on the multiples of 4 of `_hz_200`
  (`tos-api/src/xbios/psg.rs:364@sieve_steps`, the rule of `kernel/src/key_repeat.rs:188@sieve_steps`), crediting
  late steps up to 16 per interrupt (O7) — **N**. The observable is *time*: with delay `n`, a command runs
  `(n+1) * 4` `_hz_200` ticks after the previous run (measured in steps, F01-F05) — **M**; the phase of the first
  step against `_hz_200` is not observable by a program that cannot see the tick (H). On both sides the first
  change came within one step of the call (F01-F20, "next-step") — **M**.

## 4. The register image and its boot values

The image holds 16 bytes, addressed by `reg & 0xF` (`sound.c:101`), plus `sndtable`, `snddelay`, `sndtmp`
(`sound.c:49-51`). Global, not per process (EmuTOS has one chip) — **C**.

Boot sequence (`snd_init`, called at `references/emutos/bios/bios.c:446-447`; `sound.c:69-92`):

| Register | Value after boot | Basis |
|---|---|---|
| 7 (mixer / port directions) | `0xC0` (`PSG_PORTB_OUTPUT | PSG_PORTA_OUTPUT`, `sound.c:78-79`; `references/emutos/bios/psg.h:26-27`) | C, and **M** (`Giaccess(0,7)` = 192, both profiles) |
| 14 (port A) | `0x07` (both floppies deselected, side 0), `| 0x80` if `cookie_mch` is TT or Mega STe (`sound.c:72-75,82-83`, `HAS_LAN_PORT` `:65`) | C |
| 14 after `parport_init` | `| 0x20` (strobe high) (`references/emutos/bios/parport.c:111-112`; `CONF_WITH_PRINTER_PORT` default 1, `references/emutos-oracle/1a7484ab/include/config.h:987-989`) | C |
| 14 measured | `0xA7` (TT) and `0x27` (Falcon-TC) | M |
| 15 (port B) | **not written by EmuTOS** at boot; reads `0x00` on the oracle | M (psprobe A01, both profiles) |
| 0-6, 8-13 | **not written by EmuTOS** at boot; all read `0x00` on the oracle | M (psprobe A01, both profiles) |

`sndtable` = NULL (`sound.c:86`) — **C**. The bits 3 (RTS) and 4 (DTR) of port A are not written by EmuTOS code
outside the calls and the scripts (only `bios/sound.c`, `parport.c`, `floppy.c`, `dsp.c` name the PSG: searched with
`/usr/bin/grep -rn "PSG->\|PSG_" bios`); `floppy.c` and `dsp.c` write port A directly and have no NewTOS
counterpart (no floppy, no DSP) — **C** for the files, **I** for the consequence.

**Port A bit 7 on NewTOS** depends on `_MCH`: `HAS_LAN_PORT` is true only for TT and Mega STe (`sound.c:65`); NewTOS's
`_MCH` is `0xFFFFFFFF` (`docs/COMPATIBILITY.md:1657`), so the same rule gives `0x27` — the Falcon-TC column. **Decided (O6):** NewTOS boots port A as `0x27`; the TT column
of case 129 then differs by bit 7, cause `_MCH`.

**Port A / B bits** (`references/emutos/include/biosdefs.h:199-206`, **C**): 0 floppy side, 1 drive A, 2 drive B,
3 RTS, 4 DTR, 5 strobe, 6 GPO, 7 `GI_SCCPORT` (TT/Mega STe: set to select the serial rather than the LAN port;
Falcon: set resets the IDE interface, `sound.c:54-63`). Bit 4 is also the Falcon DSP reset line
(`references/emutos/bios/dsp.c:704-719`). **On NewTOS every bit is storage only:** it reads back what was written,
nothing is driven (no floppy, RS-232 handshake lines, Centronics port, SCC/LAN/IDE select or DSP on the Pi) — **I**,
consistent with the existing statement of the earlier version of this file (edge case 2).

Mixer register layout: bits 7/6 select port B / port A as output (`references/emutos/bios/psg.h:26-28`), bits 0-2 tone mask, 3-5 noise mask
(`references/emutos/bios/psg.h:29-31`) — **C** as masks. The meaning "0 = enabled" is the chip's, not in EmuTOS.

PSG register map (reference; widths are the chip's, not in EmuTOS): 0/1 channel A period lo/hi(4), 2/3 B, 4/5 C,
6 noise period, 7 mixer and port direction, 8-10 volume A-C, 11/12 envelope period lo/hi, 13 envelope shape,
14 port A, 15 port B. EmuTOS names only registers 7, 14, 15 (`references/emutos/bios/psg.h:35-37`); the rest appear as raw numbers in the
two built-in scripts (`sound.c:215-247`).

## 5. Who writes the image besides the calls (option A + E)

| Writer | Effect on the image | Source |
|---|---|---|
| `bellsnd` installed by `do_bell` | reg 0 = `0x34`, 1 = 0, 2-6 = 0, 7 = `0xFE` (through the mask: ports kept, tone/noise bits `0x3E`), 8 = `0x10`, 9 = 10 = 0, 11 = 0, 12 = 16, 13 = 9, then stop. The whole script runs in **one** interpreter step (no delay instruction except the final `0xFF, 0`) | `sound.c:215-231`, `:256-261` — **C** |
| `keyclicksnd` installed by `do_keyclick` | reg 0 = `0x3B`, 1-6 = 0, 7 = `0xFE`, 8 = 16, 13 = 3, 11 = `0x80`, 12 = 1; registers 9 and 10 are **not** written; then stop | `sound.c:233-247`, `:263-268` — **C** |
| both | `dosound(...)`: `sndtable = <script>; snddelay = 0` — **replaces a running script of a program**; `Dosound(-1)` right after returns the script's address until the next 50 Hz step has run it (then NULL) | `sound.c:152-153,259,266` — **C** |

Consequences the oracle shows and NewTOS must keep under A (**C** as to mechanism): after a BEL, `Giaccess` reads of
registers 0-13 return `34 00 00 00 00 00 00 fe 10 00 00 00 10 09` (psprobe E03) — **M**; a bell cuts off a program's
running `Dosound` tune, also 55 steps later nothing of it has run (E07-E09) — **M**; `Dosound(-1)` right after the BEL
returns a non-NULL address (the address itself differs by design, ROM vs NewTOS; class "non-null pointer") and NULL
three steps later (E02, E04) — **M**; with `conterm` bit 2 clear nothing is installed (E05, E06) — **M**. The key
click's side is not driven by the probe (no key injection, part G); its mechanism is the same `dosound` (**C**).
**Decided (O8):** NewTOS does this the same way — the bell and the click install the built-in script **into the
interpreter** and additionally start the native tone (section 7) — so the image, the pointer and the tune cut-off
conform. The kernel's two built-in scripts are published read-only to EL0 (`usermem::expose`), so `Dosound(-1)` returns a readable address.

## 6. Errors, edge cases

- No error return in any of the four (**C**: no error path in `sound.c:94-160`).
- A write of any value to any register 0..15 is accepted (**C**); there is no read-only register in the code.
- `Ongibit`/`Offgibit` on a NewTOS image: all eight bits writable, see §4.
- A program that writes the chip at `$FFFF8800` takes a bus error on NewTOS as for every unmapped hardware address
  (ADR-012, out of scope here; owner decision 3).

## 7. E — bell and key click: trigger points and the native tone

### 7.1 Where EmuTOS rings the bell (all **C**)

| Trigger | Path | Source |
|---|---|---|
| BEL (0x07) written to the console in the **normal** VT52 state | `Bconout(2, 7)` → `cputc` → `normal_ascii` → `cntl_tab[0]` = `do_bell` → `if (conterm & 4) bell()` → `bell_hook` → `do_bell` of `sound.c` → `dosound(bellsnd)` | `references/emutos/bios/chardev.c:91-95`; `bios/vt52.c:142-156,166-201,129`, `:213-218`; `bios/sound.c:251-261` |
| BEL inside an escape sequence | consumed by the escape state, **no bell** | `bios/vt52.c:242-254` (`esc_ch1` acts only on letters; it resets the state to normal first); the state change into it `:188-190` |
| AES click on no object in a form | `Bconout(2, 0x07)` | `references/emutos/aes/gemfmlib.c:333` |
| GEMDOS console type-ahead full | `Bconout(h, 7)` | `references/emutos/bdos/console.c:239` |
| `Bconout(5, 7)` (raw console) | `ascii_out`, **no** control interpretation, no bell | `bios/chardev.c:97-106` |
| the only direct caller of `bell()` | `vt52.c:216` | `/usr/bin/grep -rn "bell()" bios aes desk bdos vdi cli` — **C** |

`conterm` bit 2 (value 4) enables the console bell; boot value is 7 (`references/emutos/bios/ikbd.c:1100`,
"keyclick, key repeat & system bell on by default") — **C**. NewTOS: `do_bell` already tests the bit
(`tos-api/src/vdi/escape.rs:694@do_bell`, `CONTERM_BELL` `:58@CONTERM_BELL`) and calls `bell()`
(`tos-api/src/vdi/escape.rs:706@bell`), which since SND06 calls `tos-api/src/xbios/psg.rs:397@bell`; the AES click calls `bconout_handle(2, 0x07)`
(`tos-api/src/aes/form.rs:671@bconout_handle`); the console type-ahead bell constant is `tos-api/src/gemdos/console.rs:660@BEL` (its use not read further here) — **N**. The `bell()` of NewTOS is therefore the **one** call site
for E's bell: every EmuTOS trigger above that exists on NewTOS already ends in it.

### 7.2 Where EmuTOS plays the key click (all **C**)

The click is called through `_keyclick` (`references/emutos/bios/vectors.S:1430-1437`: scancode in `d0`, jump
through `kcl_hook`), default `do_keyclick` (`sound.c:263-268`, scancode ignored), only `if (conterm & 1)`:

| Trigger | Source |
|---|---|
| a non-modifier key **make** that is not a dead key / half an Alt-numpad sequence (`ascii < 0` returns before the click) | `references/emutos/bios/ikbd.c:889-895` |
| completion of an Alt-numpad character, **on the Alt release** (`goto push_value`) | `ikbd.c:788-797` (jumps into `:893-895`) |
| CapsLock **make** (once; not at its break) | `ikbd.c:844-847`; not for other modifiers |
| each **key repeat** that fires (also with `conterm` bit 1 only gating the repeat itself) | `ikbd.c:493-496` inside `do_key_repeat` |
| `MACHINE_AMIGA` CapsLock **release** | `ikbd.c:800-803` (inside `#ifdef MACHINE_AMIGA`), not the reference build |

Other release events never click: the release branch calls `keyclick` only through the Alt-numpad completion and the Amiga CapsLock case (`ikbd.c:777-823`, read for these two calls) — **C**.

NewTOS key path (**N**): `kernel/src/ikbd.rs:284@make` (non-modifier make, queued), `kernel/src/ikbd.rs:283@is_modifier`
(modifier branch: CapsLock make is here), `kernel/src/ikbd.rs:341@poll_repeat` (a repeat that returns a key word).
Dead keys and the Alt-numpad are not modelled (`kernel/src/ikbd.rs:26@dead`, module comment: "dead-key handling come from
EmuTOS later"), so on NewTOS every non-modifier make clicks; a conformance difference only once dead keys exist.
`conterm` is read through `tos-api/src/bios/chardev.rs:484@current_conterm` (bits 0..3, `CONTERM_DOCUMENTED`), which
exposes the key-repeat bit (`:473@CONTERM_KEY_REPEAT`); the key-click bit is
`tos-api/src/xbios/psg.rs:47@CONTERM_KEY_CLICK` (SND06). The click points (SND06): `kernel/src/ikbd.rs:277@click_on_make`
in the decoder (non-modifier make, CapsLock make) and `:415@click_if_enabled` from `poll_repeat` — **N**.
**Default is audible:** `conterm` boots as 7 (`tos-api/src/bdos/process/loader.rs:1118@CONTERM_DEFAULT`), so with E every
key press clicks and every repeat clicks, on the real Pi's jack, unless a program clears bit 0 — **N**.

### 7.3 What the native tone must keep and may change

Must keep (**C** for the EmuTOS behaviour, derived rule for NewTOS):

1. The **trigger set** above and the `conterm` gating: bell iff `conterm & 4` at the BEL; click iff `conterm & 1` at
   the key event. Nothing sounds when the bit is clear.
2. **Non-blocking:** the call returns at once, as `dosound` only stores a pointer (`sound.c:145-160`).
3. **Retrigger replaces:** a second bell/click while one sounds starts again from its beginning; a click cuts a bell
   and vice versa (they share `sndtable`, `sound.c:152-153`). Under the decided O8 this falls out of the
   interpreter; native tone state is one voice.
4. **Independent of `Locksnd` and of DMA sound state** in the sense that the PSG is a separate chip on the oracle
   (`docs/api/xbios/_dmasound-group.md:184-186`): a program holding the DMA lock or playing a DMA buffer still gets
   the bell (mixing rule O4, decided: sum into the ring with saturation, no attenuation applied).
5. Only when a **sound backend** exists (`tos-api/src/xbios/sound.rs:448@available`): on QEMU
   (`aarch64-virt`, and `raspi4b` where the probe fails) the backend never initialises, so the bell stays silent
   there — the image and pointer effects of section 5 are backend-independent (**N**,
   `tos-api/src/xbios/sound.rs:1-12@Availability` module comment).

May differ (the DEVIATIONS row): waveform, pitch, duration, loudness, envelope shape. EmuTOS's bell and click are the
chip tone made by registers 0/1 (period `0x034` bell, `0x03B` click), the hardware envelope (period `0x1000` bell,
`0x0180` click; shapes 9 and 3) at mixer `0xFE` (only channel A tone) (`sound.c:215-247`, **C** as register values).
The pitch, the length and the level they produce depend on the chip's clock and curves, which are **not in any
source of this repository** (`docs/analysis/snd06-psg-calls-2026-11-20.md` §4.1) — so a numeric match is neither
possible nor claimed: the native tone's numbers are the developer's choice and are documented, not derived. The click
is shorter than the bell on the oracle (envelope period `0x0180` against `0x1000`, **C** as values); keeping "click is
shorter than the bell" is advisable (**H**). **NewTOS's numbers (SND06):** a square wave, its level falling linearly
from a quarter of full scale to 0 — bell 1 000 Hz for 250 ms, click 2 000 Hz for 8 ms
(`tos-api/src/xbios/sound.rs:809@BELL_HZ`), summed into the output (O4); recorded in `docs/DEVIATIONS.md`.

## 8. NewTOS localization (implemented, SND06)

| Function / place | What it does | Source |
|---|---|---|
| `tos-api/src/xbios/psg.rs:307@giaccess`, `:323@offgibit`, `:330@ongibit`, `:348@dosound` | the four calls on the image; `data`/`reg`/`mask` as WORDs, `table` as a 64-bit value (query rule O3, `:340@is_query`) | **N** |
| `tos-api/src/xbios/system.rs:108@giaccess`, `:113@offgibit`, `:118@ongibit`, `:124@dosound`; `tos-api/src/xbios/mod.rs:130@GIACCESS` | take `&TrapArgs`, read `data`/`reg`/`mask` as WORDs and `table` as a 64-bit value, call `psg` | **N** |
| `tos-api/src/xbios/psg.rs:83@Psg` | the image, `sndtable`/`snddelay`/`sndtmp`, the boot values (O6), the interpreter step `:119@step`, the kept-bit table `:60@KEPT` | **N** |
| `tos-api/src/xbios/psg.rs:211@BELLSND`, `:258@scripts_user_va` | the two built-in scripts in a page of their own, published read-only to every process at the first bell or click after the boot published the stand-in PDs | **N** |
| 200 Hz tick: `kernel/src/drivers/gic.rs:230@psg` → `tos-api/src/xbios/psg.rs:372@tick` | the 50 Hz step on every board; every elapsed step credited up to `MAX_STEPS_PER_TICK` = 16 per interrupt (O7) | **N** |
| user-memory read of the script | in place, per byte, through `tos-api/src/bdos/process/usermem.rs:358@pool_kva` or the built-in page (`tos-api/src/xbios/psg.rs:290@script_byte`); a byte outside both pools ends the script, one step reads at most `STEP_READ_MAX` = 1 024 bytes (O1/O2) | **N** |
| `tos-api/src/vdi/escape.rs:706@bell` | calls `psg::bell()` | **N** |
| `kernel/src/ikbd.rs:277@click_on_make` (before the decoder's `match`: non-modifier make, CapsLock make), `:341@poll_repeat` (repeat fires) | call `psg::keyclick()` when `current_conterm() & 1` (`:415@click_if_enabled`) | **N** |
| native tone in the backend | `tos-api/src/xbios/sound.rs:869@tone` queues it; `tick_locked` starts the transport for it and writes it from the first rewritable slot; `fill` sums it with saturation (`:945@fill`) | **N** |
| `_SND` | stays `0x14`, `SND_PSG` clear (O5, decided) | `docs/COMPATIBILITY.md:1659` |

Concurrency (**N**, `tos-api/src/xbios/psg.rs:1-40@Concurrency` module comment): traps run IRQs masked, so a trap
(`Giaccess`) never interleaves with the tick; the tick never waits on the state (`try_with`) and credits a step it
could not run at the next tick. `keyclick()` is reached from the key decoder (a trap or EL1 code), never from the tick.

## 9. The probe that measures STOP-1, and what stays for tosdiff

**Existing table cases** (query only, `tosdump/cases/bios-r1.tsv`): 128 `Giaccess(0,7)`, 129 `Giaccess(0,14)`, 132
`Dosound(-1)` (`:128,129,132`). Before SND06 128 and 129 DIFF, 132 EQUAL. After the change 128/132 must be EQUAL on both
profiles and 129 EQUAL on Falcon-TC (TT differs by bit 7, O6) — measured so on the SND06 branch
(`measurements/measurement-2026-11-27-snd06/RUNINFO.TXT`).

**Why a probe.** Round-1 call tables refuse every write ("ROUND 1 = QUERIES ONLY", `tosdump/cases/bios-r1.tsv:14-18@QUERIES`),
`Ongibit`/`Offgibit` are excluded by name (`tosdump/core/cases.c:3882-3884@Offgibit`), `Giaccess` admits only a read
(`:4073-4075@CR_GIACCESS`), and a `+` prelude is accepted only in a disk table as an `Rwabs` read
(`docs/TOS-REFERENCE-DUMPER.md:798-808`). Scripts, waits and key injection are not expressible. The owner decided
(`TASK/SND06.md`, 2026-11-27): a **permanent probe** measures STOP-1, like `tosdump/probes/snprobe.c` (header:
same C source on both sides, mintlib bindings, a text log; precedent `tosdump/probes/hkprobe.c`).

**Probe `tosdump/probes/psprobe.c`** (log `PSPROBE.LOG`, written once at the end; built and run like `snprobe`:
`make -C tosdump psprobe-m68k`, `psprobe-newtos`, `tosdump/probes/run-psprobe.sh`; profiles TT and Falcon-TC on the
oracle).
The same C source runs on both sides; it restores every register it changes. Parts, with what each reads:

| Part | Calls | Reads (logged) | Turns into M (from H) |
|---|---|---|---|
| A boot | `Giaccess(0, r)` r = 0..15 (read only), `Dosound(-1)` | the 16 bytes at boot; the idle pointer | boot values of regs 0-6, 8-13, 15 (§4, no EmuTOS source); idle `Dosound(-1)` = 0 (§3.3) |
| B write | for r in 0..13, 15 (not 14): `Giaccess(v, r\|0x80)` with v = 0xFF, then 0x55, 0xAA, 0x00; the return value; `Giaccess(0, r)` read after; restore | write return and the later read per register | return = unmasked written byte; later read masked; per-register masks (§3.1.5) |
| C forms | `Giaccess(0xFF00+v, r+0x80)`; `reg` with bits 4..6 set (`0x17`, `0x47`, `0x7E`) | read-back of the addressed register | high byte of `data` and bits 4..6 of `reg` ignored (§3.1.1) |
| D port A | `Ongibit(0)`, `Offgibit(0xFFFF)`, `Ongibit(0x40)`, `Offgibit(~0x40)` (bit 6, GPO, no hardware side effect on either side), reads of reg 14 each time; restore | reg 14 after each | OR / AND semantics, the low-8-bit rule, no-op combinations (§3.2) |
| E bell | `Bconout(2,7)` then at once `Dosound(-1)`; wait >= 3 steps by `_hz_200` read in `Supexec` ($4BA); `Giaccess(0,r)` r = 0..13; `Dosound(-1)`; again with `conterm` ($484, `Supexec`) bit 2 cleared (restore) | pointer class (null / non-null), the image after, the pointer back to 0, gating by bit 2 | image after a bell (§5); pointer non-NULL then NULL; gating (§7.1) |
| F script | a script in the probe's own memory: (1) `reg 0 := a; 0xFF delay n; reg 0 := b; 0xFF 0` for n = 0, 1, 2, 5, polling reg 0 and `_hz_200` to timestamp the change, `Dosound(-1)` between; (2) `0x80 start; 0x81 reg inc end` ramps incl. wrap past 255 and an `inc = 0` ramp with an unreachable end, sampled over >= 20 steps; (3) a script writing reg `0x10`, `0x7F` then reg 0 visible; (4) `Dosound(NULL)`, `Dosound(-1)`, `Dosound(-2)`, `Dosound(0x80000000)`; a script that edits its own table after the call | steps per delay; ramp values and 8-bit wrap; the `0x81` loop; out-of-range register; NULL installs; the query range; in-place read (table edit seen) | §3.4.3, §3.4.4, §3.4.6, §3.3 (query range), O1; the NewTOS-only rows (O3, O2) logged as documented differences |
| G key click | not driven (no key injection in a probe): the click path stays read-only evidence | none | stays H |

**Acceptance:** `PSPROBE.LOG` of NewTOS equals the oracle's line by line for parts A-F, with these classes: pointer
values are "null / non-null / offset from the table" (addresses differ by design); times are in 50 Hz steps (`_hz_200` / 4);
the O3 line and an out-of-pool or over-bound script (not run on the oracle) are the documented differences. The
oracle's `PSPROBE.LOG` is committed as the reference. The tone has no oracle case; acceptance of E is the owner's
ear on the real Pi plus part E for the image side. **Result (SND06):** NewTOS's log equals the Falcon-TC oracle's
line by line except F19 (the O3 difference); against TT it differs in addition by port A bit 7 (O6) in the lines
that print register 14 (`measurements/measurement-2026-11-27-snd06/RUNINFO.TXT`).

**Follow-up ticket (STOP-2, for the lead to open; scope):** a call-table kind that may issue `Giaccess` writes,
`Ongibit`/`Offgibit`, supply a script buffer from the table (a `+fill`-style prelude), wait a stated number of 50 Hz
steps (`Vsync` or an `_hz_200` delay) and write `conterm` through `Supexec`; with it the cases of parts A-F move from
the probe to tosdiff. Key injection (part G) stays out of it.

## 10. Cross-references

- `docs/analysis/snd06-psg-calls-2026-11-20.md` (what the calls do, register by register; options A-D),
  `docs/analysis/snd06-magic-and-programs-2026-11-27.md` (MagiC comparison, program survey: no program in the trees
  produces sound through the chip; `ioctl(TIOCMGET)` reads port A bits 3/4 and nothing else),
  `docs/analysis/snd06-spec-2026-11-27.md` (owner choices, ADR-012 amendment draft).
- `docs/api/xbios/_dispatcher.md §3` — the `#else`-branch `0` return is distinct from the `xbios_unimpl` function-number return.
- `docs/api/xbios/_dmasound-group.md` — DMA sound; the PSG is a different chip (`:184-186`).
- Compendium / Profibuch: not present in `references/`; cross-check deferred.
- One reader on the oracle side of this group: mintlib `ioctl(TIOCMGET)` (`Giaccess(0, 14)`, bits 3 and 4 → RTS, DTR):
  its source is in the gitignored Applications tree, cited in the analysis of 2026-11-27 §2.1.

## 11. Open points

- **STOP-1: closed (SND06).** The chip's boot values, the write return versus a later read, the kept-bit masks and
  script register numbers 16..0x7F were measured on the pinned oracle by `psprobe` (§9;
  `measurements/measurement-2026-11-27-snd06/RUNINFO.TXT`) — Hatari 2.6.1's chip model, not silicon.
- **STOP-2 (tool, no longer blocking):** `TASK/TOOL71.md`; the cases move to tosdiff when it lands.
- The decisions O1-O8 are made (§1a); no owner choice remains. The sizes of the per-step read bound (1 024 bytes) and
  the per-interrupt step bound (16), and the tone's waveform, pitch, length and level, are recorded in
  `docs/DEVIATIONS.md`.

Still inferred (labelled **H** or **I** above): the first sieve step is the 3rd interrupt (§3.5); port bits are storage
only (§4, by decision); the key-click side of §5 (not driven by the probe); `click shorter than bell` (§7.3, kept by
NewTOS's numbers).

Out-of-scope observations:

- `references/emutos/include/config.h:1791` ties `CONF_WITH_EASTER_EGG` to `CONF_WITH_YM2149` (not read further).
- Floppy (`floppy.c`) and DSP-reset (`dsp.c`) writes to port A have no NewTOS counterpart; `parport.c` uses the calls
  for the Centronics strobe (`CONF_WITH_PRINTER_PORT`), which NewTOS does not run.
