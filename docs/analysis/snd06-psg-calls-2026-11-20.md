# SND06 — the PSG calls (`Giaccess`, `Dosound`, `Ongibit`, `Offgibit`): EmuTOS behaviour, what conformance costs on NewTOS

Date 2026-11-20. Ticket `TASK/SND06.md` (work item 1 and the ADR draft of item 2). Researcher; no code, no run, no
measurement. Dated snapshot: history, not authority.

**Labels.** *Cited* = read in a source file this run, with `file:line`. *Inferred* = reasoned from what was read;
listed again in Open points. *Not in a source of this repository* = a fact about the chip that no tree under
`references/` contains (§4.1).

EmuTOS paths are `references/emutos/...` (the pin `1a7484ab`); generated and configuration values of the oracle ROM
(`COUNTRY=de`, `make 512`) come from `references/emutos-oracle/1a7484ab/`.

## 0. Result up front

1. On the oracle all four calls act on the PSG: `CONF_WITH_YM2149` is 1
   (`references/emutos-oracle/1a7484ab/include/config.h:980-981`; `_giaccess`, `_ongibit`, `_offgibit`, `_dosound`,
   `_sndirq`, `_snd_init` are linked, `references/emutos-oracle/1a7484ab/emutos.map:748-753`). NewTOS returns the
   values of a build without one (`tos-api/src/xbios/system.rs:98@YM2149`).
2. Three of the four calls are thin register accesses (`references/emutos/bios/sound.c:94-143`). `Dosound` only
   stores a script pointer; the script is executed by `sndirq` at **50 Hz** out of the Timer C interrupt
   (`references/emutos/bios/vectors.S:499-538`), not by the VBL (the spec said VBL: corrected, §1.3).
3. What the oracle shows in `bios-r1` today: `Giaccess(0,7)` = `0xC0`, `Giaccess(0,14)` = `0xA7` (TT) / `0x27`
   (Falcon-TC), `Dosound(-1)` = 0 (EQUAL). NewTOS answers 0, 0, 0; the two `Giaccess` cases differ (§2).
4. No program of the searched trees calls any of the four. The only caller is the mintlib `ioctl(TIOCMGET)` path,
   which reads port A bits 3 and 4 (RTS, DTR) through `Giaccess(0, 14)` (§3). The ticket's argument is therefore the
   interface, not a measured user.
5. A call-level model has two halves of very different size: a **register image and the 50 Hz script interpreter**
   (small, fully oracle-testable at the call level) and a **renderer** mixed into the existing staging ring (the
   real cost; its formulas are not in any source of this repository, §4.1).
6. Questions for the owner are in §9 (verdict GAPS).

## 1. What the four calls do on EmuTOS

### 1.1 Entry, arguments, return

| Call | Number | Args (word each) | Return | Source |
|---|---|---|---|---|
| `Giaccess(data, reg)` | 0x1C | `data`, `reg` | LONG: the byte read back | `references/emutos/bios/sound.c:94-113`; table `references/emutos/bios/xbios.c:1323` |
| `Offgibit(mask)` | 0x1D | `mask` | void | `references/emutos/bios/sound.c:130-143`; `references/emutos/bios/xbios.c:1324` |
| `Ongibit(mask)` | 0x1E | `mask` | void | `references/emutos/bios/sound.c:115-128`; `references/emutos/bios/xbios.c:1325` |
| `Dosound(table)` | 0x20 | pointer | LONG: the previous `sndtable` | `references/emutos/bios/sound.c:145-160`; `references/emutos/bios/xbios.c:1331` |

The `xbios_1c` .. `xbios_20` wrappers in `references/emutos/bios/xbios.c:615-684` exist only under `#if DBG_XBIOS`
(debug traces); the table `VEC(xbios_1c, giaccess)` points at the real functions (`:1323-1331`). The word/long
argument shapes are the ones the dumper table uses (`tosdump/core/cases.c:3810-3811@Giaccess`: `"ww"` and `"p"`).

### 1.2 `Giaccess`, `Ongibit`, `Offgibit` register by register

- **`Giaccess`** (`references/emutos/bios/sound.c:94-113`): with interrupts at IPL 7 (`set_sr(0x2700)`), writes
  `reg & 0xF` to the PSG select port (`PSG->control`); if `reg & 0x80` (`GIACCESS_WRITE`,
  `references/emutos/bios/sound.h:19`) writes the low byte of `data` to `PSG->data`; then **always** reads
  `PSG->control` and returns it (zero-extended: `PSG->control` is a `UBYTE`, `references/emutos/bios/psg.h:16-22`;
  the oracle's measured 192 for `0xC0` is not sign-extended, §2). So a write returns the register read back after
  the write. `data` bits above the low byte and `reg` bits 4-6 are ignored (cited by what the code uses; the code
  never inspects them).
- **`Ongibit`** (`references/emutos/bios/sound.c:115-128`): IPL 7; select register 14 (`PSG_PORT_A`,
  `references/emutos/bios/psg.h:36`), read it, OR the `WORD` argument into it, write the low byte back.
- **`Offgibit`** (`references/emutos/bios/sound.c:130-143`): the same with AND. The argument is the *mask to keep*:
  to clear a bit one passes its complement (`offgibit(~GI_STROBE)`, `references/emutos/bios/parport.c:93`).
- The only registers these three touch besides the selector: any of 0-15 for `Giaccess`, register 14 for the other
  two. The PSG register map (0-1 / 2-3 / 4-5 tone A/B/C, 6 noise, 7 mixer and port direction, 8-10 volume, 11-12
  envelope period, 13 envelope shape, 14 port A, 15 port B) is the one `_psg-group.md` carries; the EmuTOS source
  itself names only the registers it uses (7, 14, 15 in `references/emutos/bios/psg.h:35-37`, the rest as raw numbers
  in the sound scripts, §1.4).
- Mixer register layout used by EmuTOS: bits 7 / 6 select port B / port A as output
  (`references/emutos/bios/psg.h:26-28`), bits 0-2 tone mask, bits 3-5 noise mask (`:29-31`). Cited as masks only;
  the meaning "0 = enabled" is the chip's, §4.1.

**Port A bits** (`references/emutos/include/biosdefs.h:199-206`): 0 floppy side, 1 drive A, 2 drive B, 3 RTS,
4 DTR, 5 strobe, 6 GPO, 7 `GI_SCCPORT`. Meaning of bit 7: TT and Mega STe: normally set to select the serial rather
than the LAN port; Falcon: setting it resets the IDE interface (`references/emutos/bios/sound.c:54-63`). Bit 4 is
also the Falcon DSP reset line in `dsp_execboot` (`references/emutos/bios/dsp.c:704-719`, mask `0x10`).

### 1.3 `Dosound` and the script interpreter

- **`dosound`** (`references/emutos/bios/sound.c:145-160`): `oldtable = sndtable`; if `(LONG)table >= 0`, then
  `sndtable = table; snddelay = 0`; returns `oldtable`. So: any negative argument (not only -1) is the query and
  changes nothing; `NULL` is installed and stops playback; a positive pointer starts the script on the next
  interpreter run. There is no validity check of the pointer. The old table is returned as the *current script
  position*, because `sndirq` advances `sndtable` (`:212`); `sndtable` is `NULL` when idle or after the end
  (`:86`, `:208-209`).
- **Timing source.** `sndirq` is called from the Timer C handler, inside the branch that runs only on every 4th call
  of the 200 Hz tick (`rol.w _timer_c_sieve` / `jpl timerc_end`, `references/emutos/bios/vectors.S:499-538`; the
  sieve is set to `0x1111` at `references/emutos/bios/bios.c:463`, comment "Enable 50 Hz processing"). Call is
  `#if CONF_WITH_YM2149` (`:536-539`). The interval is 20 ms of the 200 Hz counter. The spec's "run by the sound IRQ
  from the VBL" was wrong; corrected in `docs/api/xbios/_psg-group.md`.
- **Interpreter** (`references/emutos/bios/sound.c:163-213`), one run per 50 Hz call; reads bytes in place from the
  caller's table:
  1. `sndtable == NULL`: nothing. `snddelay != 0`: decrement, return (`:168-177`).
  2. Loop while the instruction byte is `<= 0x80` (unsigned): read a data byte. `0x80`: store the data byte as the
     start value `sndtmp` for a following `0x81` and continue (`:178-185`). Any other value `0..0x7F` is a PSG
     register number: select it and write the data byte (`:187`, `:193`). Register 7 is written through a mask:
     the two port-direction bits keep their current value, the other six come from the script
     (`(tmp & PSG_PORT_MASK) | (data & PSG_MIXER_MASK)`, `:188-191`).
  3. Instruction `0x81`: next three bytes are register, increment, end value; adds the increment to `sndtmp`, writes
     it to the register, and if it differs from the end value rewinds the pointer by 4 to run the same instruction
     at the next call (`:197-204`). One step per 20 ms; no delay is set.
  4. Any instruction `> 0x81`: the next byte is a delay in ticks; `snddelay = byte`; a delay of 0 ends the script
     (`code = NULL`) (`:205-210`). With delay `n` the commands after it run at the `(n + 1)`-th following call
     (inferred from `:172-176`, `:207`).
  5. `sndtable = code` (`:212`).
- Register numbers 16..0x7F also pass the `<= 0x80` test and are written to the selector unmasked (`:187`); what the
  chip does with them is the chip's (inferred: the selector uses the low 4 bits, the same as `Giaccess`).
- The interpreter touches only registers the script names, plus `sndtmp`. It does not touch port A or B unless a
  script writes register 14/15.

### 1.4 Who calls the four inside EmuTOS

| Caller | What | Source |
|---|---|---|
| `snd_init` (boot) | selector 7 := `0xC0` (port A and B output), selector 14 := `0x07` (both floppies deselected, side 0), `|= 0x80` if `cookie_mch` is TT or Mega STe; `sndtable = NULL`; installs `bell_hook = do_bell`, `kcl_hook = do_keyclick` (the hooks are installed even without a PSG) | `references/emutos/bios/sound.c:69-92`, `:65`; called at `references/emutos/bios/bios.c:446-447` |
| bell | `bell()` calls `protect_v(bell_hook)`; `do_bell` plays `bellsnd` through `dosound` (replacing any running script: `sndtable = bellsnd`, `snddelay = 0`, `:152-153`) | `references/emutos/bios/sound.c:251-261`; the VT52 handler: `if (conterm & 4) bell()`, `references/emutos/bios/vt52.c:213-218` |
| key click | assembly `_keyclick` loads `kcl_hook` and jumps with the scancode in `d0`; `do_keyclick` plays `keyclicksnd` through `dosound`; called by the keyboard code when `conterm & 1` | `references/emutos/bios/vectors.S:1430-1437`, `references/emutos/bios/sound.c:263-268`, `references/emutos/bios/ikbd.c:495-496`, `:894-895` (also `:801-802`, `:845-846` for CAPS) |
| `Bconout(2, 7)` from the AES | not a PSG call by itself: console path to the VT52 bell | `references/emutos/aes/gemfmlib.c:333` |
| parallel port (`prnout`) | `Giaccess(0, 7|read)`, `Giaccess(a|0x80 on bit 7, 7|write)`, `Giaccess(c, 15|write)`, then `offgibit(~GI_STROBE)`, `ongibit(GI_STROBE)`; `parport_init`: `ongibit(GI_STROBE)` (`CONF_WITH_PRINTER_PORT`, default 1: `references/emutos-oracle/1a7484ab/include/config.h:987-989`) | `references/emutos/bios/parport.c:60-112` |
| floppy (`set_psg_porta`) | writes port A bits 0-2 **directly** (`PSG->control`/`PSG->data`), not through the calls | `references/emutos/bios/floppy.c:1400-1420` |
| Falcon DSP reset | writes port A bit 4 directly | `references/emutos/bios/dsp.c:704-719` |
| `_SND` | bit `SND_PSG` (0x01) set `#if CONF_WITH_YM2149` | `references/emutos/bios/machine.c:413-415`, `references/emutos/include/cookie.h:81` |

The two sound scripts (`references/emutos/bios/sound.c:215-247`), as data:

- `bellsnd`: reg0 = `0x34`, reg1 = 0 (channel A period `0x034`); reg2-5 = 0; reg6 = 0; reg7 = `0xFE` (only tone A
  enabled); reg8 = `0x10` (channel A uses the envelope); reg9 = reg10 = 0; reg11 = 0, reg12 = 16 (envelope period
  `0x1000`); reg13 = 9; then `0xFF, 0` (stop).
- `keyclicksnd`: reg0 = `0x3B`, reg1 = 0; reg2-6 = 0; reg7 = `0xFE`; reg8 = 16; reg13 = 3; reg11 = `0x80`, reg12 = 1
  (envelope period `0x0180`); then `0xFF, 0`.

Both use the hardware envelope; that is how a click or bell ends without a delay instruction.

## 2. What the oracle returns today, and NewTOS

Tables and cases (`tosdump/cases/bios-r1.tsv:127-132@Giaccess`; argument filters and exclusions at
`tosdump/core/cases.c:3731@CR_GIACCESS`, `:3810-3811@Giaccess`, `:3882-3884@Offgibit`, `:4073-4075@CR_GIACCESS`; coverage list
`tosdump/cases/COVERAGE-BIOS.md:108-112@Giaccess`):

| Case | Call | Oracle TT | Oracle Falcon-TC | NewTOS | Status |
|---|---|---|---|---|---|
| 128 | `Giaccess(0, 7)` | `0xC0` (192) | `0xC0` (192) | 0 | DIFF |
| 129 | `Giaccess(0, 14)` | `0xA7` (167) | `0x27` (39) | 0 | DIFF |
| 132 | `Dosound(-1)` | equal | equal | 0 | EQUAL (case absent from the diff files; `measurements/measurement-2026-11-11-bios-full/per-case.tsv` row `bios-r1 BIOS 132`: `EQUAL`) |
| — | `Offgibit`, `Ongibit`, any `Giaccess` write | excluded ("writes PSG port A (drive select, strobe)", `tosdump/core/cases.c:3882-3884@Offgibit`; `Giaccess` only reads: `:4073-4075`) | — | — | no case |

Values: TT and Falcon-TC columns from `measurements/measurement-2026-11-17-snd05-test/tosdump/bios-r1/tosdiff-EMUTOS-1a7484ab-BIOS.txt:9-13`
and `measurements/measurement-2026-11-17-snd05-test/tosdump/bios-r1/tosdiff-EMUTOS-1a7484ab-BIOS-falcontc.txt:12-16`. The **last committed** `bios-r1` run is
`measurements/measurement-2026-11-20-xbios11-test/serial/tables/wt-bios-r1/tosdiff-EMUTOS-1a7484ab-BIOS.txt:12-16`
(TT profile, same two cases, same values; that run has no Falcon-TC diff file).

Reading the values against the source (inferred): `0xC0` is the mixer after `snd_init`'s write of
`PSG_PORTB_OUTPUT | PSG_PORTA_OUTPUT` (`references/emutos/bios/sound.c:78-79`), tone and noise bits 0; `0xA7` is
`0x07 | 0x80` (TT: `HAS_LAN_PORT`, `:65`, `:74-75`) `| 0x20` (the strobe `parport_init` sets high,
`references/emutos/bios/parport.c:111-112`); `0x27` the Falcon value without bit 7. The `Dosound(-1)` answer is the
idle `sndtable`, `NULL`, equal to NewTOS's 0 (inferred from EQUAL; the value itself is not printed in the diff).

NewTOS: `tos-api/src/xbios/system.rs:108@giaccess` returns 0, `:113@offgibit`, `:118@ongibit` do nothing,
`:124@dosound` returns 0; dispatch `tos-api/src/xbios/mod.rs:130@giaccess`. `_SND` is `0x14`
(`docs/COMPATIBILITY.md:1657`, ADR-012 amendment 2026-11-12). No row in `docs/DEVIATIONS.md` names the four calls
(SPEC07; `/usr/bin/grep` of the file for `Giaccess`, `Ongibit`, `Dosound` and `port A` finds nothing: read now).
`docs/COMPATIBILITY.md:1423-1429` (D4) records "BEL makes no sound" and refers to the bell hook.

## 3. Which programs call them

Searched with `/usr/bin/grep -rIn -i -E "\b(giaccess|dosound|ongibit|offgibit)\b"`: `sdk/` (includes `sdk/apps/`,
`sdk/overlays/`, `sdk/examples/`, `sdk/libc/`), `programs/`, `tosdump/`, and the gitignored **Applications tree
of the main checkout** (`/Volumes/Daten/Development/PiRusTOS/Applications`, present: `cflib-git`, `Conquer-VDI`,
`doom-wad`, `doomgeneric`, `ldg-2`, `ldg-src`, `mintlib-src`, `pml-2.03`, `qed`, `thing-neo-codeSVN-r62`,
Vanilla-Conquer-Atari-ST, `windom-1.21.3`, `z-tools`). The worktree has no Applications directory of its own; it was
searched in the main tree, read only. `hardware/` and `sd-card-backup-*/` were not searched.

Result, 12 files:

- Headers and syscall tables only: osbind.h, ostruct.h and cookie.h (mint include dir) (`C_DYJD` — an unrelated
  cookie), syscalls.master of mintlib, in the mintlib-0.60.1 sources of the Applications tree and the SDK copies under sdk/libc/mintlib and sdk/libc/overlay.
- **One real caller:** ioctl.c line 303 in sdk/libc/mintlib/unix (not in the worktree, read in the main tree) (and the original in the Applications tree): `TIOCMGET` on the
  serial character device (`st_rdev == 257`) reads `Giaccess(0, 14)` and derives `TIOCM_RTS` from bit 3 and
  `TIOCM_DTR` from bit 4 (`:304-306`). Any ported program that uses `ioctl(TIOCMGET)` on that device reaches it.
- Not found in any executable source: `sdk/apps/*`, `sdk/overlays/*`, `sdk/examples/*` (incl. `sndtone.c`, which
  uses the Falcon calls), `programs/*`, DOOM, TeraDesk, QED, HypView. `trap #14` assembly hits in Thing
  (mcode.s line 38 and two siblings in the Thing sources) are `Supexec` (function 38), not the PSG calls.
- **"No local source" gap.** The standard image's executables come from the recipes of `tools/make-sd-image.sh`
  (apps from `sdk/apps/<app>/` and `sdk/zview`, `sdk/ldg`; the `.NCP/.NAP` examples via `build_example` from
  `sdk/examples/` and `sdk/libc/tests/`, e.g. lines 72-92, 237-334). I read those lines and the sample listing; I
  did not walk every `build_example` line to its source, and the image carries no `<image>.manifest` of the
  standard image in the tree I read (the manifests found are the test cards of `measurement-2026-11-17-snd05-test`:
  `SNDTONE.NCP`, `NEWDESK.INF`). The statement is therefore "no source on the searched trees calls them", not
  "the gap is empty by construction".

Consequence (inferred): the reason to build the interface is conformance and ported-program discovery (`_SND`,
`Dosound` for a game or tracker), not a regression of a present program. Atari-native binaries (the m68k layer is a
later phase) are where games and trackers would use `Dosound`/`Giaccess` (inferred; no source).

## 4. A call-level model of the PSG: what it holds, renders, and how it feeds the backend

### 4.1 What cannot be cited

No tree under `references/` holds a YM2149 datasheet or an emulation of one: `references/datasheets/` has only the
BCM2711 PDF; EmuTOS never models the chip, it only addresses it; Hatari (the oracle's chip model) exists here only as a
binary (`docs/analysis/ORACLE.md:22`), not as source. Hence the following are **not in a source of this repository**
and a developer must not take them from memory: the master clock and the tone/noise/envelope divider formulas, the
noise generator's polynomial, the 4-bit volume curve (and the envelope's 5-bit step), the read-back masks of each
register (unused high bits), the behaviour on out-of-range register numbers, and the analogue mixing of the three
channels. The register *image* and the *interpreter* above are fully cited; the *renderer* needs a source first (the
owner supplies a datasheet, or a measured oracle reference is made; §9 Q7).

### 4.2 What the model holds

(From the call interface; cited where the EmuTOS code fixes it.)

- 16 byte registers 0-15, addressed by `reg & 0xF` (`references/emutos/bios/sound.c:101`), read back by the
  select-port read (`:106`). Registers 14 and 15 are plain storage for the calls; their initial values follow
  `snd_init` and `parport_init` (§2: `0x07`, `+0x20`; bit 7 only when `_MCH` is TT/Mega STe; NewTOS's `_MCH` is
  `0xFFFFFFFF`, `docs/COMPATIBILITY.md:1655`, so the Falcon-TC value `0x27` is the one a conformant boot gives;
  inferred). Register 7 starts at `0xC0` (§2).
- Script state: `sndtable` (a pointer as a program sees it), `snddelay` (byte), `sndtmp` (byte)
  (`references/emutos/bios/sound.c:49-51`).
- For rendering: per channel the 12-bit period (regs 0/1, 2/3, 4/5; the high register's low 4 bits), the 5-bit noise
  period (reg 6), the mixer bits (reg 7, bits 0-5), three volume registers (4-bit level plus the envelope bit, regs
  8-10), the 16-bit envelope period (regs 11/12) and the 4-bit shape (reg 13) — field widths are the register
  contents the EmuTOS scripts write (`:215-247`: reg 1 and 12 as high bytes, reg 8 = `0x10` as the envelope bit,
  reg 13 as shape numbers 9 and 3); the widths themselves are the chip's (§4.1). Phase counters for three tones, noise
  and envelope.

### 4.3 What it would render, and where it would enter the existing backend

Existing backend entry points (SND05, `TASK/SND05.md`, receipt `TASK/SND05-STATUS-DONE.MD`):

- `tos-api/src/xbios/sound.rs:148@SoundHw`: the hardware trait (`write` into the ring, `start`, `set_range`,
  `read_index`, `clock_hz`).
- `tos-api/src/xbios/sound.rs:920@tick` → `tos-api/src/xbios/sound.rs:927@tick_locked`: the converter, run from the
  200 Hz tick; it keeps `LEAD` slots written ahead of the engine (`:70@LEAD`, 992 slots, about 20 ms at 50 kHz,
  `docs/hardware/pwm-audio.md` §12.8) and rewrites from `GUARD` (16 slots) ahead when state changes (`:961@guard`,
  `dirty`).
- `tos-api/src/xbios/sound.rs:807@produce` / `:845@fill`: per slot one pair of duty words `L R` from the program's
  buffer, or mid-level words for silence (`:771@duty`).
- `kernel/src/drivers/bcm2711/pwm_audio.rs:203@init` (clock, DMA channel 5, two chained control blocks over the ring,
  sets `_SND`), `:275@tick`, called from `kernel/src/drivers/gic.rs:230@pwm_audio` on every 200 Hz tick, ahead of
  the EL0 gate.
- One ring, one DMA channel, one PWM FIFO, one `range` (= one sample rate) for both stereo channels
  (`tos-api/src/xbios/sound.rs:355@Engine`, `:60@RING_WORDS`; `docs/hardware/pwm-audio.md` §12.1).

How a PSG renderer would plug in (**design inference; nothing of it is read from a source**):

1. **Mix point.** In `produce` the slot's two words come from `duty(sample, range)`. A PSG sample (mono, replicated
   to L and R as on the ST output) is added to the DMA sample as signed 16-bit before `duty`, with saturation; with
   no DMA frame the DMA term is 0. That is the one place both sources meet; there is no second ring or channel to
   open.
2. **State change latency.** A `Giaccess` write would set `dirty` like the DMA calls do, so the ring is rewritten
   from `GUARD` ahead of the engine (0.3 ms at 50 kHz) instead of after the 20 ms lead. The renderer's phase state
   would have to be rewound to the guard slot or accept a small phase discontinuity at the write (not decided; a
   per-slot snapshot of the PSG state is the exact variant, a phase jump the cheap one).
3. **Transport start.** Today `tick_locked` starts the DMA engine only when a DMA buffer start is pending
   (`:927-945`, `r.start_pending`); a PSG-only program would need a second start condition ("PSG audible") and an
   idle rule that stops filling when the PSG is silent (today `e.silent >= SLOTS` skips filling, `:845-870`,
   `:955-980`; the silence test must count PSG activity).
4. **Rate.** The ring runs at the rate the DMA registers select (6285 .. 50066 Hz STe, Falcon prescales:
   `tos-api/src/xbios/sound.rs:137@STE_RATES`, `Regs::range`). The PSG has its own time base independent of that.
   Rendering at the ring rate is simple but aliases at the low STe rates (whether the bell's pitch fits below the Nyquist of 6 285 Hz needs the chip's clock,
   not citable, §4.1); an alternative is to render at the highest rate and box-filter down. Not decided.
5. **Script clock.** The 50 Hz interpreter is called every 4th 200 Hz tick (the same sieve EmuTOS uses,
   `references/emutos/bios/vectors.S:511-523`). NewTOS's 200 Hz tick exists in the IRQ handler
   (`kernel/src/drivers/gic.rs:230@pwm_audio` sits in the `if tick` branch); a tick counter is new state.
6. **Where the script is read.** EmuTOS reads the program's table in place from an interrupt
   (`references/emutos/bios/sound.c:168-180`). On NewTOS the 200 Hz tick may interrupt any process's address space
   and the length of a script is not known at `Dosound` time (it ends by an instruction with a zero delay, a
   `0x81` loop may repeat). Two ways: read in place through a kernel alias like `pool_kva` (the DMA converter reads
   the program buffer that way, `tos-api/src/xbios/sound.rs:333@next_frame`), which needs a bounds rule because no
   `end` is given; or copy the script at call time by parsing to its terminator, which changes behaviour when a
   program edits the table afterwards and needs an offset-to-user-address map to return `Dosound(-1)` as a user
   pointer. This is a design point **needing deeper analysis** (STOP-1, §9 Q6).

### 4.4 Coexistence with DMA sound playing at the same time

Because both sources enter at `produce`, mixing is a per-slot sum, and a PSG tone and a DMA buffer play together at
the one range. Effects (inferred): the DMA rate changes (`Soundcmd`/`Devconnect`) also change the PSG render rate if
the renderer follows `range`; a `Buffoper` stop leaves the ring running because the PSG may still sound; `Sndstatus`
reset and `Locksnd` semantics need a decision on whether they touch the PSG (on the Falcon they do not: the PSG is a
separate chip). An *exclusive* mode (PSG xor DMA) is cheaper and is option C in §6. Whether the Falcon routes its PSG into the same output through `Soundcmd` is not read in this run; check `docs/api/xbios/_dmasound-group.md` §3 `Soundcmd` before deciding Q3.

### 4.5 What stays without a counterpart

Port A and port B bits that drive hardware the Pi does not have stay **storage only**: they read back what was
written, nothing is driven. Bit 0-2 floppy side and drives (no floppy: FAT12 out of scope), bit 3 RTS and bit 4 DTR
(the Pi's UART has no PSG-wired flow control; the mintlib `TIOCMGET` reads them back as written), bit 5 strobe and
port B (the Centronics port; `CONF_WITH_PRINTER_PORT` has no Pi device), bit 6 GPO, bit 7 SCC/LAN/IDE select, and the
DSP reset on bit 4 (no DSP). Observable consequence (inferred): a program that polls port A for a *hardware* input
never sees one; a program that sets a drive-select bit and waits for the drive hangs exactly as it would on the same
call-level model without a floppy.

## 5. What `_SND` and the written decisions say against it

| Place | Text (verbatim) | Effect on a PSG option |
|---|---|---|
| `docs/MEMORY.md:425-440` (ADR-012 amendment 2026-11-12) | "Bits not set and why: `SND_PSG` (`0x01`) — no YM2149, `Dosound` and `Giaccess` stay plausible-zero no-ops" | Changes if the call-level PSG is built: `SND_PSG` is set, `_SND` becomes `0x15`; the sentence is replaced by a new amendment. |
| `docs/MEMORY.md:425-426` | "`_SND` exists exactly when a sound backend has initialised" | Stays: the PSG renders only through the backend; `SND_PSG` would be set by the sound driver with `SND_VALUE`. |
| `docs/MEMORY.md:3171` (ADR-031 per-hook table) | "`bell_hook`, `kcl_hook` \| not served, warning \| no sound device yet \| no bell/click hook" | Reason "no sound device yet" is stale once the backend exists (it already does since SND05); with a PSG the *defaults* can sound (`bell()`, the keyclick), while the user-installable hook cells (`$5AC`, `$5B0`) stay a separate decision. |
| `CLAUDE.md:19` (Non-goals) | "Hardware-level Atari emulation (no Shifter, MFP, YM2149 in the kernel)." | A register-image-plus-renderer for the *calls* is not hardware-level emulation at `$FFFF8800`, but the literal words "YM2149 in the kernel" are contradicted; the owner decides whether the line is reworded (§9 Q2). The ticket's own text: "the interface, not the chip at its bus address" (`TASK/SND06.md`, Facts). |
| `docs/COMPATIBILITY.md:1423-1429` (D4) | "NewTOS has no audio device and no `bell_hook` system variable, so nothing sounds" | Out of date as to "no audio device" since SND05; its BEL conclusion changes if the bell plays. |
| `docs/COMPATIBILITY.md:1657` (row 49) | `_SND`: oracle `0x00000003` / `0x0000001F`, NewTOS `0x00000014`, ACCEPTED | With `SND_PSG`: `0x15`; still ACCEPTED (no 8-bit, no DSP). |
| `docs/HARDWARE-PROFILE.md:54` | "YM2149 PSG: **absent** (no PSG) → Dosound no-op" | Changes. |
| `tos-api/src/vdi/escape.rs:706@bell` | `fn bell() {}`, doc: "same result as EmuTOS without `CONF_WITH_YM2149`" | The bell hook point; where a bell call would be added. |

Not touched by me (stop list): `docs/MEMORY.md`, `CLAUDE.md`, `docs/COMPATIBILITY.md`, `docs/DEVIATIONS.md`,
`docs/STATUS.md`, `TASK/`.

## 6. Options for the owner

Common to all: the call arguments need the dispatcher (the four functions take no arguments today,
`tos-api/src/xbios/system.rs:108@giaccess`; `tos-api/src/xbios/mod.rs:130@giaccess`) and a `DEVIATIONS.md` row now
(the difference to the oracle is unrecorded, §2), whatever is chosen.

### Option A — register image and script interpreter, no sound

- Unlocks: `Giaccess`/`Ongibit`/`Offgibit`/`Dosound` answer as the oracle in every call-level case (read-back,
  port A bit behaviour, `Dosound` pointer, script run over time); the `TIOCMGET` path reads defined bits.
- Does not unlock: a tone. Fails the owner's reason ("sonst kann kein Programm einen Ton abspielen").
- Cost: `tos-api/src/xbios/system.rs` (four functions), a new psg source file under tos-api/src/xbios (register image, interpreter,
  tick hook), `tos-api/src/xbios/mod.rs` dispatch with arguments, `kernel/src/drivers/gic.rs` (a 50 Hz call from the
  tick branch). State: 16 bytes plus script state; interrupt path: one call per 5 ms tick, 50 Hz work.
- Throwaway: nothing; it is the lower half of B and C.
- Acceptance by oracle: read-back and `Dosound` return values for any write sequence; no sound check. `_SND` must
  not carry `SND_PSG` (it would claim a sound that does not exist).

### Option B — A plus a renderer mixed into the DMA ring (closest to EmuTOS at the call level)

- Unlocks: a program tone through `Giaccess`/`Dosound`, bell and key click, beside DMA sound, simultaneously.
- Cost: option A plus a renderer in `produce` (`tos-api/src/xbios/sound.rs:807@produce`) with a PSG state, a second
  transport-start condition and idle rule in `tick_locked` (`:927@tick_locked`), a bell and key click call
  (`tos-api/src/vdi/escape.rs:706@bell`; the key-click call site in the keyboard path, `kernel/src/ikbd.rs`, is not
  read in this run), `_SND` value and `SND_PSG` (`tos-api/src/cookie.rs`). New state: 3 tone, noise, envelope phase
  counters; interrupt path: PSG rendering added to the 200 Hz converter, the 50 Hz interpreter, and the longer
  ring work (cost of the conversion is *not measured* even for DMA, `docs/hardware/pwm-audio.md` §12.8).
- Needs first: the chip's formulas (§4.1); until then not buildable from sources.
- Throwaway: the renderer if HDMI audio later replaces the jack, but the model stays because it feeds the same
  mixer (inferred).
- Acceptance: the oracle shows everything of A plus script timing in 50 Hz ticks (via `_hz_200`) and the `Dosound`
  pointer over time; **only the ear on the real Pi** shows pitch, level, envelope and mix. No oracle case can show
  audio (the dumper measures return values and memory).

### Option C — call-level PSG, exclusive with DMA sound

- As B but the converter picks one source per slot (PSG only when no DMA frame is playing, or DMA muted while PSG
  sounds). Saves the mix-level and clip logic and the question of what the PSG renders at when the DMA rate is low,
  but a `Buffoper` start during a `Dosound` tune silences or cuts one of them, and neither oracle profile does that.
  Hides the conformance difference in "mixed with or beside DMA sound as decided" (`TASK/SND06.md` Acceptance).
- Cost: between A and B (the mixer sum replaced by a select; the start/idle rule is the same).
- Acceptance: as B.

### Option D — B plus Pi-side extensions (§7)

- Unlocks: control the PSG cannot offer (see §7).
- Cost: B plus the extension interface and its documentation; **every extension is an owner decision**; none is
  required for the tone.
- Throwaway: depends on which.

My ranking by closeness to EmuTOS at the call level: B first (call surface, register image, scripts, bell and click,
and simultaneous sound all as on the oracle), C second, A a step toward both. I would cite B.

## 7. Pi-side functions that would be an extension beyond the PSG

All **inferred**; none is read from an EmuTOS or FreeMiNT source, and none is needed for the tone (the owner asked
"ggf. wenn notwendig", `TASK/SND06.md`).

| Candidate | What it is | Is it already there? |
|---|---|---|
| PCM playback | 8/16-bit stereo sample playback | Already: XBIOS 0x80-0x8D, `docs/api/xbios/_dmasound-group.md`; not a PSG extension. |
| PSG mix level / pan against DMA sound | a level between the PSG and the DMA term | Not present. The Falcon's `Soundcmd` attenuation is stored but not applied (`docs/DEVIATIONS.md:84`); applying it to the PSG term would be the oracle's meaning on a Falcon (inferred), not an extension. |
| A second output (HDMI audio, I2S) | where the mix goes | Later, `docs/MEMORY.md:425-426` ("the jack's PWM output, later HDMI"). |
| PSG sample rate / quality of the rendering | render rate independent of the DMA rate | Internal detail, not a program-visible function. |

How an extension would be documented (proposal): a section "NewTOS extension" in `docs/api/xbios/_psg-group.md` with
its own function numbers or `Ssystem`-style keys (ADR-027), never inside the numbers EmuTOS answers (`_psg-group.md`
already says the 0x1C-0x20 slots are the contract); one row each in `docs/COMPATIBILITY.md` (extension, not
conformance) and `docs/DEVIATIONS.md` ("EmuTOS answers the function number, NewTOS a value"); discoverable through a
cookie bit or `Ssystem` probe so a program can tell. Which mechanism is for the owner (§9 Q5).

## 8. Draft ADR text (option B) — DRAFT, not entered anywhere

> **DRAFT — not accepted, not in `docs/MEMORY.md`.** ADR number and date to be assigned by the lead after an owner
> decision on TASK/SND06.
>
> ### ADR-0NN: A call-level PSG on NewTOS
>
> **Status:** Draft (2026-11-20, TASK/SND06).
>
> **Context.** `Giaccess`, `Ongibit`, `Offgibit` and `Dosound` act on a YM2149 in the reference build
> (`references/emutos/bios/sound.c:94-160`; `CONF_WITH_YM2149` = 1, `references/emutos-oracle/1a7484ab/include/config.h:980-981`).
> NewTOS answers as a build without one (ADR-012 amendment 2026-11-12). The owner decided on 2026-11-20 that the
> interface to the sound must conform, extended only where needed and documented. A sound backend exists since
> TASK/SND05 (the jack's PWM output).
>
> **Decision.**
> 1. NewTOS implements the PSG at the **call level**, not at a bus address. A register image of 16 bytes behind
>    `Giaccess`/`Ongibit`/`Offgibit` and the `Dosound` script interpreter, run at 50 Hz, with the semantics of
>    `references/emutos/bios/sound.c:94-213`; initial register values as `snd_init` and `parport_init` leave them
>    (`:78-83`, `references/emutos/bios/parport.c:111-112`).
> 2. The PSG's sound registers (tone, noise, mixer, volume, envelope) are rendered by a software model into the
>    sound backend's staging ring and **mixed** with DMA sound (XBIOS 0x80-0x8D) at the ring's single sample rate.
>    No second DMA channel and no second ring.
> 3. Port A and B bits that drive hardware the Pi lacks (floppy select, RTS/DTR, strobe, GPO, SCC/LAN/IDE select,
>    DSP reset) are **storage only**: they read back what was written and drive nothing.
> 4. `Dosound` returns the previous script pointer as a program address and accepts any negative argument as the
>    query, as EmuTOS does (`:148-156`).
> 5. The bell and the key click use the EmuTOS scripts (`:215-247`), played through the same interpreter, so a
>    bell replaces a running `Dosound` script as on EmuTOS (`:152-153`).
> 6. `_SND` gains `SND_PSG` (`0x01`): `0x15` with a sound backend. `_SND` stays absent without a backend.
> 7. No hardware-level emulation: the chip's bus address (`$FFFF8800`) does not exist.
>
> **Consequences.** Amends the ADR-012 amendment of 2026-11-12 (the sentence on `SND_PSG`); the ADR-031 rows for
> `bell_hook` and `kcl_hook` change their reason, the user-installable hook cells stay a separate decision; the
> CLAUDE.md non-goal line "no Shifter, MFP, YM2149 in the kernel" is reworded by the owner to "no register-level
> Atari hardware emulation; the YM2149 is modelled at the call level" (if the owner so decides);
> `docs/COMPATIBILITY.md` row 49 and D4, `docs/HARDWARE-PROFILE.md:54` and `docs/DEVIATIONS.md` follow.
> Port A/B bits remain a documented deviation (storage only). The renderer's formulas come from a source supplied
> before the code is written.
>
> **Alternatives considered.** Register image without rendering (option A; no tone); exclusive PSG/DMA (option C;
> hides a conformance difference); a real YM2149 on the GPIO header (rejected: no such board).

## 9. Questions for the owner (verdict GAPS)

1. **Which option** (A, B, C, D)? My reading of the stated reason ("kein Programm kann einen Ton abspielen") is B;
   A alone does not meet it.
2. **CLAUDE.md non-goal wording.** "no Shifter, MFP, YM2149 in the kernel" is contradicted by any option that puts a
   PSG model in the kernel. Reword (and how), or keep the line and place the model in user-visible `tos-api` only?
3. **DMA and PSG together:** mixed at the ring's sample rate (B) or exclusive (C)? Does `Soundcmd` attenuation /
   gain apply to the PSG term?
4. **Port A and B:** storage-only as proposed, with the Falcon-TC boot values `0x07`, `+0x20`, `0xC0` (bit 7 clear
   because `_MCH` is `0xFFFFFFFF`)? Or TT's `0xA7`?
5. **Extensions (§7)** wanted now, later, or never; mechanism (new XBIOS numbers, `Ssystem` key, cookie)?
6. **Script handling (§4.3 item 6):** read in place in the tick (as EmuTOS, needs an address-space rule) or snapshot
   at the call (changes behaviour when a program edits the table)? Needs deeper analysis before the developer starts.
7. **The renderer's source (§4.1):** the owner supplies a YM2149 datasheet (placed under `references/datasheets/`),
   or the sound is matched by ear and tosdump read-back only, or Hatari's chip model is made a documented source.
   Without one, B and C stay GAPS for the renderer part.
8. **`_SND` timing:** set `SND_PSG` only with the renderer (B, C) — proposed — or already with A?

## Open points

- STOP-1 (needs deeper analysis): where the 50 Hz interpreter reads the program's script from an IRQ (address space,
  unknown script length, behaviour on a table edit), §4.3 item 6, Q6.
- STOP-2 (needs a source): every chip formula of §4.1 (clock, dividers, noise polynomial, volume and envelope
  curves, register read-back masks) is not in any tree of `references/`; the renderer cannot be specified from
  sources until Q7 is answered.
- STOP-3: PSG state rewind on a register write versus a phase jump (§4.3 item 2), and PSG rate against DMA rate
  at low STe rates (§4.3 item 4): design not decided, not measured.
- Inferred (not read as a statement): the 50 Hz delay equals `n + 1` calls (§1.3); register numbers 16..0x7F use the
  low 4 bits (§1.3); the register reading `0xC0`/`0xA7`/`0x27` is explained by `snd_init` and `parport_init` (§2);
  `Dosound(-1)` idle value 0 (§2); the Falcon-TC boot value for NewTOS (§4.2); the mix point, latency, transport-start
  and idle-rule changes (§4.3); the coexistence effects (§4.4); the stored-only consequence of ports (§4.5); that
  m68k games/trackers are the likely users (§3); the extension candidates (§7); that the renderer survives an HDMI
  switch (§6 B).
- Not read: the key-click call site in NewTOS's keyboard path (`kernel/src/ikbd.rs`, `tos-api/src/bios/chardev.rs:495@conterm`
  mentions `conterm` bit 0 only), the `_dmasound-group.md` `Soundcmd` ADDERIN text for the PSG source (§4.4), the
  tosdump handling of a Giaccess write on the oracle (no case exists; Hatari's behaviour on an out-of-range register
  is unmeasured), every `build_example` line of `tools/make-sd-image.sh` (§3).
- The existing spec was corrected in `docs/api/xbios/_psg-group.md`: port A bit 7 (was "GPO (reserved)"), the
  timing source of the script (Timer C at 50 Hz, was "VBL"), the query range (any negative table, was "-1").
- Out-of-scope observations: `references/emutos/include/config.h:1791` ties `CONF_WITH_EASTER_EGG` to
  `CONF_WITH_YM2149` (not read further); `docs/api/xbios/_dmasound-group.md` §1.4 still cites
  `tos-api/src/xbios/system.rs:108@giaccess` as "no PSG" wording; `docs/HARDWARE-PROFILE.md:54`, `:464` state "Dosound
  no-op" and would need the same follow-up; `tosdump` has no case for `Giaccess` writes, `Ongibit` or `Offgibit`
  (excluded because they write real port A, `tosdump/core/cases.c:3882-3884@Offgibit`).
