# SND06 addendum: how MagiC serves the PSG calls, and which sound paths the programs use

Date 2026-11-27. Ticket `TASK/SND06.md` (section "Analysis returned GAPS; owner 2026-11-27: look at MagiC first").
Researcher; no code, no run, no measurement. Dated snapshot: history, not authority. It extends
`docs/analysis/snd06-psg-calls-2026-11-20.md` (options A-D, questions §9); that file is not repeated.

**Labels.** *Cited* = read in a source file this run, with `file:line`. *Inferred* = reasoned from what was read; listed
again in Open points. *Not in a source here* = the tree does not hold it.

**Rules kept (ADR-035 points 2 and 3).** `references/magicmac` was read only. Nothing is copied, translated or quoted
from it; the text below describes behaviour in my own words and cites `file:line`. Where MagiC script data is compared
with EmuTOS, the comparison is stated, the bytes are not reproduced. EmuTOS stays the spec; MagiC is a comparison for
the question "does an OS of this family need a chip renderer".

MagiC paths are `references/magicmac/kernel/...`; the BIOS sources of the four platforms sit under `references/magicmac/kernel/bios/`.

## 0. Result up front

1. **Of the MagiC builds in the tree only the Atari-hardware build touches the chip.** MagiCMac and MagiCMacX answer the
   three register calls without any register image (they return the function number and do nothing else), keep
   `Dosound` as a pointer store whose script is never interpreted, and so make neither bell nor key click sound.
   MagicLin does the same for the register calls, but hands `Dosound`, bell and key click to the host emulator when the
   host announces a Dosound entry. MagiC PC is built from the same BIOS source as the Atari build (§1).
2. **No program that NewTOS can build or run today hands sound over through a PSG call.** The only caller of
   `Giaccess` in all searched trees is the mintlib `ioctl(TIOCMGET)` path, which reads two serial handshake bits, not
   sound. Sound that programs do produce goes through the **bell** (`Bconout(2,7)`: QED, TeraDesk, HypView, cflib) and
   through **DMA sound** (`SNDTONE`, a test; `snprobe`, a probe). DOOM builds with sound off (§2).
3. **One program in the Applications tree does produce sound, but by writing the hardware directly:**
   Vanilla-Conquer-Atari-ST (m68k, for a real Atari). It writes the PSG's bus address for digital sound and the STE DMA
   sound registers. A call-level PSG would not serve it; only an emulation at the bus address would (§2.4).
4. **A YM2149 renderer is not needed for any program in the trees.** The need follows only from unknown future m68k
   programs. What the present programs need is the **bell** (§3). Details and the re-weighed options: §3, §4.

## 1. Per MagiC build: the four calls, the bell and the key click

Common to all builds: both bell and key click go through the two system-variable hooks `bell_hook` (`$5AC`) and
`kcl_hook` (`$5B0`) (cited: `references/magicmac/kernel/inc/lowmem.inc:80`, `:81`); the BIOS installs its own handlers
at boot (lines per build below). The BEL entry checks `conterm` bit 2 and jumps through `bell_hook`
(`references/magicmac/kernel/bios/atari/magibios.s:3155-3158`; the VDI's VT52 does the same,
`references/magicmac/kernel/vdi/vt52.s:164-168`). The key click is called from the key handler when `conterm` bit 0 is
set, through `kcl_hook` (`references/magicmac/kernel/inc/handlkey.s:206-212`; `references/magicmac/kernel/inc/handlkey.s` is included by all four
platform BIOS files: `references/magicmac/kernel/bios/magicmac/mac_bios.s:2741`, `references/magicmac/kernel/bios/magcmacx/macxbios.s:3048`,
`references/magicmac/kernel/bios/magiclin/hostbios.s:3159`, `references/magicmac/kernel/bios/milan/milnbios.s:2437`; the Atari BIOS reaches the same
key handler, `references/magicmac/kernel/bios/atari/magibios.s:745` sets the hook).

### 1.1 Atari build (`references/magicmac/kernel/bios/atari/magibios.s`)

Build recipes: `references/magicmac/kernel/build/atari.prj:13,24` (`MAGICPC=0`), ROM builds `references/magicmac/kernel/build/rom_de.prj:15,29` and Hades/Raven
`references/magicmac/kernel/build/hades.prj:25`, `references/magicmac/kernel/build/raven.prj:27` use the same file.

| Item | Behaviour | Source |
|---|---|---|
| `Giaccess` | Real chip access. Selects register (low 4 bits of the register word), writes the data byte if bit 7 of the register word is set, returns the byte read back. Interrupts masked during the access. | `references/magicmac/kernel/bios/atari/magibios.s:3593-3613`; chip addresses `references/magicmac/kernel/inc/hardware.inc:103-105` |
| `Ongibit` / `Offgibit` | Read register 14 (port A), OR / AND with the argument, write back. | `references/magicmac/kernel/bios/atari/magibios.s:3622-3641`, `:3646-3665` |
| `Dosound` | Only stores the new script pointer, clears the delay flag, returns the previous pointer; argument -1 only returns the running pointer. | `references/magicmac/kernel/bios/atari/magibios.s:3774-3782` |
| Script run | `int_hz_200` runs `_dosound` once per four ticks (50 Hz); the interpreter writes the chip registers directly, with delay, "set byte" and "step byte" commands and a stop command that clears the pointer. | `references/magicmac/kernel/bios/atari/magibios.s:3810-3815`, `:3854-3909` |
| Bell | `hdl_pling` sets the script pointer to a built-in script and clears the delay: it plays through the same interpreter. | `references/magicmac/kernel/bios/atari/magibios.s:3161-3164`, data `:4236-4239` |
| Key click | `hdl_klick`, same mechanism, other script. | `references/magicmac/kernel/bios/atari/magibios.s:3167-3170`, data `:4240-4243` |
| Boot | Hooks installed `:744-745`; `sound_data`, `sound_delay`, `sound_byte` zeroed and port A bit 5 set `:3321-3328`. | |
| Other chip users | Floppy/printer/RTS lines write the chip directly (`:2657-2665`, `:3275-3278`). | |
| DMA sound | The XBIOS table has 142 entries (functions 0-141), 128-141 are the Falcon sound calls implemented in `references/magicmac/kernel/bios/atari/modules/dsp.s` (e.g. `locksnd` `:1215`, `soundcmd` `:1247`, `buffoper` `:1466`, `devconnect` `:1566`), writing `$FFFF89xx`. Boot sets up the Falcon sound matrix when `machine_type` is the Falcon. | table `references/magicmac/kernel/bios/atari/magibios.s:1527-1528`, `:1660-1673`; boot `:1070-1115`; `references/magicmac/kernel/bios/atari/modules/dsp.s:1303-1329` |

Cited comparison: the two built-in scripts have the same register contents as EmuTOS's `bellsnd` and `keyclicksnd`
(`references/emutos/bios/sound.c:215-247`, values listed in the earlier analysis §1.4).

### 1.2 MagiC PC (`references/magicmac/kernel/build/magicpc.prj`)

The recipe compiles the same `references/magicmac/kernel/bios/atari/magibios.s` with `MAGICPC=1` (`references/magicmac/kernel/build/magicpc.prj:16,30`); the only use of the
switch in that file is the dead-key table choice (`references/magicmac/kernel/bios/atari/magibios.s:196`). `references/magicmac/kernel/bios/README.TXT` lists the Atari directory as the
BIOS for "Atari (Mega)ST(e), TT, Falcon, Hades and MagicPC" and says MagicPC takes `xfs95` code from outside
(`references/magicmac/kernel/bios/README.TXT:5-18`). So the four calls, bell and key click are the code of §1.1; the PC
host that sits behind `$FFFF8800` is not in the tree (**not in a source here**: whether it models the chip, ignores the
writes, or plays them cannot be read).

### 1.3 MagiCMac (`references/magicmac/kernel/bios/magicmac/mac_bios.s`, classic Mac OS host)

| Item | Behaviour | Source |
|---|---|---|
| `Giaccess`, `Ongibit`, `Offgibit` | One shared body that is also the body of `Jdisint`, `Jenabint`, `Xbtimer`, `Esetshift` and others: it turns the dispatcher's table offset back into the function number and returns. No register image, no write, no read-back; the return value is the function number (28, 29, 30 in `d0.w`). | labels `references/magicmac/kernel/bios/magicmac/mac_bios.s:2169-2171`, body `:2181-2182`; dispatcher `:1150-1170`; table `:1062-1064` |
| `Dosound` | The same pointer store as the Atari build (previous pointer returned, -1 only inquires). | `references/magicmac/kernel/bios/magicmac/mac_bios.s:2243-2252` |
| Script run | **Never.** The call of `_dosound` in the 50 Hz branch is commented out and there is no `_dosound` routine in the file. | `references/magicmac/kernel/bios/magicmac/mac_bios.s:2294` (the only occurrence) |
| Bell | `hdl_pling` stores the built-in script pointer; nothing consumes it. Silent. | `references/magicmac/kernel/bios/magicmac/mac_bios.s:2104-2107`, data `:3029-3032`; hooks `:481-482` |
| Key click | `hdl_klick`, same; silent. | `references/magicmac/kernel/bios/magicmac/mac_bios.s:2110-2113`, `:3033-3036` |
| DMA sound | XBIOS table length 95: functions 0x80 and above never reach a routine. | `references/magicmac/kernel/bios/magicmac/mac_bios.s:1032-1033`, `:1164-1165` |

Inferred: after a bell `Dosound(-1)` returns the bell script's address for good (nothing ever clears it); on the Atari
build it returns 0 again when the script ends (`references/magicmac/kernel/bios/atari/magibios.s:3903-3907`). Inferred: for a function number past the table
the dispatcher returns with `d0` still holding the number (`references/magicmac/kernel/bios/magicmac/mac_bios.s:1164-1170`).

### 1.4 MagiCMacX (`references/magicmac/kernel/bios/magcmacx/macxbios.s`, macOS PPC host)

Identical to §1.3 in every item: register calls `references/magicmac/kernel/bios/magcmacx/macxbios.s:2378-2380` with body `:2393-2394`; `Dosound`
`:2457-2466`; the `_dosound` call commented out `:2508`; bell `:2313-2316` and click `:2319-2322`, data `:3386-3393`;
hooks `:582-583`; table length 95 `:1220-1221`, dispatcher `:1338-1361`. Recipes `references/magicmac/kernel/build/magcmacx.prj:22`,
`references/magicmac/kernel/build/magx_en.prj:20`, `references/magicmac/kernel/build/magx_fr.prj:20`.

### 1.5 MagicLin (`references/magicmac/kernel/bios/magiclin/hostbios.s`, "magiclin" in the tree)

| Item | Behaviour | Source |
|---|---|---|
| `Giaccess`, `Ongibit`, `Offgibit` | As §1.3 (shared body with `Jdisint` and others, no register image, function number returned). | `references/magicmac/kernel/bios/magiclin/hostbios.s:2469-2486` (body `:2485`); table `:1311-1313` |
| `Dosound` | Reads the host interface table: when the host has filled in a Dosound entry (the slot is zero in the default table), the call passes the new script pointer and the address of the BIOS's `sound_data` block (pointer, delay, byte) to the host through the host-call instruction with sub-opcode 0 and returns; with no entry it stores the pointer as §1.3 does. | slot `references/magicmac/kernel/bios/magiclin/macxker.inc:30`, default zero `references/magicmac/kernel/bios/magiclin/hostbios.s:392`; call `:2548-2575`; host-call macro `references/magicmac/kernel/bios/magiclin/macxker.inc:85-88` |
| Script run | Not in the BIOS: the `_dosound` call in the 50 Hz branch is commented out (`references/magicmac/kernel/bios/magiclin/hostbios.s:2610`). Inferred: with a host entry the host interprets the script (it receives the delay and byte block). | |
| Bell | With a host entry: the host call with sub-opcode 2 (pling), carrying the built-in script and the block; without: store only, silent. | `references/magicmac/kernel/bios/magiclin/hostbios.s:2382-2397`, `:2394-2397`; hooks `:643-644` |
| Key click | With a host entry: sub-opcode 1 (klick); without: store only. | `references/magicmac/kernel/bios/magiclin/hostbios.s:2399-2413` |
| DMA sound | Table length 95, as §1.3. | `references/magicmac/kernel/bios/magiclin/hostbios.s:1281-1282`, `:1413-1421` |

The host side (what the emulator then plays) is **not in a source here**: no file in `references/magicmac` implements
the host entries (searched all of the tree for the slot name and the host-call macro; only the three BIOS files and the
interface header name them).

### 1.6 Milan (`references/magicmac/kernel/bios/milan/milnbios.s`), for completeness

Not in the handover list, present in the tree. Every XBIOS sound call (28, 29, 30, 32) is forwarded into the Milan
firmware's own table (`references/magicmac/kernel/bios/milan/milnbios.s:2065-2079`, `_go_milan` `:2086-2090`), the 50 Hz branch calls the firmware's
Dosound hook (`references/magicmac/kernel/bios/milan/milnbios.s:2293-2296`, field `references/magicmac/kernel/inc/milan.inc:56`), and the bell and click hooks are taken from the
firmware (`references/magicmac/kernel/bios/milan/milan.s:248-251`; BEL entry `references/magicmac/kernel/bios/milan/milnbios.s:1961-1964`). The firmware is **not in a source here**.

### 1.7 What the builds say together

- Cited: the XBIOS PSG calls of MagiC are *thin* on every host that is not Atari hardware: no chip model exists in any
  source of the tree (no register image, no renderer; the only chip-register code is in the Atari BIOS and writes the
  hardware).
- Cited: the hosted builds keep the **pointer contract of `Dosound`** and the **hook contract of bell and click**
  (hooks installed, built-in scripts stored), while the sound itself is delegated (MagicLin, Milan) or dropped
  (MagiCMac, MagiCMacX).
- Cited: the hosted builds have no DMA sound (XBIOS 0x80 and above return unhandled); the DMA sound group exists only in the Atari build.
- Inferred: an OS of the TOS family has shipped for years with the chip absent and the calls reduced to the pointer
  contract; no tested program expectation in this tree depends on more.

## 2. The sound paths the programs use

Method: `/usr/bin/grep -rIn` (`LC_ALL=C`) over `sdk/`, `programs/`, `tosdump/` of this worktree and the gitignored
Applications tree of the main checkout (read only; it has no copy in the worktree; present: `cflib-git`,
`Conquer-VDI`, `doom-wad`, `doomgeneric`, `ldg-2`, `ldg-src`, `mintlib-src`, `pml-2.03`, `qed`,
`thing-neo-codeSVN-r62`, `Vanilla-Conquer-Atari-ST`, `windom-1.21.3`, `z-tools`; the Conquer tree's nested
`.claude/worktrees` copy was excluded). Patterns: the four PSG names; the DMA sound names (`Locksnd`, `Unlocksnd`,
`Soundcmd`, `Setbuffer`, `Setmode`, `Settracks`, `Setmontracks`, `Setinterrupt`, `Buffoper`, `Dsptristate`,
`Devconnect`, `Sndstatus`, `Buffptr`); `Bconout(2,7)`, `Cconout(7)`, `Crawio(7)`, `bell()`; the hardware addresses
`$FF8800/02`, `$FFFF8800-$FFFF89xx`; the words `ym2149`, `yamaha`, `psg`. Binaries were not searched; `trap #14`
assembly was searched by function name only (a numeric `trap #14` opcode in assembly is not a name hit).

### 2.1 PSG calls (the four)

| Hit | What it is |
|---|---|
| ioctl.c line 303 in unix/ of the mintlib source (main checkout: Applications/mintlib-src/mintlib-0.60.1, and the SDK copy under sdk/libc/mintlib, both gitignored and absent in a worktree) | `Giaccess(0, 14)` for `TIOCMGET` on the serial device: reads the port-A bits for RTS and DTR (`:304-305`). No sound. The only caller. |
| `sdk/libc/overlay/include/mint/osbind.h:658@Giaccess`, `:667@Dosound`; `sdk/libc/overlay/include/mint/ostruct.h:470@Giaccess`, `:513@Dosound`; the mintlib source's osbind.h and syscalls.master (main checkout, not in a worktree) | Declarations and the syscall table only. |
| `tosdump/core/cases.c:3810@Giaccess`, `:3811@Dosound`, `:3882@Offgibit`, `:3884@Ongibit`; `tosdump/cases/bios-r1.tsv:128@Giaccess`, `:132@Dosound` | **Oracle read cases**, not users: `Giaccess(0,7)`, `Giaccess(0,14)`, `Dosound(-1)`; `Ongibit`/`Offgibit` listed as excluded in `tosdump/cases/COVERAGE-BIOS.md:109@Offgibit`, `:110@Ongibit`. |
| `sdk/apps/*`, `sdk/overlays/*`, `sdk/examples/*`, `programs/*`, DOOM, TeraDesk, QED, HypView, Thing | No hit. |

No Dosound script is built or passed by any program in the trees (no hit on `Dosound`, and no hit on the script
register patterns in sources). The earlier analysis's survey is **confirmed**; its one caveat (the worktree has no
`Applications`) is closed by the main-tree search above.

### 2.2 DMA sound (XBIOS 0x80-0x8D)

| Hit | What it is |
|---|---|
| `sdk/examples/sndtone.c:5@Setbuffer`, `:181@Setbuffer`, `:229@Devconnect` | NewTOS test: tone through `Setbuffer`/`Buffoper`/`Buffptr`, then `Locksnd`, `Soundcmd`, `Setmode`, `Devconnect`. It is **not** on the standard image: `tools/make-sd-image.sh` has no `SNDTONE` line (searched the file; only `measurements/measurement-2026-11-17-snd05-test` cards carry it, per the earlier analysis). |
| `tosdump/probes/snprobe.c` (105 hits), `tosdump/core/cases.c` (7), `tosdump/cases/bios-r1.tsv` (6) | Oracle probe and call table (`tosdump/probes/snprobe.c:343@Locksnd` to `:394@Setbuffer`, e.g.); a measuring tool, not a sound user. |
| audio_dma.cpp lines 89 and 271 in tiberiandawn/atarilib/audio of Applications/Vanilla-Conquer-Atari-ST (main checkout) | `Devconnect(DMAPLAY, DAC, ...)` on a Falcon (m68k program, §2.4). |
| other `sdk/`, `programs/`, Applications | No hit (header and table files excluded). |

### 2.3 Bell: `Bconout(2,7)` and `bell()`

Counts are call sites. All write the BEL character to the console, which reaches the VT52 bell (`bell_hook`), the same
path as EmuTOS (`references/emutos/bios/vt52.c:213-218`; AES calls it too, `references/emutos/aes/gemfmlib.c:333`).

| Program | Sites |
|---|---|
| QED (`sdk/apps/qed/src/*.c`; the test copies not counted) | `block.c` 2, `dd.c` 1, `edit.c` 7, `find.c` 3, `kurzel.c` 2, `makro.c` 5, `tasten.c` 2, and `sdk/apps/qed/src/error.c:328@Bconout`, `sdk/apps/qed/src/event.c:455@Bconout`, `sdk/apps/qed/src/projekt.c:468@Bconout`, `:785@Bconout`, `sdk/apps/qed/src/sort.c:336@Bconout`, `sdk/apps/qed/src/window.c:440@Bconout` |
| TeraDesk (`sdk/apps/teradesk`; `bell()` is `Bconout(2,7)`, `sdk/apps/teradesk/library/utility/other.c:49@bell`) | `sdk/apps/teradesk/main.c:1321@bell` and `:1323@bell` (twice in a row before the quit dialog), `sdk/apps/teradesk/video.c:628@bell`, `sdk/apps/teradesk/library/xdialog/xdialog.c:844@bell`, `:1705@bell`, `sdk/apps/teradesk/library/xdialog/xwindow.c:923@bell` |
| HypView (`Bconout(2,7)` at `sdk/apps/hypview/marker.c:115@Bconout`; GEMDOS `Cconout(7)`, the same console bell, at `sdk/apps/hypview/autoloc.c:123@Cconout`, `sdk/apps/hypview/block.c:138@Cconout`, `sdk/apps/hypview/dl_dhst.c:69@Cconout`, `sdk/apps/hypview/hyp/click.c:183@Cconout`) | 5 sites |
| cflib (the SDK extracts it from `sdk/cflib/cflib-21-ce57817.tar.xz`; read here in Applications/cflib-git) | mddo.c lines 66, 77, 116, asciitab.c 188, cfformdo.c 84, wdclick.c 65 |
| NewTOS's own `programs/`, `tosdump/`, `sdk/examples/` | No `Bconout(2,7)`; the kernel's own bell is `tos-api/src/vdi/escape.rs:706@bell` (empty function; its doc comment names the missing audio device). |

These programs are on the standard image (QED `tools/make-sd-image.sh:86@QED`, `:600@QED.NAP`; TeraDesk `tools/make-sd-image.sh:88@teradesk`, `:621@TERA_DIR`). The key click is
set by `conterm` bit 0 (EmuTOS `references/emutos/bios/ikbd.c:495-496`); no program in the trees sets `conterm` for sound (only
`sdk/examples/p0kid.c:11@conterm`, a memory-protection test writes it).

### 2.4 Direct hardware writes

| Hit | What it is |
|---|---|
| audio_timer_dac.cpp lines 19-21 and audio_timer_dac_ym.S line 25 in tiberiandawn/atarilib/audio of Applications/Vanilla-Conquer-Atari-ST | YM2149 used as a digital-sample DAC at 6.25 kHz: writes the chip's select and data addresses from an MFP timer interrupt. Backend `YM`, one of `STE`, `YM`, `Covox`, `None` (`README.md`, "Audio" row). |
| audio_dma.cpp lines 29-43 (same directory) and gem/dmasound_gem.cpp lines 4-30 under tiberiandawn | STE/TT DMA sound registers `$FFFF89xx` written directly (inside `Supexec`), with the source note that no TOS API exists for the 8-bit DMA sound; Falcon uses `Devconnect`. |
| `tosdump/probes/snprobe.c:113@rd_val` | Reads `$FFFF8900/01` in a `Supexec` callback on the oracle only; a probe. |
| `sdk/`, `programs/` otherwise | No hit. |

Vanilla-Conquer-Atari-ST is a `m68k-atari-mint` build (`README.md`, "Build"); it has no recipe in
`tools/make-sd-image.sh` (searched) and no native NewTOS build. It is a program for a real Atari or the later m68k
layer (inferred; no NewTOS ticket cites it: searched `TASK/` and `docs/` names it only in analyses for ABI surveys).
It uses no PSG call: its YM path is an *emulation of the bus address* question, not a call-interface question.

### 2.5 The "no local source" gap

Manifest and recipe check for the standard image: `tools/make-sd-image.sh:72@argvtest` to `:93@TEST.PNG` lists the pre-built outputs with their
recipes; the rest are `build_example` lines (`:237-386`) and `cp` lines (`:403-635`) for `sdk/examples/*.c`,
`sdk/libc/tests`, `sdk/libm`, `sdk/ldg`, `sdk/zview`, `sdk/apps/{coremark,qed,teradesk,present}`, and `tosdump`
(`DUMPVDI`, `VDIDRAW`). I listed every `.NCP/.NAP/.NAC` copy line with a pattern search and each names a local source;
I did not read the lines between them that carry no executable. **Gap empty by construction for the executables of the
standard image as listed**; exception named: none found. Not covered: a card or image other than the standard one (the
SND05 test cards carry `SNDTONE.NCP`, whose source is `sdk/examples/sndtone.c`, local), and binaries inside
Applications and `hardware/` (not searched).

## 3. The options of the earlier analysis, re-weighed

Facts that move the weights: (1) §2: no program in the trees needs the chip's sound; the bell is the sound that real
programs ask for, from four programs on the standard image; (2) §1: the MagiC hosted builds run the family with the
pointer contract only; the hosted builds that do play (MagicLin, Milan) delegate the three events (script, pling,
klick) to the platform, not to a chip model; (3) the one chip user is an m68k program that writes the bus address.

**Is a YM2149 renderer needed for these programs?** **No.** None of the programs in `sdk/`, `programs/`, `tosdump/`,
or the native-buildable parts of Applications produces sound through the chip, through a call or by a write. The
renderer is needed only for a program not in the trees (cited: nothing; inferred: games and trackers of the m68k layer
that call `Dosound`/`Giaccess`, and Conquer-like programs that poke the bus address, which a call-level model does not
serve at all).

| Option | Unlocks (against the programs of §2) | Cost | Conformance to the oracle |
|---|---|---|---|
| **A** register image + 50 Hz interpreter, silent (earlier §6) | The four calls answer as the oracle (read-back, pointer). Bell and click remain silent. The `TIOCMGET` path reads defined bits. | Small (earlier §6 A). | Call level exact; no sound. It is MagiC's `Dosound` pointer contract plus the chip's register image the MagiC hosted builds do not have. |
| **B** A + renderer in the DMA ring | A tone from a call; bell and click as on the oracle. Serves no present program beyond the bell. | A + renderer; **chip formulas not in any tree** (earlier §4.1). | As oracle at the call level; sound by ear only. |
| **C** call-level, exclusive with DMA | Same as B, a little cheaper. | Between A and B. | As B; hides a difference. |
| **D** B + Pi-side extensions | Control the chip cannot offer. | B + interface. | Extension, owner decision each. |
| **E (new)** MagicLin shape: the register calls stay "absent device" answers as today; bell and click go to a **native bell tone** in the sound backend (the platform plays the event, no chip model) | The bell of QED, TeraDesk, HypView, cflib and AES sounds; no chip formulas needed. | A bell/click tone generator in the backend (a short sine or square burst on the existing ring) plus the hook points. Smaller than B; **no chip model**. | The bell pitch and shape differ from the oracle's envelope tone; "plays a sound" matches, the waveform does not (inferred). The three calls stay as today (documented difference, `docs/DEVIATIONS.md` row). The owner's reason ("so no program can play a tone") is met for the bell but not for a program calling `Dosound`/`Giaccess`. |
| **A+E** A (calls conform) + the E bell tone | The calls conform at the call level (oracle-testable); the bell and click sound; chip renderer still absent. | A + E. | Call level exact; sound is native-tone, not chip-exact. |

Weighed against (1)-(3): **A+E** unlocks what the present programs use (the bell) and what the oracle can test (the
call level) without the one piece that cannot be specified from sources (the chip formulas). **B/C** unlock a tone for a
program that exists in no tree; their only measurable acceptance is the owner's ear, and their renderer is a STOP
(earlier analysis STOP-2). **D** is independent. Nothing in §1 or §2 makes the owner's rule "the interface to the sound
must conform" depend on the renderer: the interface is the call surface; the sound path behind it may be any of the
above (inferred from the ticket text, `TASK/SND06.md`, "Owner decision 2026-11-20").

MagiC precedent, stated as such: MagiCMac and MagiCMacX run with the calls reduced and silent; MagicLin and Milan
hand the three events (script, pling, klick) to the platform. E is the MagicLin shape with the platform being the
native sound backend (inferred; the host side is not in a source here). CLAUDE.md rule 2 ("no stubs") is the owner's
to apply to a call that returns the function number: the hosted MagiC builds do exactly that; NewTOS returns 0
(`tos-api/src/xbios/system.rs:101@YM2149`); both are "absent device" answers, neither matches the oracle.

## 4. Questions for the owner

1. **Which sound does the owner want to hear first: the bell (E), a call-driven tone (B/C), or both in stages
   (A+E, then B)?** The programs of §2.3 need the bell; nothing needs a call-driven tone.
2. **Is a native bell tone acceptable for the bell and click, or must the oracle's envelope tone be matched
   (needs the chip formulas, STOP-2 of the earlier analysis)?**
3. **Is Vanilla-Conquer-Atari-ST (or programs like it that poke `$FFFF8800`) a target?** If yes it needs bus-address
   emulation, which the non-goal wording excludes and no option A-E provides; if it is only an m68k-layer matter, it
   is out of this ticket.
4. **Are the three register calls allowed to stay "absent device" answers** (as the hosted MagiC builds do) until a
   program needs them, with a `docs/DEVIATIONS.md` row, or is call-level conformance (A) wanted now? A is
   oracle-testable and small; it has no sound.
5. The earlier questions of `docs/analysis/snd06-psg-calls-2026-11-20.md` §9 (non-goal wording, DMA mixing,
   port A/B values, extensions, script handling, renderer source, `_SND` timing) remain open; Q1, Q2 and Q7 are
   answered by what §3 shows if the owner chooses A+E (renderer source not needed).

## Open points

- STOP-1 (needs a source): what the host side of MagicLin (and Milan, and the MagiC PC host behind `$FFFF8800`) does
  with the events it receives is not in `references/magicmac`; §1.2, §1.5 and §1.6 state only what the BIOS side hands
  over.
- Inferred: the hosted builds' register calls return the function number (§1.3), that MagiCMac's pointer after a bell
  stays non-zero (§1.3), that MagicLin's host interprets the script (§1.5), that no NewTOS ticket targets
  Vanilla-Conquer (§2.4), that the m68k layer is where games and trackers would appear (§2), and every statement in
  §3 about the bell tone (E) differing from the oracle's tone and about its cost.
- Not read: the bodies of `Dosound` script commands beyond the ones cited (the Atari interpreter's "step byte"
  command semantics), the Hades/Raven variants of the chip access (`references/magicmac/kernel/build/hades.prj`, `references/magicmac/kernel/build/raven.prj` only named),
  `references/magicmac/kernel/bios/atari/modules/dsp.s` beyond the entry points and the first register writes, the `hardware/` and
  `sd-card-backup-*/` directories, binaries in Applications.
- Out-of-scope observation: `references/magicmac/kernel/vdi/vt52.s:172-177` and the VDI drivers carry a `make_pling`
  that calls `Dosound` through XBIOS; no caller of it was found in the searched VDI files (only the labels), so
  the bell reaches `bell_hook` through `vt_bel`.
- Out-of-scope observation: the earlier analysis cites sdk/libc/mintlib/unix/ioctl.c, a gitignored path that is
  absent in a fresh worktree; the Applications copy of the same line is the one a reader can verify there.
