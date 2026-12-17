# BIOS Boot-Time Initialisation — Low-Memory Sysvars, OSHEADER, Cookie-Jar

> Researcher, 2026-07-23. Triggered by
> `docs/analysis/sysvar-osheader-lowmem-gap.md` (TeraDesk crashes on a
> direct `_sysbase`/OSHEADER access) and
> `docs/analysis/bios-audit/00-PLAN.md` BB1. Track A (EmuTOS source),
> target profile Falcon030/TOS4 `make 512` (standard full build, no
> `TARGET_192`/`TARGET_256`/`MACHINE_*`, see
> `docs/analysis/aes-audit/emutos-config-profile.md`).
>
> Translated to English and section 7 replaced by a pointer in SPEC08
> (2026-12-17); sections 1-6 and 8 are otherwise as written on 2026-07-23.
>
> **Scope:** the **boot-time filling** of the low-memory system variables
> `$400`–`$5FF` (with context up to `$800`, the documented end of the
> sysvar area), of the OSHEADER structure (`_sysbase`@`$4F2`) and of the
> cookie jar (`$5A0`). This is an **init document** (who sets what,
> when, in the boot sequence) — the trap 13 dispatcher functions that read/write
> these variables at run time are documented one by one in
> `docs/api/bios/00-getmpb.md` … `0b-kbshift.md`; the address table "what a
> program can observe" lives in
> `docs/api/bios/_state.md` §1 (this document adds to it the
> **complete** `tosvars.ld` coverage + the timing).
>
> **NOT in scope:** the memory model / ST-RAM-vs-TT-RAM sizing itself
> (BB2, `docs/analysis/emutos-memory-model.md`) — this document only
> records *that* and *when* `memvalid`/`memval2`/`memval3`/
> `phystop`/`membot`/`memtop` are set, not *how* EmuTOS finds the
> ST/TT MMU bank size by bus-error probing
> (`bios/memory.S`, pure Atari hardware probing, not reproducible 1:1 on
> NewTOS/RPi4 anyway).

## EmuTOS references (primary sources of this document)

- `references/emutos/tosvars.ld` — **the** address authority for every
  low-memory variable (read completely, lines 22–135).
- `references/emutos/include/tosvars.h` — which sysvars have a real
  C `extern` access (the rest are pure linker reservations).
- `references/emutos/bios/startup.S:1-135` — assembler definition of the OSHEADER
  (`_os_header`), early boot sequence up to `jmp _biosmain`.
- `references/emutos/bios/memory.S:100-260,560-610` — `memchk`/`memconf`:
  cold vs. warm boot distinction, sysvar-area clear, setting of `memvalid`/
  `memval2`/`memval3`/`memctrl`/`phystop`.
- `references/emutos/bios/bios.c:118-580,781-878` — `vecs_init`,
  `bios_init`, `biosmain` (the full boot sequence in C).
- `references/emutos/bios/biosmem.c:51-83` — `bmem_init` (`membot`/
  `memtop`/`end_os`).
- `references/emutos/bios/blkdev.c:60-110` — `blkdev_init` (`hdv_*` vectors,
  `dskbufp`, `pun_ptr`).
- `references/emutos/util/cookie.c`, `references/emutos/bios/machine.c:665`
  (`fill_cookie_jar`) — cookie jar boot sequence (details in
  `docs/api/bios/_cookie-jar.md`).
- `references/emutos/bdos/bdosmain.c:339`, `references/emutos/bdos/proc.c:575,609`
  — `run` (target of `os_run`), GEMDOS side, not BIOS.
- `references/emutos/bios/panicasm.S:115` — the only place that actively
  **clears** `resvalid` (panic handler).

---

## 1. The boot sequence (in time order, file:line)

```
startup.S _realmain
  → memory.S: memchk/memconf   (find the RAM size; cold vs. warm boot, see §2)
  → startup.S: jmp _biosmain
bios.c biosmain()
  → bios_init()
      → vecs_init()                         (bios.c:118)   exception vectors
      → processor_init(), machine_detect(), machine_init()
      → bmem_init()                         (biosmem.c:51) membot/memtop/end_os
      → cookie_init()                       (util/cookie.c) create the $5A0 jar
      → fill_cookie_jar()                   (machine.c:665) fill the jar
      → screen_init_mode(), linea_init(), screen_init_address(), vt52_init()
      → "misc. variables" block             (bios.c:356-373) see §3 below
      → init_system_timer()
      → chardev_init()                      (chardev.c)    bcon*_vec[8] + CHARDEV_AVAILABLE
      → init_serport(), kbd_init(), midi_init(), init_acia_vecs()
      → blkdev_init()                       (blkdev.c:60)  hdv_bpb/rw/mediach/init, dskbufp, pun_ptr
      → parport_init(), clock_init()
      → exec_os = os_header.os_magic->gm_init   (bios.c:534)
      → osinit_before_xmaddalt() / altram_init() / osinit_after_xmaddalt()
          (GEMDOS init — sets among others `run = &initial_basepage;`, bdosmain.c:339)
      → swv_vec = os_header.reseth; vblsem = 1  (bios.c:552-553)
      → disk_try_dmaboot()
  → Drvmap()                                (bios.c:791)   single call (Steem compatibility)
  → bootdev = … (FIRST_BOOT dependent)       (bios.c:798-799)
  → initinfo() / kbshift(-1)                 (bios.c:809-812) welcome screen / Shift probe
  → blkdev_boot()                            (bios.c:825)
  → Dsetdrv(bootdev); init_default_environment()
  → autoexec()                               (bios.c:846)   AUTO folder
  → Pexec(...) COMMAND.PRG or exec_os        (bios.c:850-865) — here `run`
      (and with it `*os_header.os_run`) is set to the first shell/AES PD
```

Important for the gap: **every** BIOS C-level initialisation runs before
any application program (shell, AES, AUTO-folder program) starts.
A native EL0 program that reads `_sysbase`/OSHEADER/cookie jar therefore
sees — if NewTOS reproduces this level — an already completely
initialised state; there is no run-time point at which an app
runs while this init chain is still open.

---

## 2. Cold boot vs. warm boot: the sysvar area is cleared only conditionally

**Central finding, very relevant for the gap** (`bios/memory.S:117-142,
560-610`):

- `memchk` (memory.S:117) checks **before** any other sysvar initialisation
  three magic values at their fixed addresses:
  `memvalid`(`$420`)`==0x752019f3`, `memval2`(`$43a`)`==0x237698aa`,
  `memval3`(`$51a`)`==0x5555aaaa` (memory.S:125-140).
- **All three valid** (warm boot / reset with RAM already configured):
  → `memctrl`/`phystop`/(with `CONF_WITH_TTRAM`) `ramvalid`/`ramtop` are **taken over**
  from the existing sysvar values (memory.S:146-152), the
  whole rest of the sysvar area (`$400`–`$800`) stays **untouched** —
  it is **not** cleared. Programs that had set e.g.
  `resvalid`/`resvector` before the reset see these values after the reset
  unchanged (that is the whole point of the `resvalid`/`resvector`
  mechanism, see §5).
- **At least one invalid** (cold boot / first boot / RAM config
  changed): `memconf` (memory.S:201ff.) finds the RAM size by
  bus-error probing (pure Atari/ST MMU hardware, no equivalent on the RPi4), then (memory.S:566-587):
  1. `bzero($400 .. sysvars_end)` — **the complete documented
     sysvar area is set to 0** (`sysvars_start=0x400`,
     `sysvars_end` = end of the `tosvars.ld` block = `$800`,
     `emutos.ld:78`). The **crash dump area** `$380`–`$3FF`
     (`proc_lives` etc.) lies **outside** this clear — it is deliberately
     meant to survive a crash across a reset.
  2. `memctrl`(`$424`)/`phystop`(`$42e`) written from the values
     just found.
  3. `memvalid`(`$420`)=`0x752019f3`, `memval2`(`$43a`)=`0x237698aa`,
     `memval3`(`$51a`)=`0x5555aaaa` set — this validates the configuration
     **for the next (warm) boot**.
  4. With `CONF_WITH_TTRAM`: `ramtop`(`$5a4`)/`ramvalid`(`$5a8`) restored from the
     state saved *before* the clear (memory.S:598-599).

**Consequence for the spec:** the "init value" of most `$400`-`$7FF`
sysvars is **0 on cold boot**, followed by the C-side filling in
§1 (the individual values are set only in the course of `bios_init()`/`biosmain()`,
in the order above). On warm boot the init value is
**"what was there before"** — the property on which the classic
TOS "resident code across reset" mechanism rests (§5).

---

## 3. The "misc. variables" block (`bios/bios.c:356-373`) — the central sysvar collection point

A single code block in `bios_init()`, **after** `cookie_init()`/
`fill_cookie_jar()`/screen init and **before** `chardev_init()`, sets several
of the app-visible sysvars at once:

```c
dumpflg = -1;
sysbase = &os_header;                       /* $4f2 */
savptr = (LONG) trap_save_area;             /* $4a2 */
etv_timer = (ETV_TIMER_T) just_rts;         /* $400 */
etv_critic = default_etv_critic;            /* $404 */
etv_term = just_rts;                        /* $408 */
swv_vec = just_rts;                         /* $46e (overwritten later at bios.c:552) */
nvbls = ARRAY_SIZE(vbl_list);               /* $454 */
vblqueue = vbl_list;                        /* $456 */
```

This is the moment at which `_sysbase` (`$4f2`) first gets a valid
pointer to the OSHEADER structure (`bios/bios.c:358`) — **before** it
`sysbase` is `0` on cold boot (from the `bzero` in §2), on warm boot the
old value. `etv_critic` gets its **default handler** here
(`default_etv_critic`, `bios/vectors.S:823-826`) — not `NULL` — before
AES/desktop exist at all; see `docs/api/bios/04-rwabs.md`
for the complete `etv_critic` path on disk errors.

---

## 4. OSHEADER — definition, location, boot-time values

Complete field layout: `docs/api/structures/osheader.md` (validated/
corrected in this pass, see the changes there). Summary of the
**boot-time origin** of each field:

The OSHEADER structure is **static ROM/text data**, defined directly
as the first bytes of the TEXT segment in `bios/startup.S:73-114`
(label `_os_header`) — it is not "built" at run time but is
complete at compile/link time:

| Field (offset) | Value on EmuTOS (target profile `make 512`) | Source |
|---|---|---|
| `os_entry` (0x00) | `bra.s _main` | `bios/startup.S:78-79` |
| `os_version` (0x02) | `TOS_VERSION` = **`0x206`** in the EmuTOS standard profile (`include/config.h:1367-1372` — **no** `TARGET_192`/`256`/`MACHINE_*` block changes it; `make 512`/`1024`/`prg` all fall through to this default, see `docs/analysis/aes-audit/emutos-config-profile.md` part 1l/2). **For NewTOS the target value `0x0404` is NOT verified**, see the section "OPEN" below. | `bios/startup.S:80-81`, `include/config.h:1367-1372` |
| `reseth` (0x04) | `.dc.l _main` | `bios/startup.S:82-83` |
| `os_beg` (0x08) | `.dc.l _os_header` (self pointer) | `bios/startup.S:88-89` |
| `os_end` (0x0C) | `.dc.l __endvdibss` | `bios/startup.S:90-91` |
| `os_rsvl` (0x10) | `.dc.l _main` (by comment "reserved") | `bios/startup.S:92-93` |
| `os_magic` (0x14) | `.dc.l _ui_mupb` (pointer to AES' `GEM_MUPB`) | `bios/startup.S:94-95` |
| `os_date` (0x18) | `OS_DATE` (build timestamp, BCD) | `bios/startup.S:96-97` |
| `os_conf` (0x1C) | `OS_CONF_MULTILANG` or `(OS_COUNTRY<<1)+OS_PAL`, by `CONF_MULTILANG` | `bios/startup.S:98-103` |
| `os_dosdate` (0x1E) | `OS_DOSDATE` | `bios/startup.S:104-105` |
| `os_root` (0x20) | `.dc.l _root` (BDOS pool) | `bios/startup.S:106-107` |
| `os_kbshift` (0x24) | `.dc.l _shifty` | `bios/startup.S:108-109` |
| `os_run` (0x28) | `.dc.l _run` (pointer **to** the GEMDOS variable `run`) | `bios/startup.S:110-111` |
| `os_dummy` (0x2C) | `.ascii "ETOS"` = `0x45544F53` | `bios/startup.S:112-113` |

**The only "instance" link written at run time** is
`sysbase = &os_header;` (`bios/bios.c:358`, see §3) — the structure itself
never changes after the link; only the `_run` content (through the `os_run` double
indirection) and `exec_os`/`swv_vec` (separate sysvars, not part of the
OSHEADER) change at run time.

### `_run` (target of `os_run`) — GEMDOS, not BIOS

`os_run` points to the GEMDOS variable `run` (a `PD **` target), which lives
**outside** the BIOS layer:

- `bdos/bdosmain.c:339` — `run = &initial_basepage;` (GEMDOS boot init,
  runs inside `osinit_before_xmaddalt()`/`osinit_after_xmaddalt()`
  of §1).
- `bdos/proc.c:575` — `run = (PD *)p;` on every `Pexec`.
- `bdos/proc.c:609` — `run = run->p_parent;` on `Pterm`.

A program that reads `*(osheader->os_run)` therefore always sees the
**currently running** basepage — for a native EL0 program that would be
(if NewTOS reproduces this chain) its own PD, exactly as under
classic TOS.

### OPEN — `os_version`/`GEMDOS_VERSION` target value for NewTOS

The 00-PLAN.md task text of this phase gives `os_version = 0x0404`
(TOS 4.04/Falcon) as apparently fixed. That is **not** backed by the
EmuTOS source (EmuTOS' own default is `0x206`, see the table
above) and, per the existing analysis
`docs/analysis/aes-audit/emutos-config-profile.md` (part 2, "decision
… GEMDOS_VERSION"), **explicitly marked as still to be verified**:
"To be verified, NOT guessed … the exact numeric value. A real
Atari Falcon030 with TOS 4.0x reports GEMDOS 0.30 → `Sversion()` byte-swapped
`0x3000` (plausible, but check against Compendium/Profibuch or
real TOS4 before setting it)." The same uncertainty applies to the
`os_version` field value itself (`0x0404`?). **This researcher takes over
this open marking unchanged** — no new value is fixed here;
the decision needs a cross-reference against
Compendium/Profibuch or a real TOS4 machine, not a guess.

---

## 5. `resvalid`/`resvector`/`memvalid`/`memval2` — the warm-reset mechanism (TeraDesk evidence)

> Addition 2026-10-17 (RST01): `warm_reset`/`cold_reset`, key combination and
> the OSHEADER entry `os_res1`/`reseth` -> `_main` are in
> `docs/api/bios/_reset-warm-cold.md`.

The gap document lists `$420` (`memvalid`), `$43a` (`memval2`), `$426`
(`resvalid`), `$42a` (`resvector`) as read by TeraDesk at **shutdown/reset**.
Source finding, what these four actually do:

- **`memvalid`/`memval2`/`memval3`** (`$420`/`$43a`/`$51a`): pure
  RAM-configuration validity markers for `memchk` (§2) — a program
  that reads them checks whether the current RAM configuration would be reused after a
  reset (warm-boot fast path) or whether the next
  boot reconfigures (`memconf`, including the **sysvar-area clear**).
- **`resvalid`/`resvector`** (`$426`/`$42a`): the **warm-reset jump**
  mechanism. `bios/startup.S:502-519` (`resetvec:`) checks **before any
  other boot initialisation** (even before `memchk`!) whether
  `resvalid == 0x31415926`; if so, the CPU jumps to the address in
  `resvector`, **without** going through the normal boot sequence. This is
  the documented TOS convention "resident code survives a
  `Reset` opcode": a program pokes `resvector` = its own address,
  `resvalid` = `0x31415926`, then calls `Reset` (XBIOS or the
  CPU instruction directly) — and after the hardware reset lands directly in
  its own code, instead of EmuTOS booting normally.
  - **EmuTOS itself never sets `resvalid`/`resvector`** (no hit
    except the check in `startup.S` and the explicit clear in
    `bios/panicasm.S:115`, `clr.l resvalid.w` — the panic handler
    thereby prevents a hanging resident handler from causing a
    boot loop). The value returned to an app that *reads*
    `resvalid` (without having written it itself) is therefore
    **cold boot: 0** (from the bzero, §2) **or warm boot: the
    last written value** (typically 0, unless a program had
    set it before and its own reset handler did not clear it again).
  - **Relevant for TeraDesk:** a desktop replacement program that offers its
    own "restart machine" function typically pokes exactly this pair
    (`resvector`+`resvalid`) to jump straight back to its own code (or to EmuTOS itself via `swv_vec`/`os_header.
    reseth`, see `bios/bios.c:552`) after the reset — hence the access "at
    shutdown/reset" rather than at start.

**No direct relation to the current boot crash** (that hangs on
`_sysbase`/OSHEADER, §4) — this section documents the four
variables for completeness, because they are named explicitly in the gap document as
TeraDesk hits.

---

## 6. Cookie jar boot sequence (summary — details in `_cookie-jar.md`)

Order inside `bios_init()` (§1): `cookie_init()` creates the
20-slot array and publishes it through `p_cookies` (`$5a0`)
(`util/cookie.c:26-35`); **afterwards** `fill_cookie_jar()`
(`bios/machine.c:665`) fills it with the hardware-detection cookies
(`_CPU`/`_VDO`/`_FPU`/`_MCH`/`_SND`/`_FDC`/`_AKP`/…). Both run **before**
`chardev_init()`, long before any program starts. The
classic read access (`Supexec` + `*(COOKIE**)0x5a0` + linear scan
until `tag==0`) is already fully documented in `docs/api/bios/_cookie-jar.md`
(including the ADR-012 decision "kernel-owned, no `$5A0`").

**OPEN — conflict with the gap doc:** ADR-012 decided the jar is
kernel-owned without a `$5A0` address, with `Ssystem` access instead of
`Supexec`+pointer scan. The gap document (`sysvar-osheader-lowmem-gap.md`
review item 4) questions exactly this decision: "Does the direct `$5A0`
path + `Setexc(0x5A0/4,…)` still need a
low-memory visibility for ported apps?" — TeraDesk itself uses
exactly this path (`sdk/apps/teradesk/library/utility/cookie.c:28,56`, already cited in
`_cookie-jar.md`). This researcher pass **does not decide this** (it is
core scope of the BB1 audit); see the corresponding correction note in
`docs/api/bios/_cookie-jar.md`.

---

## 7. System variables `$380`–`$5B4`: see the contract table

The per-variable table that stood here (the `tosvars.ld` coverage, sections
7a-7c) is **replaced by a pointer**: the table of record is
`docs/api/bios/_sysvars-contract.md` (84 assignments of `tosvars.ld`, each with
the EmuTOS writer and reader, the NewTOS writer, the class and the reason; the
counts live there). Owner decision 2026-11-19 (TASK/SPEC08.md): a pointer, not a
corrected copy.

Why the old section was dropped rather than corrected: it was wrong in eight
places, listed in `docs/api/bios/_sysvars-contract.md` section 6 item 1
(`vbclock` and `frclock` writers and readers, `hdv_boot`, `screenpt`,
`defshiftmod`, `hz_200` writer, `vbl_list[0]`, `dumpflg` writers). Do not
rebuild a table here; edit the contract file.

---

## 8. Summary for the following BB1 auditor

1. **Two-worlds assumption refuted** (already established in the gap doc,
   confirmed here with the full boot-sequence evidence): each of the sysvars
   documented above + the OSHEADER structure exist before
   any program (native or m68k) starts — there is no
   architectural reason to create them only for the m68k emulator.
2. **`_sysbase`/OSHEADER is the blocker** — without a real, kernel-filled
   OSHEADER instance (fields exactly as §4) + a
   `sysbase` sysvar that a native EL0 program can dereference,
   every 1:1-ported TOS program that does the classic
   version check crashes (TeraDesk `sdk/apps/teradesk/main.c:56`, probably QED too).
3. **The `os_version`/`GEMDOS_VERSION` target value is open** (§4) — verify
   against Compendium/Profibuch/real TOS4 before fixing it; do not
   take over the `00-PLAN.md` value `0x0404` unchecked.
4. **The cookie jar access mechanism is an unresolved conflict**
   (ADR-012 vs. gap doc, §6) — needs a BB1 decision, not a
   researcher decision.
5. **The sysvars marked "no backing"** (in the contract table of §7, classes
   there) are low priority for the 1:1 reproduction — EmuTOS itself never
   writes/reads them; only relevant if a concrete ported app
   touches them directly (then check each one individually).
6. **The layout question from the gap doc (item 2, "where does the sysvar area lie in
   the EL0 VA") is a NewTOS architecture question**, not an EmuTOS spec
   question — EmuTOS places these addresses absolutely in physical low memory,
   which has no direct counterpart on AArch64+MMU. That is core scope
   of the BB1 audit (developer decision), not of this spec
   extraction.

## Cross-references

- `docs/analysis/sysvar-osheader-lowmem-gap.md` — trigger
- `docs/analysis/bios-audit/00-PLAN.md` — task (BB1)
- `docs/api/structures/osheader.md` — OSHEADER field layout (validated)
- `docs/api/bios/_cookie-jar.md` — cookie jar data model + access path
- `docs/api/bios/_state.md` — trap-level "what a program can
  observe" (curated subset; this document is the complete
  `tosvars.ld` coverage + the boot timing)
- `docs/api/bios/_sysvars-contract.md` — the per-variable contract table (section 7 here)
- `docs/api/bios/04-rwabs.md` — `etv_critic` run-time path on disk errors
- `docs/analysis/aes-audit/emutos-config-profile.md` — `TOS_VERSION`/
  `GEMDOS_VERSION` default values + the open NewTOS target value problem

## Open points

- Sections 1-6 and 8 are as of 2026-07-23 (BB1) and not re-read in SPEC08; they
  are a reading aid. Where they and `docs/api/bios/_sysvars-contract.md`
  disagree, the contract file wins. Not checked in this run: the
  `os_version` open point of section 4 (still open as written).
- Section 8 item 5's phrase "no backing" refers to the old `C-Backing` column
  that is gone with section 7; the class equivalent is "free" / "served with a
  zero page" in the contract table (inferred).
- Other documents cite lines or `§7c` of this file (`docs/analysis/memory-layout-and-reported-free-memory.md:348`,
  `TASK/H04.md`, `docs/api/bios/_exception-crash.md:39` "§sysvars",
  `sdk/libc/tests/sysvars-layout.c`, `tos-api/src/bdos/process/loader.rs` comments on
  `populate_sysvars`): the table they cite is now the contract file. Dated or code
  comments were not edited (out of scope: docs only).
