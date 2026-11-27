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
  (the `CLAUDE.md` non-goal stays; ADR-012 gets an amendment, draft in the analysis §2).
- A chip renderer (option B) only when a program needs chip tones.

**Reference build vs. NewTOS today.** The reference build (`make 512`, oracle ROM `COUNTRY=de`) has
`CONF_WITH_YM2149` = 1 (`references/emutos-oracle/1a7484ab/include/config.h:980-981`, the default; the only
0-setting, `:704-705`, sits in the `!CONF_ATARI_HARDWARE` block, and `CONF_ATARI_HARDWARE` defaults to 1,
`:665-667`; the oracle's `emutos.map:749-752` links `_giaccess`, `_ongibit`, `_offgibit`, `_dosound`) — **C**.
NewTOS answers as the `#else` branch (`references/emutos/bios/sound.c:110-112,157-159`): `Giaccess` and `Dosound`
return 0, `Ongibit`/`Offgibit` do nothing (`tos-api/src/xbios/system.rs:108@giaccess`, `:113@offgibit`,
`:118@ongibit`, `:124@dosound`) — **N**. Measured difference today: `Giaccess(0,7)` oracle `0xC0`, NewTOS 0;
`Giaccess(0,14)` oracle `0xA7` (TT profile) / `0x27` (Falcon-TC profile), NewTOS 0
(`measurements/measurement-2026-11-17-snd05-test/tosdump/bios-r1/tosdiff-EMUTOS-1a7484ab-BIOS.txt:9-13`,
`…-BIOS-falcontc.txt:12-16`) — **M**.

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
   interpreter (section 4) cannot interleave — **N** (`tos-api/src/xbios/sound.rs:398@with` doc; the same
   reasoning as there).
5. **What a read after a write returns, and what bits a register keeps** (unused high bits of registers 1, 3, 5, 6,
   8, 9, 10, 13) is chip behaviour, **not in EmuTOS**. Hatari 2.6.1 is the oracle's chip model
   (`docs/analysis/ORACLE.md:22`); its source (upstream tag `v2.6.1`, its PSG module, read through the web, not a
   pinned local tree) stores the written byte unmasked for the immediate read-back and masks the stored copy
   (`&0x0F` registers 1, 3, 5, 13; `&0x1F` registers 6, 8, 9, 10; none on 0, 2, 4, 7, 11, 12, 14, 15), so a
   *second* `Giaccess` read of the same register returns the masked value — **H**. **Not a contract statement.**
   STOP-1 (section 11): measure it on the oracle before the register image is written (cases G4/G5, section 9).

### 3.2 `Ongibit(mask)` / `Offgibit(mask)`

- Both: IPL 7; select register 14 (`PSG_PORT_A`, `references/emutos/bios/psg.h:36`); read it into a `WORD`; combine
  with the `WORD` argument; write the low byte back (`sound.c:115-128` for `Ongibit`, `:130-143` for `Offgibit`) — **C**.
- `Ongibit`: `port_a |= mask` (`sound.c:124`). `Offgibit`: `port_a &= mask` (`:139`) — the argument is the mask to
  **keep**, so to clear a bit one passes its complement (`offgibit(~GI_STROBE)`, `references/emutos/bios/parport.c:93`)
  — **C**. Only the low 8 bits of `mask` matter (the register read is a `UBYTE`, the written value is truncated to
  `UBYTE`, `sound.c:123-125`) — **C**.
- Neither touches any register but 14 and returns nothing observable (void) — **C**. NewTOS returns 0 in `x0`
  (the same as today, `tos-api/src/xbios/system.rs:113@offgibit`) — **N**.

### 3.3 `Dosound(table)`

- `oldtable = sndtable`; if `(LONG)table >= 0` then `sndtable = table; snddelay = 0`; returns `oldtable`
  (`sound.c:148-156`) — **C**.
- So: **any negative value is the query** (not only -1) and changes nothing; `table == NULL` is *installed* and stops
  playback; a non-negative pointer starts the script at the next interpreter run; there is no validity check of the
  pointer (`:150-154`) — **C**.
- The returned pointer is the **current script position**, because the interpreter advances `sndtable` (`:212`); it is
  `NULL` when idle and again after a script ended (`:86`, `:208-209`) — **C**. Measured: `Dosound(-1)` at boot is
  equal on oracle and NewTOS (`tosdump/cases/bios-r1.tsv:132@Dosound`, per-case file `measurements/measurement-2026-11-11-bios-full/per-case.tsv`,
  row `bios-r1 BIOS 132` EQUAL) — **M**; the value itself is not printed (inferred 0, **H**).
- NewTOS pointer width: the table pointer is an LP64 user address; the `(LONG) < 0` test of the source needs an ABI
  rule. **Decided (O3):** query iff `v as i64 < 0` or `v == 0xFFFF_FFFF` (the rule `Keytbl` uses for its `-1`,
  `tos-api/src/xbios/keytbl.rs:105@is_keep`) — **N**. A zero-extended `0x8000_0000..=0xFFFF_FFFE` is installed as a
  pointer, where the oracle's `(LONG)` test calls it a query: a documented difference; the probe records it (section 9,
  part F).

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
   so the commands after it run at the step following the end value — **C**. An increment that never reaches the end
   value repeats forever — **C** (`:202-203`; stated as consequence, **H** until measured).
4. Instruction `> 0x81`: the next byte is a delay count; `snddelay = byte`; a delay of 0 ends the script
   (`code = NULL`) (`:205-210`) — **C**. With delay `n` the commands after it run at the `n + 1`-th following step
   (**H**, reasoned from `:172-176,207`; the delay test sits *before* the instruction read).
5. `sndtable = code` (`:212`) — **C**.
6. Register numbers 16..0x7F pass the `<= 0x80` test and are written to the selector unmasked (`:187`); what the chip
   does with them is not in EmuTOS. Hatari ignores both write and read for an out-of-range select
   (cross-reference, **H**). NewTOS rule (to be confirmed by case S5): the write is dropped.
7. The interpreter touches only the registers the script names and `sndtmp`; ports A and B change only when a script
   writes register 14 or 15 (`:178-195`) — **C**.

### 3.5 Timing: 50 Hz out of the 200 Hz counter

- `sndirq` is called from the Timer C handler inside the branch that runs on every 4th interrupt
  (`rol.w _timer_c_sieve` / `jpl timerc_end`, `references/emutos/bios/vectors.S:521`; `jsr _sndirq` under
  `#if CONF_WITH_YM2149`, `:536-538`) — **C**. The sieve is `0x1111` after boot step "Enable 50 Hz processing"
  (`references/emutos/bios/bios.c:463`), so the first run is the 3rd interrupt after that line (reasoned from
  the rotate, **H**), and **no step runs before it** (`WORD timer_c_sieve;` is 0, `references/emutos/bios/mfp.c:191`)
  — **C**. A run is thus 20 ms of `_hz_200` ticks.
- NewTOS: the 200 Hz counter is `tos-api/src/bios/tick.rs:78@advance`; the 50 Hz half of the sieve is **not** run in
  the interrupt today (`tos-api/src/bios/tick.rs:52-55@dosound`, "`dosound` … not yet") — **N**. The key repeat already derives
  its 50 Hz steps from the counter (`kernel/src/key_repeat.rs:188@sieve_steps`, multiples of 4) — **N**. The
  observable is *time*: with delay `n`, a command runs `(n+1) * 4` `_hz_200` ticks after the previous run; the phase
  of the first step against `_hz_200` is not observable by a program that cannot see the tick (H).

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
| 15 (port B) | **not written by EmuTOS** at boot; the value is the chip's | not in source: STOP-1 (case G1) |
| 0-6, 8-13 | **not written by EmuTOS** at boot; the values are the chip's reset values | not in source: STOP-1 (case G1) |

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

Consequences the oracle shows and NewTOS must keep under A (**H** as to timing, **C** as to mechanism): after a BEL or a
key click, `Giaccess` reads of registers 0-13 return the values above (modulo the unmeasured masks of §3.1.5); a
keystroke or bell cuts off a program's running `Dosound` tune; `Dosound(-1)` between the BEL and the next 20 ms step
returns a non-NULL address (the address itself differs by design, ROM vs NewTOS; class "non-null pointer").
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
(`tos-api/src/vdi/escape.rs:692@do_bell`, `CONTERM_BELL` `:57@CONTERM_BELL`) and calls an empty `bell()`
(`tos-api/src/vdi/escape.rs:706@bell`); the AES click calls `bconout_handle(2, 0x07)`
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
(modifier branch: CapsLock make is here), `kernel/src/ikbd.rs:342@poll_repeat` (a repeat that returns a key word).
Dead keys and the Alt-numpad are not modelled (`kernel/src/ikbd.rs:26@dead`, module comment: "dead-key handling come from
EmuTOS later"), so on NewTOS every non-modifier make clicks; a conformance difference only once dead keys exist.
`conterm` is read through `tos-api/src/bios/chardev.rs:484@current_conterm` (bits 0..3, `CONTERM_DOCUMENTED`), which
exposes the key-repeat bit (`:473@CONTERM_KEY_REPEAT`) but no named key-click bit yet — **N**.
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
5. Only when a **sound backend** exists (`tos-api/src/xbios/sound.rs:430@available`): on QEMU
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
shorter than the bell" is advisable (**H**).

## 8. NewTOS localization (what the developer touches)

| Function / place | Change | Source |
|---|---|---|
| `tos-api/src/xbios/system.rs:108@giaccess`, `:113@offgibit`, `:118@ongibit`, `:124@dosound` | take `&TrapArgs`; read `data`/`reg`/`mask` as WORDs (`args.arg_u16`) and `table` as `arg_u64` | **N** (these four take no arguments today) |
| `tos-api/src/xbios/mod.rs:130@giaccess`–`:133@dosound` | pass `args` | **N** |
| new module in `tos-api/src/xbios/` (suggested name `psg.rs`) | the image, `sndtable`/`snddelay`/`sndtmp`, the interpreter step, the two built-in scripts, `bell()`/`click()` entry points | developer |
| 200 Hz tick: `kernel/src/drivers/gic.rs:230@pwm_audio` (inside the `if tick` branch, after `timer::handle_irq`) | call the 50 Hz step. **Not** under `#[cfg(feature = "board-rpi4")]`: A must work on `qemu-virt` and `raspi4b` QEMU where the tosdump cases run. Credit every elapsed step as `sieve_steps` does, up to a bound per interrupt (O7) | **N** |
| user-memory read of the script | in place through `tos-api/src/bdos/process/usermem.rs:358@pool_kva` per byte (pool memory is mapped for every process, VA = PA: `tos-api/src/bdos/process/usermem.rs:1-13@VA`); a byte outside both pools ends the script, and a per-step read bound applies (O1/O2) | **N** |
| `tos-api/src/vdi/escape.rs:706@bell` | call the new `bell()` | **N** |
| `kernel/src/ikbd.rs:283@is_modifier` (CapsLock make), `:284@make` (non-modifier make), `:342@poll_repeat` (repeat fires) | call `click()` when `current_conterm() & 1` | **N** |
| native tone in the backend | a one-voice generator entering the ring where `tos-api/src/xbios/sound.rs:807@produce` adds the per-slot sample, plus a start condition in `tick_locked` (`:927@tick_locked`) which today starts the transport only for a pending DMA buffer (`:927-945`) | **N** |
| `_SND` | stays `0x14`, `SND_PSG` clear (O5, decided) | `docs/COMPATIBILITY.md:1659` |

Concurrency (**N**, reasoning from the doc at `tos-api/src/xbios/sound.rs:398@with`): traps run IRQs masked, so a trap
(`Giaccess`) never interleaves with the tick; the tick must not wait on a lock a trap holds (`try_with` pattern of
`tos-api/src/xbios/sound.rs:920@tick`). `click()` is reached from the key decoder, which may run from a trap or the
poll; it must be callable from there without waiting on the tick.

## 9. The probe that measures STOP-1, and what stays for tosdiff

**Existing table cases** (query only, `tosdump/cases/bios-r1.tsv`): 128 `Giaccess(0,7)`, 129 `Giaccess(0,14)`, 132
`Dosound(-1)` (`:128,129,132`). Today 128 and 129 DIFF, 132 EQUAL. After the change 128/132 must be EQUAL on both
profiles and 129 EQUAL on Falcon-TC (TT differs by bit 7, O6).

**Why a probe.** Round-1 call tables refuse every write ("ROUND 1 = QUERIES ONLY", `tosdump/cases/bios-r1.tsv:14-18@QUERIES`),
`Ongibit`/`Offgibit` are excluded by name (`tosdump/core/cases.c:3882-3884@Offgibit`), `Giaccess` admits only a read
(`:4073-4075@CR_GIACCESS`), and a `+` prelude is accepted only in a disk table as an `Rwabs` read
(`docs/TOS-REFERENCE-DUMPER.md:798-808`). Scripts, waits and key injection are not expressible. The owner decided
(`TASK/SND06.md`, 2026-11-27): a **permanent probe** measures STOP-1, like `tosdump/probes/snprobe.c` (header:
same C source on both sides, mintlib bindings, a text log; precedent `tosdump/probes/hkprobe.c`).

**Probe `psprobe.c`, to be created under `tosdump/probes/`** (name proposed; log `PSPROBE.LOG`, written once at the end; built and run like
`snprobe`: an m68k build for the oracle, a NewTOS build, a `run-` script; profiles TT and Falcon-TC on the oracle).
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
ear on the real Pi plus part E for the image side. **Until the oracle run exists, the statements tagged H in §3-§5
are provisional; the developer writes the probe and runs it on the oracle first.**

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

- **STOP-1 (measurement pending, the developer's first step).** The chip's boot values of registers 0-6, 8-13, 15, the
  write return versus a later read, the unused-bit masks, and a script register number 16..0x7F are in no EmuTOS
  source. Cross-reference only: Hatari 2.6.1 PSG module (web, tag `v2.6.1`, §3.1.5). Closed by the oracle run of
  `psprobe` (§9); until then those statements are provisional (H).
- **STOP-2 (tool, no longer blocking):** the follow-up ticket of §9; the cases move to tosdiff when it lands.
- The decisions O1-O8 are made (§1a); no owner choice remains. The sizes of the per-step read bound and the per-interrupt
  step bound, and the tone's waveform, pitch, length and level, are the developer's and go into `docs/DEVIATIONS.md`.

Inferred (labelled **H** or **I** above): the first sieve step is the 3rd interrupt (§3.5); delay `n` means `n+1` steps
(§3.4.4); the infinite `0x81` loop (§3.4.3); the second-read masking (§3.1.5); out-of-range script registers
dropped (§3.4.6); port bits are storage only (§4); `Dosound(-1)` after a bell is non-NULL for ≤ 20 ms (§5);
`click shorter than bell` (§7.3).

Out-of-scope observations:

- `docs/api/xbios/_dmasound-group.md:184-190` and `:1281-1285` still quote the old `_psg-group.md` closing sentence
  ("a future NewTOS audio extension … at a reserved XBIOS slot"), now removed; their wording follows the developer's
  change, not this spec.
- The ADR-031 row for `bell_hook`/`kcl_hook` (`docs/MEMORY.md:3171`) gives the reason "no sound device yet", stale
  since SND05; the hook cells (`$5AC`, `$5B0`) stay not served (a program that installs its own bell hook is ignored,
  as today). Not decided here.
- `docs/COMPATIBILITY.md` D4 (`:1424`, "BEL makes no sound"), `docs/HARDWARE-PROFILE.md:54` and `:464` ("Dosound no-op")
  follow the developer's change.
- `references/emutos/include/config.h:1791` ties `CONF_WITH_EASTER_EGG` to `CONF_WITH_YM2149` (not read further).
- Floppy (`floppy.c`) and DSP-reset (`dsp.c`) writes to port A have no NewTOS counterpart; `parport.c` uses the calls
  for the Centronics strobe (`CONF_WITH_PRINTER_PORT`), which NewTOS does not run.
