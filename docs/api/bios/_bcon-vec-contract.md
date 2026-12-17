# The `bcon*_vec` tables: how EmuTOS dispatches Bconstat / Bconin / Bcostat / Bconout, and the contract NewTOS serves

> Spec of TASK/BIOS22 (work item 1). Source: EmuTOS `1a7484ab`
> (`references/emutos`); generated values of the oracle ROM (`make 512 COUNTRY=de`)
> from `references/emutos-oracle/1a7484ab`. Researcher output: **no code**. The
> first version (the gate, commit `fbae1ddb2`) returned GAPS with eight owner
> questions; the owner decided them on **2026-11-27** (`TASK/BIOS22.md`, "Owner
> decisions 2026-11-27", both parts). Sections 1-8 are the source analysis (EmuTOS
> and NewTOS today, unchanged in substance); **section 9 is the contract as
> decided**; section 10 drafts the ADR-031 and S10 amendments (not entered in
> `docs/MEMORY.md`); 11 drafts the DEVIATIONS row; 12 specifies the acceptance
> probe; 13 lists what the source does not settle, with a recommendation; 14 is the
> localization.
>
> Edited with this version (the gate's open point 12): the stale statements in
> `docs/api/bios/_state.md` (section 3 and the Pi binding) and in
> `docs/api/bios/01-bconstat.md` (item 4 of the notes) now point here.
>
> Labels: **[C]** read in the source this run, cited; **[I]** inferred from cited
> lines, the reasoning is stated; **[D]** decided by the owner on 2026-11-27
> (`TASK/BIOS22.md`); **[?]** not established, a STOP block.

---

## 1. The tables on EmuTOS

### 1.1 Addresses and layout

* Four tables of **eight LONGs** each (4 bytes per slot, 32 bytes per table), at
  fixed low-memory addresses [C] `references/emutos/tosvars.ld:101-104`:

  | Table | Address | Slots at | C type |
  |---|---|---|---|
  | `_bconstat_vec` | `$51E` | `$51E`-`$53D` | `LONG (*[8])(void)` |
  | `_bconin_vec` | `$53E` | `$53E`-`$55D` | `LONG (*[8])(void)` |
  | `_bcostat_vec` | `$55E` | `$55E`-`$57D` | `LONG (*[8])(void)` |
  | `_bconout_vec` | `$57E` | `$57E`-`$59D` | `LONG (*[8])(WORD, WORD)` |

  The next cell, `_longframe`, is at `$59E` (`references/emutos/tosvars.ld:105`).
  The C declarations: `references/emutos/include/tosvars.h:96-99`.
* The oracle ROM carries the same values [C]
  `references/emutos-oracle/1a7484ab/emutos.map:281-284` (`_bconstat_vec = 0x51e`,
  `_bconin_vec = 0x53e`, `_bcostat_vec = 0x55e`, `_bconout_vec = 0x57e`).
* **Alignment [I]:** `$51E`, `$53E`, `$55E`, `$57E` are all `2 mod 4`, so a slot
  is a word-aligned, not long-aligned, LONG, and `Setexc(n)` (address `4*n`)
  cannot reach any slot. The same holds for the neighbours `_pun_ptr` (`$516`)
  and `_memval3` (`$51A`) (`references/emutos/tosvars.ld:98-100`). The probe
  `tosdump/probes/svprobe.c:15@Setexc` states the consequence for page-0 access
  (reads and writes in a `Supexec` callback).
* The index of a slot is the BIOS device number: 0 PRT, 1 AUX, 2 CON, 3 MIDI,
  4 IKBD, 5 raw CON, 6 and 7 unused (comment `references/emutos/bios/bios.c:906-908`,
  `:1141`).

### 1.2 Boot contents

Written by `chardev_init()` [C] `references/emutos/bios/chardev.c:62-86` from the
four constant tables [C] `references/emutos/bios/chardev.c:30-45`; slot 1 is then
**overwritten** by `init_bconmap()` [C] `references/emutos/bios/serport.c:997-1001`
(see 1.3). `chardev_init` runs before `init_serport` and sets
`CHARDEV_AVAILABLE` right after [C] `references/emutos/bios/bios.c:428-431`.
`NUM_CHAR_VECS` is 8 [C] `references/emutos/bios/chardev.c:28`.

Addresses of the oracle ROM (`emutos.map`; static functions: the symbol offset
from `m68k-atari-mint-nm obj/serport.o` added to the `.text` base `0x00e10d80`
of `obj/serport.o` [C] `emutos.map:729`; the method reproduces the map's global
`_bconout1`/`_bcostat1`/`_bconoutB`, so it is sound [I]):

| Slot | `bconstat_vec` | `bconin_vec` | `bcostat_vec` | `bconout_vec` |
|---:|---|---|---|---|
| 0 PRT | `char_dummy` `e03350` | `bconin0` `e0fcfa` | `bcostat0` `e0fcfe` | `bconout0` `e0fd0c` |
| 1 AUX | per machine, 1.3 | per machine | per machine | per machine |
| 2 CON | `bconstat2` `e0ce9e` | `bconin2` `e0ceb4` | `bcostat2` `e03358` | `bconout2` `e0335c` |
| 3 MIDI | `bconstat3` `e0f47c` | `bconin3` `e0f492` | **`bcostat4`** `e0d47c` | `bconout3` `e0f4fa` |
| 4 IKBD | `char_dummy` `e03350` | `char_dummy` `e03350` | **`bcostat3`** `e0f4ec` | `bconout4` `e0d48a` |
| 5 raw CON | `char_dummy` | `char_dummy` | `char_dummy` | `bconout5` `e0336c` |
| 6 | `char_dummy` | `char_dummy` | `char_dummy` | `charout_dummy` `e03354` |
| 7 | `char_dummy` | `char_dummy` | `char_dummy` | `charout_dummy` `e03354` |

Sources: initialiser order `references/emutos/bios/chardev.c:30-45` (the swap of
the IKBD and MIDI status routines is deliberate, comment `chardev.c:40`);
addresses `references/emutos-oracle/1a7484ab/emutos.map:498,499,532-536,615,616,620,621,658-661,699-701`
(`_bconstat`, `_bconin`, `_char_dummy`, `_charout_dummy`, `_bcostat2`, `_bconout2`,
`_bconout5`, `_bconstat2`, `_bconin2`, `_bcostat4`, `_bconout4`, `_bconstat3`,
`_bconin3`, `_bcostat3`, `_bconout3`, `_bconin0`, `_bcostat0`, `_bconout0`).
`char_dummy` returns 0, `charout_dummy` returns 0 [C]
`references/emutos/bios/chardev.c:50-58`. Several slots hold the **same**
value (`char_dummy` is one routine shared by 12 cells, `charout_dummy` by 2): equality between slots is part of the table.

What the routines do (so a stub on NewTOS can be judged against them):
`bconin0` returns 0 ("not implemented") [C] `references/emutos/bios/parport.c:123-127`;
`bcostat0` 0 without a printer port [C] `parport.c:129-141`; `bconout2` =
`cputc(b); return 1` [C] `references/emutos/bios/chardev.c:91-95`; `bconout5` =
`ascii_out`, `return 1` (and `bconout(1,ch)` only with `CONF_SERIAL_CONSOLE`,
which is **0** in the oracle build [C] `references/emutos-oracle/1a7484ab/include/config.h:1427-1428`)
[C] `chardev.c:98-106`.

### 1.3 Slot 1 depends on the machine (Bconmap)

Reference build: `BCONMAP_AVAILABLE = CONF_WITH_SCC || CONF_WITH_TT_MFP`
[C] `references/emutos/bios/serport.h:18`; both are 1 in the oracle config
(`docs/api/_emutos-config.md:105-107`, generated table). `init_bconmap` copies
the mapped device's `MAPTAB` entry into slot 1 of all four tables [C]
`references/emutos/bios/serport.c:997-1001`, where the mapped device is `7` on a
Falcon (or ARAnyM) and `6` otherwise [C] `serport.c:966`; entry 0 is the MFP
port (`bconstat1`, `bconin1`, `bcostat1`, `bconout1`) [C] `serport.c:97-98`,
`:972`; entry 1 is SCC port B (`bconstatB` ...) only `if (has_scc)`, else the
dummy entry (`char_dummy`, `charout_dummy`) [C] `serport.c:95-96,963-964,975-979`.

| Oracle profile (`docs/analysis/ORACLE.md` section 2) | Slot 1 of the four tables |
|---|---|
| `tt` (mapped device 6, entry 0) [C] | `bconstat1` `e10d80`, `bconin1` `e10d96`, `bcostat1` `e10df0`, `bconout1` `e10e12` (`emutos.map:730-733`) |
| `falcontc` (mapped device 7, entry 1) | **[C, measured by BIOS21]** `bconstatB` `$00E110D6`, `bconinB` `$00E110EC`, `bcostatB` `$00E11146`, `bconoutB` `$00E11168` (`measurements/measurement-2026-11-20-bios21-test/RUNINFO.TXT`, "BCON*_VEC SLOT 1 ON THE ORACLE": `$522`, `$542`, `$562`, `$582`): Hatari's Falcon has an SCC (`has_scc`), slot 1 is **not** `char_dummy`. The values equal the `nm` offsets computed before (`e110d6`, `e110ec`, `e11146`, `e11168`), and the `tt` values equal `e10d80`, `e10d96`, `e10df0`, `e10e12`, so the method was sound |
| `disk` (mapped device 7) | **not read** (BIOS21 ran `tt` and `falcontc` only); same machine setup as `falcontc` (`docs/analysis/ORACLE.md` section 2) [I]: SCC routines |

`Bconmap(dev)` **rewrites** slot 1: it first stores the four current slot-1 values
back into the `MAPTAB` entry of the device being left (so a program's patch of
slot 1 is kept, attributed to that device), then loads slot 1 from the new
device's entry [C] `references/emutos/bios/serport.c:1104-1117`; `dev == -1`/`-2`
and an invalid `dev` change nothing [C] `serport.c:1088-1099`. No other code in
the EmuTOS tree writes a slot [C]: `grep -rn "bconstat_vec\|bconin_vec\|bcostat_vec\|bconout_vec"`
over `references/emutos` returns only `bios/bios.c` (the four reads),
`bios/chardev.c:69-75` (init), `bios/serport.c:998-1001,1105-1108,1114-1117`
(`init_bconmap`, `bconmap`), and the declarations/linker symbols.

---

## 2. The dispatcher: who calls through a slot, and when it does not

The four C functions, called from the trap-13 table `bios_vecs[1,2,3,8]` [C]
`references/emutos/bios/bios.c:1252-1262` (a trap, `bios/vectors.S:1268-1272`):

| Call | Source | Dispatch |
|---|---|---|
| `bconstat(handle)` | `references/emutos/bios/bios.c:914-934` | `protect_v(bconstat_vec[handle])` |
| `bconin(handle)` | `references/emutos/bios/bios.c:958-977` | `protect_v(bconin_vec[handle])` |
| `bconout(handle, what)` | `references/emutos/bios/bios.c:991-1010` | `protect_ww(bconout_vec[handle], handle, what)` |
| `bcostat(handle)` | `references/emutos/bios/bios.c:1143-1162` | `protect_v(bcostat_vec[handle])` |

Order of the checks, identical in the four [C] (`references/emutos/bios/bios.c:920-933` as the model):

1. `!(boot_status & CHARDEV_AVAILABLE)` -> return 0, slot not read.
2. `BCONMAP_AVAILABLE` (reference build): `map_index = handle - 6` in a `WORD`;
   `map_index >= bconmap_root.maptabsize` -> return 0; `map_index >= 0` -> call
   `bconmap_root.maptab[map_index].Bcon*` **instead** of the table. So **handles
   6 and up never read `bcon*_vec`** (slots 6 and 7 are dead cells), and a slot-1
   patch does not affect `Bconout(6, c)` even when device 6 is mapped to slot 1.
3. `0 <= handle <= 7` -> `bcon*_vec[handle]`.
4. else 0 (negative handle).

Callers of the four BIOS C functions inside EmuTOS [C]: GEMDOS console and device
I/O reach them **through the trap** (`Bconout` = `bios_l_ww` = `trap #13`,
`references/emutos/include/biosbind.h:22,110-118`): `bdos/console.c:152,170,179,197,213,218,239,266,333,342,368,434,451`
and `Fwrite` to a device (`bdos/bdosmain.c:634`, which **stops at the first
`Bconout` result 0** and returns the count so far). Direct C calls: `bconout(1,..)`
from `bconout5` and the serial-console paths of `vt52.c` (only
`CONF_SERIAL_CONSOLE`, off in the oracle), `bconstat(1)`/`bconin(1)` from
`bconstat2`/`bconin2` only with `CONF_SERIAL_CONSOLE_POLLING_MODE`
(`references/emutos/bios/ikbd.c:235-258`), `memory2.c:315,317` (boot memory test).
So on the oracle every character a GEMDOS call writes to a device passes the
slot.

**Callers outside GEMDOS, read this run [C]:**

* **Through the trap (pass the slot):** the AES form dialog's bell on a click
  into empty space, `Bconout(2, 0x07)` (`references/emutos/aes/gemfmlib.c:333`);
  the VDI's VT52 writer `bios_conws` (`while (*string) Bconout(2, *string++)`,
  `references/emutos/vdi/vdi_esc.c:39-43`, used by the cursor and screen escapes
  at `:83-182,215,224`; `v_curtext` goes through `Crawio`, `:196-207`); the VDI
  locator/string key poll `Bconstat(2)` then `Bconin(2)`
  (`references/emutos/vdi/vdi_mouse.c:210-211`, `references/emutos/vdi/vdi_input.c:219-220`);
  the desktop's file viewer and printer code (`references/emutos/desk/desksupp.c:482-500,675-686`,
  `Bconin(2)`, `Bconstat(2)`, `Bconout(device, ch)`, `Bconout(2, ch)`); EmuCON's
  console I/O (`references/emutos/cli/cmd.h:83-85,194-196`). All four modules
  include `biosbind.h` (`references/emutos/vdi/vdi_esc.c:17`), so each call is a
  `trap #13`.
* **Direct C calls that do NOT pass the slot:** `Midiws` calls `bconout3(3, c)`
  itself (`references/emutos/bios/midi.c:104-110`; the trap table maps XBIOS 12
  straight to `midiws`, `references/emutos/bios/xbios.c:1298`); the kernel's own
  `kprintf` calls `bconout2`/`bconout3`/`bconout1` (`references/emutos/bios/kprint.c:55-96`);
  `initinfo.c` calls `bconstat2`/`bconin2` (`references/emutos/bios/initinfo.c:397-417`).
  `bconout_str` (a call through `bconout()`, hence the slot) exists only under
  `CONF_SERIAL_CONSOLE_ANSI` (`references/emutos/bios/bios.c:1020-1027`), which is
  **0** in the oracle build (`references/emutos-oracle/1a7484ab/include/config.h:1438-1440`).
* **Not a call at all:** a standard handle forced to a file (`p_uft[h] > 0`) is
  answered by file I/O before any device call (`references/emutos/bdos/bdosmain.c:498-568`,
  as `tos-api/src/gemdos/console.rs:110@redirected_std` mirrors it); the slot is
  not reached.
* **`what` is not always a byte:** `xconout(int ch)` passes its 16-bit `ch`
  unchanged down to `Bconout(h, ch)` (`references/emutos/bdos/console.c:236-241,
  263-273`; EmuTOS builds with `-mshort`, `references/emutos/Makefile:235`), and
  `xrawio` does the same (`references/emutos/bdos/console.c:451`). `xconws`, `Fwrite` to a device, the
  line editor and the echo pass `(unsigned char)` values
  (`references/emutos/bdos/console.c:468-472`; `bdos/bdosmain.c:631-634`).

---

## 3. Call convention of a slot (what a program's routine must be)

* **Entry** [C]: `protect_v` loads the routine address, saves `a2` and `d2` on
  the stack, `jsr (a0)`, restores, `rts` (`references/emutos/util/miscasm.S:211-222`).
  `protect_ww` does the same but first pushes the two WORDs as one LONG:
  `handle` at `4(sp)`, `what` at `6(sp)` on routine entry, popped with `addq.l #4,sp`
  (`miscasm.S:238-250`). Reason, stated in the source: EmuTOS clobbers
  `d0-d1/a0-a1` only, original TOS also `d2/a2`, so the glue saves them for
  foreign code (`miscasm.S:194-199`).
* **Arguments:** `Bconstat`/`Bconin`/`Bcostat`: none. `Bconout`: two 16-bit WORDs
  on the stack (`handle`, `what`; `what` is the whole WORD the caller pushed,
  not masked to a byte by `bconout()` itself [C] `references/emutos/bios/bios.c:1009`).
* **Return:** `d0.l` of the routine is returned unchanged by `protect_*` and by
  the trap (no masking or normalisation in `bconstat`/`bconin`/`bconout`/`bcostat`
  [C] `references/emutos/bios/bios.c:932,976,1009,1161`). Conventions of the default routines:
  status -1 ready / 0 not; `Bconin` the character (CON: the packed key LONG)
  (`references/emutos/bios/bios.c:894-912,946-956`); `Bconout` non-zero accepted, 0 refused.
  `Fwrite` to a device and `Cauxout`/`Cprnout` pass the value on
  (`bdos/bdosmain.c:634`, `bdos/console.c:333,342`).
* **State** [C]: the routine runs inside the trap-13 handler, in **supervisor
  mode**, as a subroutine (`jsr (a0)`) [C] `references/emutos/bios/vectors.S:1332`.
  When the trap came from user mode the handler switches to the **user stack**
  (`move.l usp,sp`) [C] `references/emutos/bios/vectors.S:1320-1321`, so the routine runs in supervisor
  mode on the caller's stack. The interrupt mask is the caller's; the trap does
  not change it [I: 68k exception entry, not in the EmuTOS source].
* **Re-entrancy** [C]: the handler keeps its saved registers on a stack of save
  areas (`_savptr`, `references/emutos/bios/vectors.S:1283,1317,1335,1356`) so a routine may itself issue
  a BIOS/XBIOS call. If the routine calls `Bconout` for the **same** slot it
  re-enters itself (a patch that wants the old behaviour calls the saved old
  pointer directly; nothing prevents the recursion) [I]. Interrupts keep
  running while the routine spins; e.g. `bconin1` busy-waits on the iorec
  while the receive interrupt fills it (`references/emutos/bios/serport.c:202-210`).
* **No fault protection:** a routine that faults crashes the BIOS call; the glue
  only saves two registers (`miscasm.S:194-199`).

---

## 4. What a program does with a slot

Convention [I from the structure of the tables, no program in the trees uses it]:
in supervisor mode (`Super`/`Supexec`), read the old pointer from
`bconout_vec[n]`, write the new routine address, and have the new routine either
handle the byte or fall through to the saved pointer (a chained redirector: a
serial-to-screen, printer spooler or console capture TSR). `bconmap` keeps such
a patch of slot 1 per device (1.3). The patch is global: EmuTOS has one table in
memory shared by every process and accessory.

**Programs in the searched trees that do it: none** [C, by search]. Trees
searched, case-insensitive for `bcon(out|in|stat)_vec`, `bcostat_vec` and the four
addresses (`0x51e`/`0x53e`/`0x55e`/`0x57e`, `$51e`...):

* in the worktree: `sdk/` (including `sdk/apps/*` through the linked trees, `-R`),
  `sdk/overlays/`, `sdk/examples/`, `programs/`, `tosdump/`, `tools/`;
* **the gitignored `Applications` tree was searched** (main repository,
  read only): text sources (`*.c *.h *.S *.s *.asm *.i *.cpp *.inc`) of
  `cflib-git`, `doomgeneric`, `ldg-2`, `ldg-src`, `mintlib-src`, `pml-2.03`,
  `qed`, `thing-neo-codeSVN-r62`, `windom-1.21.3`, `z-tools`, `Vanilla-Conquer-Atari-ST`; `Conquer-VDI` and `doom-wad` hold no
  source file. The only matches were decimal literals in `mintlib` tests
  (`test-iformat.c`, `test-fformat.c`), no slot access. Binary programs
  (`.PRG`, `.APP`) were **not** searched.
* The only mention in `tosdump` is the coverage text
  `tosdump/cases/COVERAGE-BIOS.md:63@Bconstat`.

Gap "no local source": the standard image is built by `tools/make-sd-image.sh`
from a recipe table (`tools/make-sd-image.sh:72@argvtest@argvtest`) and `build_example` calls, all
of local sources (`sdk/examples`, `sdk/libc/tests`, `tosdump`, the linked
`sdk/apps/*`). **I did not map every executable of a manifest to its recipe**
(no manifest of the standard image is in the tree; `*.manifest` files exist only
inside `measurements/`), so the statement "the gap is empty by construction" is
**[I]**, not established; STOP block 2 in "Open points".

---

## 5. NewTOS today

* **The tables do not exist.** Page 0 of every process is zeroed and then filled
  by `populate_sysvars` [C] `tos-api/src/bdos/process/loader.rs:670-672@populate_sysvars`;
  nothing in the loader writes `$51E`-`$59D` (the `$5xx` writes are `$506`,
  `$50A`, the BIOS20 cells `$50E`, `$512`, `$5A0`-`$5A8`, `$5AC/$5B0`:
  `loader.rs:1149@populate_sysvars`, `loader.rs:2238@write_bios20_cells`;
  a `grep` for `0x51E|0x57E|0x59E|bconout_vec` over `tos-api/src` and
  `kernel/src` finds only comments). A program reads **0** from every slot [C].
* **Nothing watches them.** `PAGE0_HOOKS` has ten cells and none in `$51E-$59D`
  [C] `tos-api/src/bdos/process/hooks.rs:283@PAGE0_HOOKS`; the page-0 check
  compares only those [C] `hooks.rs:319@check_page0`.
* **Dispatch is native.** `bios::dispatch` routes functions 1, 2, 3, 8 to
  `chardev::bconstat/bconin/bconout/bcostat` [C]
  `tos-api/src/bios/mod.rs:103-106@BCONSTAT`; those read one table of Rust
  `CharDevice` objects, `static DEVICES` indexed 0..5 [C]
  `tos-api/src/bios/chardev.rs:365@DEVICES`, through `device(handle)`, which
  implements the EmuTOS order of 2 (Bconmap branch first, then `0 <= handle`)
  [C] `chardev.rs:413@device`. Handles 6 -> the AUX entry, 7 and up -> 0 (one
  `Bconmap` entry) [C] `chardev.rs:413@device`, `tos-api/src/xbios/bconmap.rs:92@MAPTABSIZE`.
  `bcostat_handle` has the 3/4 swap [C] `chardev.rs:448@bcostat_handle`.
* **The GEMDOS and kernel callers do not use the trap.** They call the same
  Rust core directly: `conout` [C] `tos-api/src/gemdos/console.rs:431@conout`,
  `cauxout` `:536@cauxout`, `cprnout` `:554@cprnout`, `rawio` `:593@rawio`,
  the `Fwrite`-to-device loop, the AES bell `tos-api/src/aes/form.rs:671@bconout_handle`,
  `Midiws` `tos-api/src/xbios/system.rs:93@bconout_handle`. Standard output on
  CON bypasses even the device table: `tos-api/src/gemdos/console.rs:644@console_write_byte`.
  Consequence [I]: a hook at the trap entry alone would not see these callers;
  on EmuTOS they all pass the slot (section 2).
* **A driver plugs in through `install_device`**, one table entry for every
  process [C] `chardev.rs:378@install_device` (the AUX driver of XBIOS15/BIOS09
  does so at boot, module doc `tos-api/src/bios/chardev.rs:31@AuxSerial`). That is a kernel-side
  registration; no program can reach it.
* **The nearest precedent for "a slot holds an address that is not callable":**
  the five slots of the `Bconmap` `MAPTAB` entry (the same kind of call-through
  slot, EmuTOS `references/emutos/bios/bios.c:928,972,1005,1157`) hold each its own address in a
  reserved, never-executable stretch of the IOREC page; a call through one is an
  instruction abort and the program ends with `Pterm(-1)`; the kernel never
  reads them back [C] `tos-api/src/xbios/bconmap.rs:147@vector_va`, module doc
  `tos-api/src/xbios/bconmap.rs:27@vector_va`.
* **The existing spec** says only that overwriting a slot is "contract for m68k
  binaries; native NewTOS ports use a NewTOS-native registration path"
  (`docs/api/bios/01-bconstat.md:185-187`) and `_state.md` section 3 lists the
  initial wiring (which this file's 1.2 confirms against the source, nothing
  corrected there); neither describes the call mechanism.

---

## 6. The kbdvec upcall: the existing model for "kernel calls program code"

Entry points [C]:

* **Table, per process,** in the private read-write page, written by the loader;
  `Kbdvbase()` returns its EL0 VA [C] `tos-api/src/xbios/kbdvecs.rs:199@kbdvbase`
  (module doc `tos-api/src/xbios/kbdvecs.rs:20@Kbdvbase`). The slots hold executable stubs in the shared
  **stub page**: `RET_STUB_VA` (`ret`) and `KBDVEC_DEFAULT_VA` (a stub that issues
  `Ssystem(2002, scancode, 0)`) [C] `tos-api/src/xbios/kbdvecs.rs:94@kbdvec_default`; stub page at
  `STUB_PAGE_VA = 0x7E000` [C] `tos-api/src/bdos/process/mmu.rs:256@STUB_PAGE_VA`,
  the area for these stubs `loader.rs:1056@KBDVEC_STUB_AREA_VA`.
* **Patched or not:** the kernel compares the slot with the default
  (`v != KBDVEC_DEFAULT_VA`) [C] `kbdvecs.rs:350@route_key` and `:224@kbdvec_of`;
  equal = the native decoder runs directly (the fast path costs one read and one
  compare per key).
* **Delivery:** an asynchronous event. The byte is queued in a 64-entry ring per
  process (`tos-api/src/xbios/kbdvecs.rs:267@RINGS`) and delivered **at the next syscall return to
  EL0** [C] `kernel/src/arch/aarch64/exceptions.rs:829@deliver_pending_kbdvec`:
  state set to **super** (`set_super(slot, true)`), `x0` = byte, `x1` = the IKBD
  IOREC pointer, handler = the current slot value, return address = the
  trampoline `TRAMPOLINE_VA`, whose `Psigreturn` restores everything
  (`ResumeSuper { prev_super }`) [C] `exceptions.rs:1809@deliver_upcall`,
  `:1949@handle_psigreturn`; nesting limit `MAX_UPCALL_NEST = 8`, overflow ends
  the process with `Pterm(-998)` [C] `tos-api/src/bdos/process.rs:80@MAX_UPCALL_NEST`,
  `kernel/src/arch/aarch64/exceptions.rs:1827@MAX_UPCALL_NEST`. While a `kbdvec` upcall runs, the mask bit
  `UPCALL_MASK_KBDVEC` stops a second `kbdvec` delivery (depth 1 for that type)
  [C] `tos-api/src/bdos/process.rs:733@UPCALL_MASK_KBDVEC`,
  `kernel/src/arch/aarch64/exceptions.rs:822@UPCALL_MASK_KBDVEC`.
* **A blocking call gives way** (restart): a read that would wait while hook bytes
  are queued returns a placeholder; the trap tail rewinds `elr` by one
  instruction (the `svc`), delivers the upcall, and the `svc` re-executes after
  the hook's `Psigreturn` [C] `tos-api/src/xbios/kbdvecs.rs:382@request_restart`,
  `exceptions.rs:694@take_restart`, `:810@restart_for_kbdvec`.
* **A synchronous call that returns a value to the program already exists:**
  `Supexec`. The trap handler delivers the program's `codeptr` as an upcall with
  super state on; the callback's `ret` lands in the trampoline; `Psigreturn`
  resumes the caller **after the `svc` with `x0` = the callback's `x0`** (64
  bits) and the old state [C] `exceptions.rs:1908@handle_supexec`,
  `:2053@SupexecReturn`, `tos-api/src/bdos/process.rs:604@SupexecReturn`;
  rule S6 `docs/api/_super-state.md:96-107`. The callback may make system calls.
* **Where upcalls can be delivered:** only by rewriting the trap **frame** at the
  end of a trap handler (EL0 caller; `frame.spsr & 0xF == 0`)
  [C] `exceptions.rs:1809@deliver_upcall`, `:694@take_restart`. Code that runs
  *inside* a kernel function (a GEMDOS call in the middle of writing a string)
  has no frame to redirect unless it is made restartable: the same restart as
  for blocking reads, or a per-call state machine [I].
* **The calling convention for a native EL0 program is AAPCS64:** up to eight
  argument registers `x0..x7`, result in `x0` (sign-extended `i64` for a LONG)
  [C] `tos-api/src/trap.rs:3-6@AAPCS64`. The `kbdvec` upcall follows it
  (`x0` = scancode).

---

## 7. What "per-process page 0" means for a patched slot

* Page 0 `[0, 0x1000)` is **per process**: each process has its own 4-KiB page at
  user VA 0, filled at load [C] `loader.rs:670-672@populate_sysvars`,
  `tos-api/src/bdos/process/mmu.rs:657@page0_kva`. EL0 read-only outside the super
  state, read-write in it [C] `docs/api/_super-state.md:72-80` (S2).
* So a program that patches `bconout_vec[n]` writes **its own page's cell**. A
  second process (a `Pexec` child, a desk accessory, the desktop) has a fresh
  page with its own default value in that cell. On EmuTOS there is one table; a
  patch made by a TSR (`Ptermres`), a parent or an accessory is seen by every
  later caller [C] (one memory cell, section 1) [I that this is observable: no
  program in the trees depends on it].
* **A precedent for "one cell for all processes":** the vector cells
  `$000`-`$40B` are **one shared cell**, every page 0 carries a copy written at
  load and again whenever the cell changes; a direct write of a copy is adopted
  into the shared cell at the next trap edge; the installing process owns it
  (ADR-031 rule 3) [C] `tos-api/src/bios/vectors.rs:35@MEM11` (module doc),
  `:280@adopt_page0_write`, ADR-031 amendment BIOS16 (`docs/MEMORY.md:3127`
  region, addendum 2026-10-30). That model stores and warns; it **never calls**
  a cell, because an EL0 handler address means nothing in another address space
  (`tos-api/src/xbios/kbdvecs.rs:18@address`): the one place that *calls* a hook of a
  process that is not running is refused for exactly that reason (`tos-api/src/xbios/kbdvecs.rs:43@D9`,
  D9). A BIOS slot routine would have to be mapped in the address space of the
  process whose trap it serves [I].
* The `kbdvec` precedent answers "whose table" differently: the table of the
  **innermost started process** (not of the caller) gets the key; an accessory's
  table is never consulted [C] `kbdvecs.rs:370@hook_owner`, `docs/api/_super-state.md:143-148`
  (S13). For a **BIOS call** there is no ambiguity of that kind: the caller is the
  process whose trap it is. The accessory case: an accessory runs in its own
  address space with its own page 0; its patch is seen by itself only, and by no
  other process [I], where on EmuTOS it is global.

---

## 8. The cost in the output path

What every output character takes **today** [C]: `svc` -> exception entry ->
`bios::dispatch` (`tos-api/src/bios/mod.rs:103-106@BCONSTAT`) -> `chardev::bconout`
(`chardev.rs:570@bconout`) -> `device()` (arithmetic and one atomic load of a
`DEVICES` cell, `chardev.rs:413@device`, `:391`) -> the `CharDevice` method.
GEMDOS paths skip the trap and call `bconout_handle` directly
(`tos-api/src/gemdos/console.rs:431@conout`). In super state the page-0 check additionally runs
before and after the trap (`hooks.rs:657@before_trap`, `:670@after_trap`).

What a *served* slot adds (counted from the code, **not measured**; no number
here is a timing):

* To decide "patched or not" the kernel must read the running process's slot:
  `slot_for(current())`, a **linear scan over `PROCESS_TABLE`** (16 entries)
  [C] `tos-api/src/bdos/process.rs:1418@slot_for`, `MAX_PROCESSES = 16`
  (`tos-api/src/bdos/process.rs:69@MAX_PROCESSES`); then the page-0 cell through `page0_kva(slot)` (an array
  index, `tos-api/src/bdos/process/mmu.rs:657@page0_kva`) and one unaligned 32-bit load; then one compare
  with the default. [I: three small steps per character on the unpatched path;
  `route_key` does the same for keys.]
* The patched path costs an upcall round trip: saving 30 registers and four
  frame values (`exceptions.rs:1809@deliver_upcall`), the routine, a
  `Psigreturn` svc and the restore (`exceptions.rs:1949@handle_psigreturn`) [C
  for the steps, **no timing measured**].
* If GEMDOS callers are to honour a patch as on EmuTOS (section 9, Q2), every
  GEMDOS output byte pays the same check, and `Cconws`/`Fwrite` would need a
  restart per patched byte [I].

A measurement plan is in section 11 (P8); the owner can ask for it before
choosing.

---


## 9. The contract as decided (owner, 2026-11-27)

Each subsection states the decision [D] with its source basis. What the source
leaves to the developer is in section 13.

### 9.1 What a slot holds (Q1 A) [D]

* The loader writes the 32 cells `$51E`-`$59D` of every process's page 0 with
  **executable stubs of the shared stub page**, one stub **per distinct EmuTOS
  routine**, so that two cells hold equal values exactly when EmuTOS's two cells
  hold equal values (1.2). A program that reads a cell, patches it and chains to
  the old value reaches a callable stub that runs the native NewTOS behaviour of
  that routine (9.8).
* **The 16 distinct routines of the four tables, plus the four of slot 1 = 20
  stubs.** Stub ids are the developer's; the set and the cells are fixed here
  (initialiser `references/emutos/bios/chardev.c:30-45` [C]; slot 1
  `references/emutos/bios/serport.c:997-1001` [C]):

  | Stub (EmuTOS routine) | Cells that hold it (table[slot]) | Native action reached through it (9.8) |
  |---|---|---|
  | `char_dummy` | `bconstat[0,4,5,6,7]`, `bconin[4,5,6,7]`, `bcostat[5,6,7]` (12 cells) | returns 0 (`references/emutos/bios/chardev.c:50-52`) |
  | `charout_dummy` | `bconout[6,7]` | returns 0 (`chardev.c:55-58`) |
  | `bconin0`, `bcostat0`, `bconout0` | `bconin[0]`, `bcostat[0]`, `bconout[0]` | device 0 (PRT) entry's `bconin` / `bcostat` / `bconout` |
  | `bconstat2`, `bconin2`, `bcostat2`, `bconout2` | `[2]` of each table | device 2 (CON) entry |
  | `bconstat3`, `bconin3`, `bconout3` | `bconstat[3]`, `bconin[3]`, `bconout[3]` | device 3 (MIDI) entry |
  | `bcostat4` | `bcostat[3]` | device **4** (IKBD) entry's `bcostat` |
  | `bcostat3` | `bcostat[4]` | device **3** (MIDI) entry's `bcostat` |
  | `bconout4` | `bconout[4]` | device 4 (IKBD) entry's `bconout` |
  | `bconout5` | `bconout[5]` | device 5 (raw CON) entry's `bconout` |
  | slot 1: `bconstat1`, `bconin1`, `bcostat1`, `bconout1` (Q6) | `[1]` of each table | device 1 (AUX) entry (the kernel's AUX driver or the no-cable entry, `tos-api/src/bios/chardev.rs:365@DEVICES`) |

  The IKBD/MIDI swap of `bcostat` is in the table (`bcostat[3]` holds `bcostat4`,
  `bcostat[4]` holds `bcostat3`, `chardev.c:40-42` [C]); the native
  `bcostat_handle` has the same swap (`tos-api/src/bios/chardev.rs:448@bcostat_handle`).
  The stubs keep it: the stub in `bcostat[3]` answers with the IKBD entry's
  status, as `Bcostat(3)` does natively [I from the two cited lines].
* **No stub value equals an EmuTOS ROM address**; this cannot be matched and is
  not part of the contract (the stub addresses are in the stub page, below
  4 GiB: `tos-api/src/bdos/process/loader.rs:996@STUB_PAGE_VA`, the comment on
  the 32-bit OSHEADER fields). What is contract: non-zero, the equality classes
  above, slot 1 equal to no other cell. The oracle shows the same classes on both
  profiles (slot 1 differs from every other cell, `falcontc` included: BIOS21,
  1.3 [C]).
* **Capacity [I]:** a stub of seven instructions (`mov x3,x1; mov x2,x0; mov
  x1,#id; mov x0,#mode; mov x8,#0x154; svc #1; ret` = 28 bytes, the shape of
  the `kbdvec_default` stub, `tos-api/src/xbios/kbdvecs.rs:94@kbdvec_default`)
  in 32-byte steps: 20 x 32 = 0x280 bytes. The stub page ends at
  `STUB_PAGE_VA + 0x1000`; the last claimed area is the reset entry
  (`tos-api/src/bdos/process/loader.rs:1065@RESET_STUB_AREA_VA`, 0x20 bytes at
  `+0x80`), so `+0xA0` to `+0x1000` is unclaimed [C for the constants, I for the
  arithmetic]. Encodings are checked with clang by the developer, as
  `kbdvecs.rs` does for its stubs.
* The loader fills the cells at load (a fresh page 0,
  `tos-api/src/bdos/process/loader.rs:670-672@populate_sysvars`). A cell is a
  32-bit LONG at an address that is 2 mod 4 (1.1).

### 9.2 Which callers reach a patched slot (Q2 B) [D]

On EmuTOS every character call passes the slot; NewTOS serves the same set
**of callers that run on a program's behalf** and, for a caller it cannot make
resumable, falls back to Q8 (warn). Classes: **T** the BIOS trap (a
program's `Bconstat`/`Bconin`/`Bcostat`/`Bconout`); **G** a GEMDOS console or
device call, whose kernel code makes the slot calls mid-function; **K** a
call made from AES or VDI code inside a larger kernel routine.

| EmuTOS caller (slot passed, section 2) | NewTOS path today (section 5) | Class | How it reaches a patched slot |
|---|---|---|---|
| `Bconstat`/`Bconin`/`Bcostat`/`Bconout` trap | `tos-api/src/bios/mod.rs:103-106@BCONSTAT` -> `chardev::bconstat/bconin/bcostat/bconout` | **T** | before the native dispatch, the trap handler reads the process's cell for `(table, handle)`; a cell that differs from its stub is delivered as an upcall (9.3) and the native path never runs. Handles 6 and up read no cell (9.6). |
| `Cconin` (`xconin`), `Cnecin`, `Crawcin`: `conbrk` = `Bconstat(h)`, if non-zero `Bconin(h)`; `getch` = `Bconin(h)`; echo `Bconout(h, ch)`; `Ctrl-C` ends (`references/emutos/bdos/console.c:206-261,351-410`) | `tos-api/src/gemdos/console.rs:372@conbrk`, `:452@getch`, `:419@conout` | **G** | the call sequence of EmuTOS, each slot call made as in 9.3; the result built from the routines' values as EmuTOS builds it (R1 for the mechanism) |
| `Cconout`: `tabout` -> `conout` -> `conbrk`, `Bconout(h, ch)` | `tos-api/src/gemdos/console.rs:431@conout`, `:436@tabout` | **G** | as above; `what` = the 16-bit `ch` as the program passed it (section 2) |
| `Cconws`, `Fwrite` to `-1`: `tabout(h, (unsigned char)c)` per byte | `tos-api/src/gemdos/console.rs:1114@cconws`, `:1262@device_write_with` | **G** | per byte: `Bconstat(2)` (and `Bconin` if ready), then `Bconout(2, c)` |
| `Fwrite` to `-2`, `-3` (not the console): `Bconout(h, (unsigned char)c)` per byte, **stops at the first result 0** and returns the count so far (`references/emutos/bdos/bdosmain.c:631-634`) | `tos-api/src/gemdos/console.rs:1362@device_write_with` | **G** | the routine's result decides the stop, as native |
| `Cauxout`, `Cprnout`: `return Bconout(h, ch)` (`references/emutos/bdos/console.c:331-343`) | `tos-api/src/gemdos/console.rs:566@cauxout`, `:554@cprnout` | **G** | the routine's LONG is the GEMDOS result |
| `Cauxin`: `return Bconin(h)` (`references/emutos/bdos/console.c:433-435`) | `tos-api/src/gemdos/console.rs:521@cauxin` | **G** | likewise |
| `Cconrs`, `Fread` on `-1..-3`: `cgets` (`getch`, `conout`, `cookdout`; `references/emutos/bdos/console.c:530-582`; `references/emutos/bdos/bdosmain.c:604-616`) | `tos-api/src/gemdos/console.rs:1056@cconrs`, `:1201@device_read_with` | **G** | the sequence of `getch`/`conout` calls of `cgets` |
| `Crawio`: write `Bconout(HXFORM(p_uft[1]), parm)` (`references/emutos/bdos/console.c:441-452`); read `constat(i) ? getch(i) : 0` | `tos-api/src/gemdos/console.rs:624@rawio` (the CON write bypasses the table, `:607`) | **G** | the write passes slot 2 (or the device's) with the unmasked WORD |
| `Cconis`, `Cauxis` (`constat`: typeahead first, else `Bconstat(h)`); `Cconos`, `Cprnos`, `Cauxos` (`Bcostat(h)`) (`references/emutos/bdos/console.c:143-188`) | `tos-api/src/gemdos/console.rs:92@constat`, `:1078@cconos` | **G** | one slot call; typeahead short-cuts it exactly as EmuTOS (no slot call when a key is queued) |
| AES form dialog bell: `Bconout(2, 0x07)` (`references/emutos/aes/gemfmlib.c:333`) | `tos-api/src/aes/form.rs:671@bconout_handle` | **K** | see R2; until the developer makes it resumable: not served, Q8 warning |
| VDI VT52 writer `bios_conws` (the alpha escapes) (`references/emutos/vdi/vdi_esc.c:39-43`), `v_curtext` through `Crawio` (`:196-207`) | `tos-api/src/vdi/escape.rs:685@puts` (writes the automaton directly under the backend lock), `:829@rawio` | **K** | see R2; not served, Q8 warning |
| VDI locator/string key poll `Bconstat(2)`, `Bconin(2)` (`references/emutos/vdi/vdi_mouse.c:210-211`, `references/emutos/vdi/vdi_input.c:219-220`) | `tos-api/src/vdi/input.rs:107@try_read_key_word` (host key ring, not the table) | **K** | see R2; not served, Q8 warning on `bconstat_vec` / `bconin_vec` |
| the desktop, EmuCON, any program | EL0 programs (`programs/desktop`, ported apps) issue the trap | **T** | as the first row |
| **Midiws** | `tos-api/src/xbios/system.rs:93@bconout_handle` | none | **not a slot caller on EmuTOS** (`midiws` calls `bconout3` directly, section 2): stays native, never reads `bconout_vec[3]` |
| kernel diagnostics: `kprintf`, crash report, boot console | `kernel/src/arch/aarch64/crash.rs:28@console_write_byte` etc. | none | EmuTOS calls `bconout2/3/1` directly (section 2): native, no slot |

Classification **T** and **G** is the decision; the **K** rows rest on my reading
of the NewTOS call sites and are flagged in section 13 (R2) because the owner's
wording of Q8 ("callers without a program frame") is a premise I could not confirm
for the AES bell. **BIOS24 answers that reading: section 9.2.1.**

#### 9.2.1 Class K as read for TASK/BIOS24 (2026-12-17)

Labels as above; every EmuTOS line was read at the pin in this run. NewTOS lines are
those of `main` at `143d2ed5a` (BIOS22 landed, `aa8eb691f`).

**The premise of Q8 is false for all four sites [C/I].** Every class K call runs
inside a trap of an EL0 program: the AES bell inside `form_do`'s `svc #2` (selector
200, `kernel/src/arch/aarch64/exceptions.rs:538@dispatch`), the VDI sites inside
`svc #2` selector 115 (`:531`). A frame to redirect exists at the trap tail, exactly
where BIOS22 already delivers class T and G (`bcon_request`,
`kernel/src/arch/aarch64/exceptions.rs:705@bcon_request`, reached for every trap class).
What is missing is only the resumable form of the kernel routine that sits between the
slot calls.

**EmuTOS sites (complete: a search of `aes/*.c` and `vdi/*.c` for `Bconout`, `Bconin`,
`Bconstat`, `Bcostat`, `Cconout`, `Cconws`, `Cconin`, `Crawio`, `Crawcin`, `Cnecin`,
`Cauxout`, `Cprnout`, `Cauxin`, `Cconis`, `Cconos` as calls finds exactly these) [C]:**

| # | Site | Call order at the pin | Slot passed | Result used |
|---|---|---|---|---|
| K1 | AES `fm_do`, click on no object (`references/emutos/aes/gemfmlib.c:327-335`) | per event of the loop `ev_multi(MU_KEYBD\|MU_BUTTON)` (`:312-317`); on `MU_BUTTON` with `ob_find` = `NIL`: `Bconout(2, 0x07)`, then `next_obj = 0` (`:332-336`); the loop continues with the end-of-field clean-up (`:341-345`) | `bconout_vec[2]`, `what` = 7 | none: the LONG is dropped |
| K2 | VDI `bios_conws` (`references/emutos/vdi/vdi_esc.c:39-43`): `while (*string) Bconout(2, *string++)`; used by `escfn2` .. `escfn11`, `escfn13`, `escfn14` | strings, byte by byte, in order, stopping at the first NUL: `v_exit_cur` `ESC H ESC f ESC E` (6 bytes, `:83`); `v_enter_cur` `ESC E ESC e CR` (5, `:95`); `v_curup/down/right/left/home` `ESC A/B/C/D/H` (2 each, `:104,113,122,131,140`); `v_eeos` `ESC J`, `v_eeol` `ESC K` (`:149,158`); `vs_curaddress` `ESC Y` then `0x20 + INTIN[0] - 1` then `0x20 + INTIN[1] - 1`, each cut to a `char`, and the string ends at the first NUL byte (`vdi_esc.c:171-182`); `v_rvon` `ESC p`, `v_rvoff` `ESC q` (`:215,224`) | `bconout_vec[2]`, `what` = the byte (0..255) | none (`bios_conws` is `void`) |
| K3 | VDI `v_curtext` = `escfn12` (`references/emutos/vdi/vdi_esc.c:196-207`): `cnt = CONTRL[3]`, then `crawio(*chr++)` per INTIN WORD; `crawio` = `Crawio(ch)` (`:29-32`), i.e. GEMDOS function 6 through `trap #1` | per WORD: `xrawio(parm)` (`references/emutos/bdos/console.c:437-452`): `parm == 0xFF` (the whole WORD) -> `constat(HXFORM(p_uft[0])) ? getch(...) : 0`, which is `Bconstat(h)` (unless the BDOS typeahead holds a key, `:143-153`) and `Bconin(h)`; every other WORD -> `Bconout(HXFORM(p_uft[1]), parm)` with the **unmasked WORD** | `bconout_vec[h]` (h = 2 when stdout is the console), or `bconstat_vec[h]`/`bconin_vec[h]` for the WORD `0x00FF` | none (the VDI discards `crawio`'s value) |
| K4 | VDI locator and string key polls: `gloc_key` (`references/emutos/vdi/vdi_mouse.c:195-231`), `gchr_key` (`references/emutos/vdi/vdi_input.c:215-225`) | `gloc_key`: if `cur_ms_stat & 0xc0` (a button change) -> terminator `0x20`/`0x21`, **no slot call**; else `if (Bconstat(2))` then `ch = Bconin(2)` (`:210-211`). `gchr_key`: `if (Bconstat(2))` then `Bconin(2)` (`:219-220`). Callers: `vdi_v_locator` request mode `while (!(gloc_key() & 1)) {}` (`vdi_mouse.c:292-294`, bracketed by `dis_cur()` at `:290` and `hide_cur()` at `:301`), sample mode one `gloc_key()` (`:303`); `vdi_v_string` request mode `while (gchr_key() == 0);` per character (`vdi_input.c:92`), sample mode `while ((gchr_key() != 0) && (i < j))` (`:101`), where the poll runs **before** the `i < j` test | `bconstat_vec[2]`, and `bconin_vec[2]` only after a non-zero status (LONG test) | `Bconin`'s LONG: `TERM_CH = (WORD)(ch >> 8) \| (ch & 0xff)` (`vdi_mouse.c:212-214`, `vdi_input.c:221-223`: bits 8-23 of the LONG, OR the low byte), then `& 0x00ff` or `& mask` at the callers (`vdi_mouse.c:294,306`, `vdi_input.c:93,102`) |

The busy loops of K4 have no EmuTOS-side waiting: the interrupts keep the keyboard
filled. With a **patched** `bconstat_vec[2]` the poll sequence is fully determined by
the routine's values; with the native cells it is timing-dependent (a probe can count
polls only with a routine that scripts the values) [I].

**What BIOS22 already provides (read in `aa8eb691f`'s tree) [C]:**

* `Ctx` with `bconstat`, `bconin`, `bconout`, `bcostat` that call a patched cell as an
  await point and otherwise run natively (`tos-api/src/bios/bconvec.rs:599@Ctx`);
  `run(space, make)` runs an `async fn` natively to its end when the process has no
  patched cell, else heap-parks it and posts the request
  (`tos-api/src/bios/bconvec.rs:730-750@run`); `resume(slot, depth, x0)`
  (`:769@resume`) re-enters it; the park store is keyed by process and upcall depth
  (`:790-850`).
* The trap tail delivers the request for **any** trap class and finishes the call with
  `complete_call_tail(frame, v)` on `Step::Done(v)`
  (`kernel/src/arch/aarch64/exceptions.rs:705@bcon_request`, `:2573@deliver_bcon_request`,
  `:2653@bcon_psigreturn`). `Done(v)` becomes `x0`.
* The async bodies of the GEMDOS console calls, among them the `Crawio` body
  (`tos-api/src/gemdos/console.rs:630@rawio_body`), which K3 can await unchanged: today
  `rawio` runs it through `run_native` (`:624@rawio`).
* The warning plumbing for K (`note_native`, `NativeCaller`, `run_native`,
  `hooks::Kind::PassedNatively`) which the ticket removes.

**What each site needs (the resumable form):**

* **K2, K3, K4 (VDI, exception stack, the call is a plain function).** Same shape as
  class G: the VDI function becomes an `async fn` over `Ctx`; `run(space, ...)` serves it
  when a cell is patched. State to keep across a stop, all of it small:
  * K2: the byte string (<= 6 bytes, a local array) and the index, i.e. "write byte *i*
    next". The call ends after the last byte: no result beyond the dispatcher's tail. With
    a patched cell the byte goes **to the routine only** (EmuTOS has no second path); the
    NewTOS automaton is touched only by the native cell. `vs_curaddress` today does not
    write bytes at all but sets the cursor (decision Q6, `tos-api/src/vdi/escape.rs:823@note_vt52_writer`);
    a served form must send the four bytes as EmuTOS does, including the early stop at a
    NUL (`vdi_esc.c:171-182`) [I: follows from the source].
  * K3: `cnt`, the index into INTIN and the INTIN pointer; each WORD is one `rawio_body`
    await. The sentinel `0x00FF` makes the WORD a **read** (`bconstat_vec`, `bconin_vec`)
    instead of a write, as already in `rawio_body` (`tos-api/src/gemdos/console.rs:630-641@rawio_body`).
  * K4: for `v_locator` request mode the bracket `show` ... `hide`
    (`tos-api/src/vdi/input.rs:128@v_locator`) is entered before the loop and left
    after it, so "the cursor is shown" is part of the state; per iteration the order is
    button terminator first, else `bconstat`, then `bconin` only on non-zero. For
    `v_string` request mode the state is `(i, j, mask, TERM_CH)`; sample mode `(i, j)`.
    Each native iteration keeps the `pump_input()` call of today (`tos-api/src/vdi/input.rs:149@pump_input`).
  * **The VDI epilogue is part of the state.** `dispatch_in` ends with
    `pb.set_contrl(C_NPTSIN, n_ptsin)` and returns `flip_y` as `x0`
    (`tos-api/src/vdi/mod.rs:403-434@dispatch_in`, `kernel/src/arch/aarch64/exceptions.rs:531@dispatch_in`);
    the resumed form must run it after the last stop and answer `Done(flip_y)`.
    `Vdipb` holds a kernel alias of the caller's CONTRL (`tos-api/src/vdi/mod.rs:107-112@Vdipb`);
    after an upcall the routine could have changed the program's memory map, so the resumed
    form should rebuild it from the saved user address, not keep the alias [I].
  * Reentrancy: EmuTOS's VDI keeps `CONTRL`/`INTIN`/`PTSIN` in globals, so a routine that
    makes its own VDI call clobbers them for the interrupted call (`escfn12` re-reads
    `CONTRL`/`INTIN` through the globals only at the start, `vdi_esc.c:201-206`); NewTOS
    keeps `pb` per call. Not an observable contract; not reproduced [I].
* **K1 (AES, the fiber).** `form_do` is not a plain function: it runs on the AES fiber
  stack (`tos-api/src/aes/thread.rs:237@call`), with `fm_own(TRUE)` held and a loop that
  spins on `pump_input` (`tos-api/src/aes/form.rs:559-720@run_form`). The BIOS22 mechanism
  (`run`, heap-parked `Future`) does not fit: the frozen state is the fiber stack, and the
  AES trap's tail returns early on a stall (`kernel/src/arch/aarch64/exceptions.rs:657@pending_stall`)
  before `bcon_request`. The existing mechanism that does fit is the **`G_USERDEF`
  stall**: `block_for_userdef` freezes the fiber, the kernel redirects the caller's frame
  to EL0 code, and the upcall's `Psigreturn` resumes the fiber and, when it completes,
  restores the captured origin frame (`tos-api/src/aes/thread.rs:306@block_for_userdef`,
  `:335@resume`; `kernel/src/arch/aarch64/exceptions.rs:891-930@deliver_userdef_stall`,
  `:1985-2016@handle_psigreturn`). It needs a second stall kind: the descriptor is today
  `{ub_code_va, parmblk_ptr}` (`tos-api/src/aes/thread.rs:212@UserdefStall`) and the upcall
  goes through the userdef trampoline, which calls `WORD ub_code(PARMBLK*)`; the bell
  needs the routine's own VA with `x0 = 2`, `x1 = 7`, super state on (9.3), no mask bit,
  and a `Psigreturn` arm that ignores `x0`, restores the super state and calls
  `thread::resume(0)`. The resume point is the statement after the bell: `next_obj = 0`
  (`gemfmlib.c:334-335`, `tos-api/src/aes/form.rs:672@bconout_handle`). State: nothing beyond the frozen fiber [I].
  Consequences to state in the contract: while the fiber is suspended
  `aes::thread::is_suspended()` gates the timer-driven input pump
  (`tos-api/src/aes/thread.rs:143@is_suspended`). A routine that makes an AES call of its
  own while the fiber is frozen is **not guarded today**: the doc comment names a
  "step-3 reentrancy guard" that "reads" `AES_STATE_SUSPENDED`
  (`tos-api/src/aes/thread.rs:131@AES_STATE_SUSPENDED`), but no code outside `thread.rs` reads the state
  (search of `tos-api/src` and `kernel/src`), and `call` reuses the static
  `AES_ENTRY_CTX`/`AES_THREAD_CTX` (`:237-262`) [I: from the search, not from a run]. A patched bell routine that calls the AES would corrupt the frozen fiber unless the developer first adds that guard (STOP-block 1 below). EmuTOS has no such limit. An alternative that avoids the
  stall (queue the bell and call the routine after `form_do` returns) changes the order
  against everything else the routine can observe and is **not** the EmuTOS order [I].
* **K3 is a class G call made from class K.** It needs the GEMDOS part of BIOS22
  (`rawio_body`, the typeahead rule of `constat`) with a VDI-side state around it; no new
  GEMDOS mechanism.

**What the probe can and cannot measure (for the tester) [I].** B14 exists in
`tosdump/probes/bvprobe.c:211-262@case_b14` (v_exit_cur, six bytes). K2 and K3 are
measurable the same way (`v_curtext` with a chained routine, plus the `0x00FF` WORD with
scripted `bconstat`/`bconin` routines). K4 is deterministic only with scripted routines:
`vsm_string` / `vsm_locator` in sample mode with a `bconstat_vec[2]` routine returning
1, 1, 0 and a `bconin_vec[2]` routine returning scripted LONGs gives a fixed call
sequence on both sides. K1 needs a left click on empty space inside a running
`form_do`, i.e. mouse injection on both sides; whether a tosdump case can inject the click on the
Hatari side is **not established** here (STOP-block 2 below).

### 9.3 Call convention of a patched routine (Q3) [D]

* **State:** the routine runs with the **super state on**, restored at return
  (the `kbdvec` rule S11 and `Supexec` rule S6, `docs/api/_super-state.md:96-107,137-142`). It
  runs on the caller's stack (the upcall's `SP_EL0 & ~0xF` minus 0x20,
  `kernel/src/arch/aarch64/exceptions.rs:1809@deliver_upcall`), as EmuTOS runs it
  on the user stack (`references/emutos/bios/vectors.S:1320-1321`).
* **Arguments (AAPCS64):** `Bconstat`/`Bconin`/`Bcostat`: none. `Bconout`: `x0` =
  `handle` (the WORD, zero-extended), `x1` = `what` (the WORD as passed,
  zero-extended; not reduced to a byte, section 2). The m68k stack words
  of EmuTOS (`references/emutos/util/miscasm.S:238-250`) have no meaning for AArch64
  code; a C routine `LONG f(WORD dev, WORD c)` is the same source on both
  sides only through a per-side prologue (section 12).
* **Result:** the **low 32 bits of `x0`, sign-extended** to 64 bits, are the
  BIOS result (a LONG: `references/emutos/bios/bios.c:932,976,1009,1161` return `d0.l` unchanged
  [C]). This is not `Supexec`'s raw 64 bits (S6): a new `Disposition` variant
  of `tos-api/src/bdos/process.rs:576@Disposition` resumes the caller after its
  `svc` with that `x0` and the old super state (the `ResumeSuper` and
  `SupexecReturn` arms of `kernel/src/arch/aarch64/exceptions.rs:2053@SupexecReturn` are the model).
* **Mechanism for class T [I]:** a `Supexec`-shaped upcall delivered at the trap
  entry before the native dispatch (`kernel/src/arch/aarch64/exceptions.rs:1908@handle_supexec` is the
  model; a BIOS call has an EL0 frame to redirect). A call made *inside*
  the routine (it may make any system call, as a `Supexec` callback may, S6)
  nests on the same stack of saved contexts [I].
* **No fault protection**, as EmuTOS (`references/emutos/util/miscasm.S:194-199`): an unmapped or
  non-executable address in a cell faults the program at EL0 like a bad
  `Supexec` pointer (S6), `Pterm(-1)` with the crash report; the kernel never
  dereferences the cell value.

### 9.4 Per process (Q4 A) [D]

* The four tables live in **the process's own page 0**; the kernel calls only
  the **running** process's own cell, in its own address space. A routine
  address is valid only there.
* **Observable difference to EmuTOS:** a patch made by a resident program
  (`Ptermres`), a desk accessory or a parent is **not seen by another
  process**: the child, the desktop and every later program start with the
  defaults. EmuTOS has one table in memory (section 1.1, `references/emutos/tosvars.ld:101-104`),
  so its patch reaches every later caller. Row drafted in section 11.
* A `Pexec` child gets a fresh page 0 with the defaults; ADR-031 rule 3
  (ownership, restore at `Pterm`) does not apply: the cell dies with the page.

### 9.5 Recursion (Q5 A) [D]

* As EmuTOS: a routine that issues `Bconout` for its own slot through the trap
  is called again (no guard in the dispatch, `references/emutos/bios/bios.c:1009`; the glue only
  saves `a2`/`d2`, `references/emutos/util/miscasm.S:238-250`). **No per-slot mask** (unlike
  `UPCALL_MASK_KBDVEC`): the upcall's `mask_bit` is 0, as `Supexec`'s.
* The bound is the upcall nesting limit **8**, shared by all upcalls of the
  process (`tos-api/src/bdos/process.rs:80@MAX_UPCALL_NEST`); the ninth nested
  upcall ends the process with `Pterm(-998)` (`kernel/src/arch/aarch64/exceptions.rs:1809@deliver_upcall`).
  A `Supexec` or `kbdvec` upcall that is already running counts against the 8.
  EmuTOS has no bound (until its stack ends).
* Chaining to the old pointer reaches the native path through the stub (9.8) and
  consults no slot, so a chain never recurses.

### 9.6 Slot 1, `Bconmap`, the `MAPTAB` entries (Q6) [D]

* **Slot 1 holds the stub of the AUX entry** (9.1). The oracle holds ROM
  addresses on both profiles, different per profile (BIOS21, 1.3); NewTOS has one
  address set.
* A patched slot 1 is **kept** by `Bconmap(6)` (the only valid device,
  `tos-api/src/xbios/bconmap.rs:92@MAPTABSIZE`): EmuTOS first stores slot 1 into
  the leaving entry and then reloads it from the new one (`references/emutos/bios/serport.c:1104-1117`
  [C]); with one entry that is the identity. NewTOS `Bconmap` therefore writes
  **no cell** and never copies a `MAPTAB` entry (non-callable addresses,
  `tos-api/src/xbios/bconmap.rs:147@vector_va`) into slot 1 [I from the two
  cited facts].
* The `MAPTAB` entries (`Bconmap(-2)`, handle 6) stay **non-callable** (XBIOS05)
  and are not part of this ticket. Handles 6 and up read no cell, as on EmuTOS
  (order 2 of section 2): a patch of slots 6 and 7 is never called and, since
  EmuTOS does not call them either, **never warned** (ADR-031 rule 1 covers hooks
  EmuTOS calls).

### 9.7 What is warned (Q8) [D]

* **Four warning keys per process, one per table** (new `Hook` variants of
  `tos-api/src/bdos/process/hooks.rs:57@Hook`; names are the developer's):
  `bconstat_vec`, `bconin_vec`, `bcostat_vec`, `bconout_vec`. A key fires **once per
  process**, with the cell's value, when a call that EmuTOS would pass through
  a patched slot **runs natively instead**: a class **K** caller (9.2), or any
  other caller the developer does not make resumable (R1/R2).
* **No warning** for a patched slot that is served (T, G), nor for cells 6 and 7.
* Detection point: the call site itself reads the cell (a new detection point of
  ADR-031 rule 5). `PAGE0_HOOKS`/`check_page0` (`tos-api/src/bdos/process/hooks.rs:283@PAGE0_HOOKS`,
  `:319@check_page0`) need no entry for the tables, because a served patch needs
  no warning; the table's cells stay outside `check_page0` [I].

### 9.8 The native path behind a stub (the private dispatch) [D, mechanism I]

* Each stub issues a NewTOS-own **`Ssystem` mode** (a number from the free
  range 2000-2999 not yet used: `tos-api/src/gemdos/ssystem.rs:43@S_NEWTOS_CPUCLOCK` and `:102@S_NEWTOS_SCRPITCH`, `:108@S_NEWTOS_SDDIAG`, `:114@S_NEWTOS_SDFAULT` list
  2000-2023, 2090, 2091, the block comment `:20-24` says the gap belongs to
  nobody; `kbdvec_default` is mode 2002, `tos-api/src/xbios/kbdvecs.rs:94@kbdvec_default`) with the
  stub's id and the routine's arguments. The kernel runs **that routine's native
  behaviour directly on the device entry** named in the table of 9.1 (the
  existing `CharDevice` methods, `tos-api/src/bios/chardev.rs:365@DEVICES`),
  **without consulting any cell**. That is what makes "chain to the old pointer"
  terminate, and what a program that calls a cell's default value by hand
  reaches.
* The stub's native `bconin` (the blocking read of CON/AUX) keeps the existing
  restart behaviour for a `kbdvec` hook with queued bytes
  (`tos-api/src/bios/chardev.rs:538@bconin_handle`); whether that restart is
  sound when the stub itself runs inside a slot upcall is open (Open points 8).

---

## 10. The amendments, drafted (Q7) [D: wording goes to the owner before the developer starts]

Not entered in `docs/MEMORY.md` or `docs/api/_super-state.md`. The lead lands
them after the owner's reading.

### 10.1 ADR-031 amendment (draft)

> **Amendment (2026-11-27, owner; TASK/BIOS22.md).** The character-device tables
> `bconstat_vec`, `bconin_vec`, `bcostat_vec`, `bconout_vec` (`$51E`-`$59D`, 4 x 8
> LONGs) are **served**: a program redirects a device by patching a cell, as on
> EmuTOS. Spec: `docs/api/bios/_bcon-vec-contract.md`.
>
> 1. **Table row.** `bcon*_vec`: served for the BIOS trap and the GEMDOS console
>    and device calls of the **running process's own** page 0; a patched routine
>    runs in super state, arguments in `x0`/`x1`, result the low 32 bits
>    sign-extended. Not served, with a warning: the AES form-dialog bell, the VDI
>    VT52 writer and `v_curtext`, the VDI key polls (as far as the developer does
>    not make them resumable). `Midiws` and the kernel's own diagnostics never
>    passed the slot on EmuTOS and stay native.
> 2. **Stub row (amends the stub row of 2026-11-20, item 1).** The 32 cells hold
>    executable stubs, one per distinct EmuTOS routine (20); equal EmuTOS cells
>    hold equal values; a program that chains to the value it read reaches the
>    native behaviour of that routine. The addresses cannot be EmuTOS ROM
>    addresses.
> 3. **Rule 4 exception (the second after `_vblsem`).** The kernel reads these
>    cells **to call them**. It compares the 32-bit value with the cell's default
>    stub, never dereferences it, and hands a different value to an EL0 upcall;
>    an unusable value faults the program at EL0.
> 4. **Rule 5, one more detection point.** The call itself reads the cell. A
>    patched cell that a call passes natively (class K) is warned there, **once
>    per table and process** (four keys).
> 5. **Rule 3 (ownership).** Not applicable: each process has its own table; a
>    patch is invisible to every other process, a difference to EmuTOS recorded
>    in `docs/DEVIATIONS.md`.

### 10.2 `docs/api/_super-state.md` S10 and S11 (draft)

> **S10, add to the list of cells the kernel reads:** the 32 cells of the four
> `bcon*_vec` tables (`0x51E`-`0x59D`, LONGs at 2 mod 4): each compared (full 32
> bits) with its default stub address; a different value is a code address of
> the process, delivered to the upcall of S11 and **never dereferenced by the
> kernel**; a value that is not executable code faults the program at EL0 as
> a bad `Supexec` pointer does (S6). Cells 6 and 7 of each table are never read
> (EmuTOS reads them for no handle, `references/emutos/bios/bios.c:920-933`).
>
> **S11, add (beyond Q7, for the owner's decision):** the slot upcall runs in
> **super** state, the state before is restored at its `Psigreturn`; its
> result is the low 32 bits of `x0`, sign-extended.

---

## 11. DEVIATIONS rows, drafted

Not entered in `docs/DEVIATIONS.md` (the lead does it with the landing; section
"XBIOS, keyboard, system variables"):

```
| A resident program (`Ptermres`), a desk accessory or a parent patches a `bconstat_vec`/`bconin_vec`/`bcostat_vec`/`bconout_vec` cell (`$51E`-`$59D`) and a **different** process then makes a character call (`Bconout`, `Cconws`, `Bconstat`, ...) | the patch is in the patcher's own page 0: only the patcher's calls reach the routine; every other process, the desktop included, starts with the default stubs | one global table in memory: every later caller on the system passes the routine | read (`references/emutos/bios/bios.c:932,976,1009,1161`, tables `references/emutos/tosvars.ld:101-104`); case B12 of the probe (section 12) measures it | sanctioned, owner 2026-11-27 (Q4 A), [BIOS22](../TASK/BIOS22.md); `docs/api/bios/_bcon-vec-contract.md` 9.4 |
```

Conditional second row (entered in `docs/DEVIATIONS.md:76` by BIOS22; BIOS24 removes it
when the last class K site is served, or narrows it to the sites that stay unserved):

```
| A program patches `bconout_vec[2]` (or `bconstat_vec[2]`/`bconin_vec[2]`) and then rings the form-dialog bell, uses a VDI cursor/screen escape (`v_exit_cur`, `v_curhome`, ...), `v_curtext` or a VDI key poll | the routine is not called there; one warning per table and process | the routine is called for every byte / poll | read (`references/emutos/aes/gemfmlib.c:333`, `references/emutos/vdi/vdi_esc.c:39-43`, `references/emutos/vdi/vdi_mouse.c:210-211`) | sanctioned, owner 2026-11-27 (Q8), [BIOS22](../TASK/BIOS22.md) |
```

---

## 12. The acceptance probe, specified

Model: `tosdump/probes/svprobe.c:1@svprobe` (one C source for both sides; page-0
access in `Supexec` callbacks; address cells printed as **classes**, never as
numbers) with its runner `tosdump/probes/run-svprobe.sh` and the NewTOS build
`tosdump/build-svprobe-newtos.sh`. A `bvprobe.c` (name proposed) with
`run-bvprobe.sh` and `build-bvprobe-newtos.sh` of the same shape; **not written
here** (docs only). The oracle side is the pinned Hatari, profiles `tt` and
`falcontc`.

**Per-side routine prologue.** On m68k `protect_ww` pushes `handle` and `what`
as **one LONG** (`references/emutos/util/miscasm.S:238-250`): the routine is
`long R(long packed)` with `dev = packed >> 16`, `what = packed & 0xFFFF`;
`protect_v` pushes nothing (`long R(void)`). On NewTOS `R(long dev, long what)`
(`x0`, `x1`). One `#ifdef __NEWTOS__` selects the signature; the body is shared.
The routine records `(count, dev, what)` into a `volatile` log, may call `old`
(the cell value read before) and returns a configured LONG. Patching and
restoring run in a `Supexec` callback; the calls under test run in user state.

Cases, expected values **read from the source** (the oracle run decides):

| Case | Action | Expected on the oracle | Expected on NewTOS |
|---|---|---|---|
| B01 | read the 32 cells | all non-zero; equality classes of 9.1 (`char_dummy` x12 across three tables, `charout_dummy` x2, slot 1 of each table equal to no other cell, the others pairwise distinct) | same classes (9.1) |
| **B02** (acceptance) | patch `bconout[5]` with `R` returning 7; `Bconout(5, 'A')` | `R` once with `(5, 0x41)`; result 7 | same |
| B03 | as B02, `R` calls `old(5,'A')` and returns its value | native raw-console output, result 1, `R` once | same (the stub reaches the native path, 9.8) |
| **B04** (acceptance, via GEMDOS) | patch `bconout[2]` with `R` that chains to `old`; `Cconws("ab")`; `Cconout('c')` | `R` sees `(2,0x61)`, `(2,0x62)`, `(2,0x63)` in this order, nothing else from `Cconws` | same (class G, 9.2) |
| B05 | as B04, `Cconout(0x0164)` | `what` = `0x0164` (unmasked, `references/emutos/bdos/console.c:263-283`) | same |
| B06 | patch `bconout[0]` with `R` returning 1 (no chain); `Fwrite(-3, "abc", 3)`; then `R` returning 0: `Fwrite(-3, "abc", 3)` | 3 calls `(0,'a')`,`(0,'b')`,`(0,'c')`, result 3; then 1 call, result 0 (`references/emutos/bdos/bdosmain.c:631-634`) | same |
| B07 | patch `bcostat[0]` returning 5: `Bcostat(0)`, `Cprnos()`; patch `bconstat[2]` returning -1: `Bconstat(2)`, `Cconis()` | 5 / 5; -1 / -1 (`references/emutos/bdos/console.c:143-153,188`; no key queued) | same |
| B08 | patch `bconstat[6]`; `Bconstat(6)` | `R` **not** called (`references/emutos/bios/bios.c:920-933`, order 2) | `R` not called |
| B09 | recursion: `R` on `bconout[5]` calls `Bconout(5, what+1)` while `what < 'A'+3`, then chains | `R` called 4 times with `what` 'A'..'D' | same (bound 8, 9.5) |
| B09b | NewTOS only: recursion 12 deep | n/a (EmuTOS has no bound) | the process ends with `Pterm(-998)` |
| B10 | `R` (on `bconout[5]`) writes a page-0 cell that user state may not write, e.g. `_fverify` (`$444`) with the value it holds; afterwards `Super(1L)` in the caller | no fault; `Super(1L)` = 0 (user state) | same (super on during `R`, restored: 9.3) |
| B11 | `R` returns `0x80000001` | `Bconout` low 32 bits `0x80000001` | same (sign-extended 64 bits; the log prints the low word) |
| **B12** | patch `bconout[5]`, `Pexec` a child (the probe itself, tail `CHILD`) that calls `Bconout(5,'B')` | `R` called from the child | **not called**: expected difference, DEVIATIONS row (section 11); the case documents it, it does not fail the run |
| B13 | patch `bconout[3]`; `Midiws(0, "x")` | `R` **not** called (`references/emutos/bios/midi.c:104-110`) | `R` not called |
| B14 (second part, VDI) | patch `bconout[2]` (chain); after `v_opnvwk`, `v_exit_cur(h)` | `R` called for the six bytes `ESC H ESC f ESC E` (`references/emutos/vdi/vdi_esc.c:83`) | `R` not called; **one** warning line for `bconout_vec` in the serial log (Q8) |

B02 and B04 are the acceptance of `TASK/BIOS22.md` ("a probe patches a `Bconout`
slot and sees its routine called", here also via `Cconws`, "the same probe on the
pinned oracle"); B01 is "the unpatched tables read as specified". B10-B11 check
the Q3 decisions, B09 Q5, B12 Q4, B14 Q8. A one-off read of the four `peek` rows
of slot 1 on the `disk` profile (the BIOS21 method,
`measurements/measurement-2026-11-20-bios21-test/RUNINFO.TXT`) settles the `disk`
row of 1.3 if the owner wants it; B01 needs no number of it.

---

## 13. What the source does not settle (options and a recommendation)

None blocks the developer; each has a default that applies unless the owner
says otherwise. The first two need the owner's eye.

* **R1. How a class G call makes a slot call in the middle of a kernel
  function.** A kernel Rust function cannot call EL0 code from inside itself.
  (A) **Resumable state machine per GEMDOS console function:** the call saves
  its progress (function, the arguments, the byte index, the last slot
  result) in the process, redirects the frame to the slot upcall, and a
  `Psigreturn` with a new `Disposition` re-enters the function at the saved
  point; unpatched cells keep the native fast path. *Costs:* `conbrk`, `conout`,
  `tabout`, `getch`, `cgets`, `device_write_with`, `device_read_with` become
  resumable; the largest piece of the ticket. (B) **Replay with a journal:**
  restart the `svc` after each slot call and replay the call with the results so
  far; cheap to write, but the native effects of the replayed part (screen
  output of earlier bytes) must be suppressed: error-prone. (C) **An EL0 shadow of
  `console.c`** in the stub page that issues real `Bconout` traps when a cell is
  patched: closest to EmuTOS, but duplicates `conbrk`/`cgets`/typeahead/column
  state in AArch64 code. **Recommendation: A.** [I: design reasoning.]
* **R2. The class K callers (AES bell, VDI VT52 writer, `v_curtext`, VDI key
  polls).** Decided (a) for BIOS22; **TASK/BIOS24 is option (b)**. Researched for
  BIOS24 in 9.2.1: the premise "no program frame" is false, every site is inside a trap of
  an EL0 program; the three VDI sites take the BIOS22 mechanism (an `async fn` over `Ctx`
  and `run`), the AES bell does **not** (its state is the AES fiber stack) and needs a
  second kind of the `G_USERDEF` stall. No ported program or local source patches a slot
  (section 4, redone for BIOS24 in `Open points` 3), so nothing in the trees depends on
  class K; (b) is fidelity work (the owner's yardstick, Q2 B), not a port need.
* **R3. Ssystem mode number and stub layout:** one mode with the stub id as
  argument (recommended: one number from 2000-2999, not 20) versus one mode per
  routine. The developer picks the number after checking `ssystem.rs` and
  `docs/api/gemdos/154-ssystem.md` (the doc text of the 2022/2023/2024 modes
  there is internally inconsistent: it says "now 2024" while `tos-api/src/gemdos/ssystem.rs:100@S_NEWTOS_USBSNAP`
  holds 2022 and 2023; this contract takes `ssystem.rs`).
* **R4. Hook key names and the warning text:** `Hook::BconstatVec`,
  `BconinVec`, `BcostatVec`, `BconoutVec` are suggestions; the `Via` kind of the
  warning is a call, not a page-0 compare. Developer.
* **R5. A cell that EmuTOS never reads (6, 7):** never read, never warned
  (recommended, 9.6) versus warned as an unreachable hook. The source says
  EmuTOS never calls them; the recommendation follows ADR-031 rule 1's own
  wording.

---

## 14. Localization (names the NewTOS functions touched)

The graph rows as of `main` at `13b18e50f` (`cargo xtask deps`, run for the
gate, 2026-11-20; the later commits touch no code):

* **`docs/analysis/deps/mapping.tsv`:** the four calls are `mapped`
  (`bconin` `:283-285`, `bconout` `:286-288`, `bconstat` `:289-291`, `bcostat`
  `:292-294`) to `tos-api/src/bios/chardev.rs` (`bconstat`, `bconin`, `bconout`,
  `bcostat`, `device`) and `tos-api/src/xbios/bconmap.rs@entry_device`.
  `chardev_init` (`:358`) is mapped to `populate_sysvars` for the `just_rts` half
  only. **No row names the tables or `protect_v`/`protect_ww`**; `protect_ww` is
  `unmapped` (layer `ext`) in the `--down` set. The fix adds the rows for
  `protect_v`/`protect_ww` (the stub plus the upcall) and for the table half of
  `chardev_init` (the loader's cell fill); no `no counterpart by design`.
* **`--up` of `bconout`:** the BDOS callers `conbrk`, `conout`, `osif`,
  `xauxout`, `xprtout`, `xrawio` are mapped to `tos-api/src/gemdos/console.rs`;
  `aes` `eralert` and the desktop chain (`bios_conout`, `bios_prnout`,
  `bios_conin`, `bios_conis` of `desk/desksupp.c`) are `unmapped` in the graph
  (the desktop is `programs/desktop`, an EL0 program that issues the trap: class
  T needs nothing there); the ticket lists them or gives each a reason.
* **NewTOS functions the change touches:**
  * `tos-api/src/bios/chardev.rs`: `bconstat`, `bconin`, `bconout`, `bcostat`,
    `device`, `bconstat_handle`, `bconout_handle`, `bcostat_handle`,
    `bconin_handle`, and the native entry the stubs reach (9.8);
  * the trap dispatcher `kernel/src/arch/aarch64/exceptions.rs` (the BIOS arm
    near `:583@dispatch`, `handle_supexec`, `handle_psigreturn`, `deliver_upcall`,
    `restart_for_kbdvec`);
  * `tos-api/src/bdos/process.rs` (`Disposition` variant, `MAX_UPCALL_NEST`);
  * `tos-api/src/bdos/process/loader.rs` (`populate_sysvars` cell fill, the stub
    area constants, `ensure_stub_page`), `tos-api/src/xbios/kbdvecs.rs` (the
    stub-writing model);
  * `tos-api/src/bdos/process/hooks.rs` (`Hook` variants and the call-site note;
    `PAGE0_HOOKS` and `check_page0` unchanged);
  * `tos-api/src/gemdos/console.rs` (class G: `conbrk`, `conout`, `tabout`,
    `getch`, `device_write_with`, `device_read_with`, `rawio`, `cconws`,
    `cauxout`, `cprnout`, `cauxin`, `constat`) and the class K sites
    `tos-api/src/aes/form.rs:671@bconout_handle`, `tos-api/src/vdi/escape.rs:685@puts`,
    `tos-api/src/vdi/input.rs:107@try_read_key_word`;
  * `tos-api/src/xbios/system.rs:93@bconout_handle` (`Midiws`): unchanged, must
    stay off the slots.
* **Retest set:** `bios-r1.tsv`, `bios-core-r1.tsv`, `xbios-chardev-r1.tsv`,
  `xbios-system-r1.tsv` (the ticket's acceptance), plus the `peek` table of
  BIOS21 (`bios-sysvars-r1.tsv`: the 32 cells are not in its 51 served rows, so
  adding them needs a new `peek` table of IGNORE or class rows, not a change of
  the frozen references).

---

## 15. Verdict

**READY.** Every decision Q1-Q8 is stated as decided with its source basis
(section 9); the caller list is complete against the EmuTOS source and the
NewTOS paths (9.2); the two amendments and the DEVIATIONS rows are drafted
(10, 11); the probe is specified (12); open point 3 of the gate (slot 1 on the
Falcon profile) is **answered by the BIOS21 read cases** (1.3, 9.6). What remains
(section 13) has a default and does not block the developer. The owner reads the
amendment wording (10) before the developer starts (Q7).

---

## Open points

STOP blocks (BIOS24, 2026-12-17):

* **STOP-block 1 (needs deeper analysis): a nested AES call from a bell routine.** While
  the AES fiber is frozen at a bell stall, a call of the routine into the AES (e.g.
  `form_alert`) re-enters `thread::call` on the shared fiber statics; no guard exists in
  code (9.2.1, K1). Which answer a nested call gets (reject with an error, end the process,
  or support it) is a design choice for the developer's analysis with the owner; EmuTOS
  has no such limit. Does not block K2-K4.
* **STOP-block 2 (not established): measuring the bell on the oracle.** K1 needs a click
  on empty space inside `form_do` on Hatari and on NewTOS; no tosdump case with mouse
  injection was read in this run (9.2.1, probe paragraph). K2-K4 are measurable
  without injection.
* **Owner decision (no ported program needs class K):** see item 3; the ticket requires the
  report to the owner before the developer starts.

Answered since the gate:

1. Gate open point 3 (slot 1 on the Falcon profile): **answered**,
   `measurements/measurement-2026-11-20-bios21-test/RUNINFO.TXT`; Hatari's Falcon
   has an SCC, slot 1 = `bconstatB`... (1.3). Gate open point 4 (the three
   computed static addresses) is answered by the same read for `tt` and
   `falcontc`.
2. Gate open point 12 (stale statements): corrected in `_state.md` and
   `01-bconstat.md`.

Inferred statements (labelled **[I]** in the text):

3. **Ported-program survey, redone for BIOS24 (2026-12-17).** Case-insensitive search for
   `bcon(out|in|stat)_vec`, `bcostat_vec`, `conout_vec` and the four addresses
   (`0x51e`/`0x53e`/`0x55e`/`0x57e`, `$51e`...) over `sdk/` (with `-R`, so the linked
   `sdk/apps/{qed,teradesk,hypview,highwire,coremark}` trees are read; the `doom`,
   `present`, `gemtest`, `chaintest`, `apitest` sources are local), `programs/`: no match.
   `tosdump/`: only the probe `bvprobe.c`, its runner and tables (the BIOS22 test itself),
   `tosdump/cases/COVERAGE-BIOS.md`. `tools/`: only the dependency-graph scripts. The
   text sources of `Applications/*` (`*.c *.h *.S *.s *.asm *.i *.cpp *.inc`, the sources
   `cflib-git`, `doomgeneric`, `ldg-*`, `mintlib-src`, `pml-2.03`, `qed`,
   `thing-neo-codeSVN-r62`, `windom-1.21.3`, `z-tools`, `Vanilla-Conquer-Atari-ST`):
   no match. **Result: no program in the trees patches a slot, so none depends on a
   patched slot reaching an AES or VDI caller [C, by search].** Not covered: binary
   programs (`.PRG`, `.APP`, `.ACC`), which NewTOS cannot run before the m68k thunk. The
   "no local source" gap: every executable `tools/make-sd-image.sh` puts on the standard
   image is produced by a recipe from a local source: the `REQUIRED` table
   (`tools/make-sd-image.sh:72@argvtest`), the `build_example` calls from `sdk/examples/`, and
   `mk-hello-ncp.py` (`tools/make-sd-image.sh:231@python3`); the lines that copy files after the
   table copy only those outputs. That is read from the script; no `.manifest` of the
   standard image is in the tree (the manifests under `measurements/` are of test images),
   so the mapping is by the script, not per manifest line [I].
4. Interrupt mask unchanged by the trap, and the nesting of the saved register
   stack (section 3): 68k hardware behaviour, not in the EmuTOS tree.
5. Self-recursion of a slot routine (section 3, 9.5): follows from the dispatch code.
6. Stub capacity (9.1): constants cited, the free range inferred.
7. The class K reading (9.2, R2) is now read at the pin (9.2.1); the NewTOS-side statements of 9.2.1 marked [I] (fiber state, stall variant, `Vdipb` re-derivation, probe determinism) are from the code, not from a run.
8. Whether the native `bconin` restart for a queued `kbdvec` byte is sound when
   the stub runs inside a slot upcall (9.8): needs deeper analysis by the
   developer before a `Bconin(2)` chain is declared supported.
9. The `disk`-profile slot 1 values are not measured (1.3).
10. Cost counts of section 8 (counted from the code, nothing timed).

Out-of-scope observations:

11. `tos-api/src/gemdos/console.rs:644@console_write_byte` (the CON write of
    `rawio` bypasses the `DEVICES` table), and `tos-api/src/bios/chardev.rs:570@bconout`
    truncates `what` to a byte for the native path: both change with this ticket's
    class G / T work (9.3).
12. The Ssystem doc inconsistency of the modes 2022-2024 (R3).
13. The `Bconmap(-2)` `MAPTAB` entries are a second call-through surface that
    XBIOS05 made non-callable (9.6); not in this ticket.
