# SPEC05: DEVIATIONS rows with neither a dated sanction nor a live ticket

Researcher input for the owner's decision (TASK/SPEC05.md, main `3159bf354`). Docs only; `docs/DEVIATIONS.md` and
`docs/COMPATIBILITY.md` are not edited here. Reading decides nothing about equality with EmuTOS: every "NewTOS does"
below is read from source unless marked *measured* with a run cited.

Classification: **(a)** match EmuTOS, so a fix ticket; **(b)** sanction because NewTOS cannot do otherwise (hardware
or ADR, named); **(c)** unclear / an owner trade-off. Row 6 is a fourth case: **stale**, no decision needed.

Program survey method: `/usr/bin/grep` over `sdk/apps`, `sdk/overlays`, `sdk/examples`, `sdk/cflib`, `sdk/gemlib`,
`sdk/ldg`, `sdk/libc`, `sdk/windom`, `sdk/zview`, `programs/`, `tosdump/`. Manifest gap: the standard image's
executables (`tools/make-sd-image.sh:72@argvtest`: argvtest, libtest, clocktest, setjmptst, MXPROBE, mathtst, LDGTEST, ZVIEW,
CORE/COREVAL, DUMPVDI, VDIDRAW, QED, DESKTOP (TeraDesk), PRESENT, plus the `build_example` programs) each build from a
local source under `sdk/` or `tosdump/`, so the "no local source" gap is empty by construction for the programs
searched. I did not read the full build list past line 92 or the `build_example` sources one by one: a program
outside the directories above would be missed (see Open points).

## Summary

| # | Row (trigger) | Class |
|---|---|---|
| 1 | AES drawing seen through the VDI trap | (b) ADR-031 + AES-as-EL1 |
| 2 | `vex_butv/motv/timv` before a `v_opnwk` | (b) ADR-031 |
| 3 | pointer frozen during one long system call | (c) |
| 4 | `Fcreate` with a name longer than 8.3 | (a) |
| 5 | `Fclose` whose write-back fails | (c), (a) is cheap but reopens a problem HW08 closed |
| 6 | `aux_stat`/`aux_vec` | stale: equal to EmuTOS since BIOS20, fix the two texts |
| 7 | GEM trap selector width (64 vs 16 bit) | (a), but gated by the m68k thunk |
| 8 | `#K` line conflict (keyboard layout) | (c) |

---

## 1. AES drawing seen through the VDI (a hooked trap #2, the `PTSIN` copy)

- **EmuTOS.** Every AES drawing primitive builds a VDI call and issues it as a real trap: `gsx2()` loads `d1 = &vdipb`,
  `d0 = 0x73`, `trap #2` (`references/emutos/aes/gsx2.c:20-32`); `gsx_ncode` fills `contrl` and calls `gsx2`
  (`aes/gemgsxif.c:133-140`); `gsx_xbox` is `gsx_bxpts` + `gsx_xline`, which ends in `gsx_ncode` (`aes/gemgraf.c:140-181,
  271-278`). So a program that hooked trap #2 sees the AES's own VDI calls, and each one runs `GSX_ENTRY`'s local
  `PTSIN` copy. (cited)
- **NewTOS.** The AES is EL1 code. The workstation calls (`v_opnwk`, `vst_height`, `vsl_*`, `v_clswk`) call
  `crate::vdi::dispatch` directly, not through `svc #2` (`tos-api/src/aes/gsxif.rs:133@trap`). All other AES drawing
  (`objc_draw`, window chrome, `graf_*`, rubber boxes) goes to the raster backend (`tos-api/src/aes/graf.rs:66@gsx_xline`,
  `backend.draw_line(...)`), never through the VDI. (cited; `TASK/V35.md` "Offen / Nebenbefunde", second bullet, says
  the same: "fast ganz am Trap vorbei", not measured.)
- **Programs that see it.**
  - A hook on trap #2: none in the local sources. `Setexc(0x22|34)`, `vex_*` and `v_opnwk` do not occur in `sdk/apps`,
    `sdk/overlays` (except `xgdos`), `sdk/examples`, `sdk/cflib`, `sdk/gemlib`, `sdk/ldg`, `sdk/libc`, `sdk/windom`,
    `sdk/zview`, `programs/`. The one known hooker is XGDOS, `Setexc(34, xg_trap2)` (`TASK/PORT12.md` line 20, upstream XGDOS `main.c`, line 221 per the ticket; upstream not read here), an overlay under `sdk/overlays/xgdos/`, absent from `tools/make-sd-image.sh`.
    And on NewTOS a stored trap vector is never called at all (ADR-031 table row "trap and CPU vectors via `Setexc`
    (< 0x100)", `docs/MEMORY.md` ADR-031 Decision 2), so the hook sees no VDI call of any origin, AES or program.
    (cited)
  - The `PTSIN` copy: a program with a too small `CONTRL[1]` after an AES call reads AES points on EmuTOS and its own
    on NewTOS (`TASK/V35.md`, not measured). No program of the survey passes a short `CONTRL[1]`. (inferred from absence)
- **Cost of matching.** Route every AES draw through the dispatcher with a parameter block (about one `gsx_ncode` per
  AES drawing function in `object.rs`, `window.rs`, `graf.rs`, `form.rs`), plus a per-call `PTSIN` copy cost on every
  AES draw. It would still not make a trap #2 hook work (ADR-031). Large, no visible gain.
- **Classification: (b).** ADR-031 (stored vectors never called, trap #2 in AArch64 is `svc #2` into EL1) and
  ADR-026/ADR-022 (AES is kernel-side EL1 code, the desktop an EL0 program). Needs a dated sanction line in
  `docs/COMPATIBILITY.md`; the row's remaining visible effect is the `PTSIN`-copy case, of which no program is known.

## 2. `vex_butv`/`vex_motv`/`vex_timv` during an AES session, before a `v_opnwk`

- **EmuTOS.** `gsx_init` runs `gsx_setmb(far_bcha, far_mcha, &drwaddr)` (`aes/gemgsxif.c:219-231,271`), which exchanges
  `user_but`/`user_mot` for the AES handlers and keeps the old ones in `old_bcode`/`old_mcode`; `gsx_tick`
  (`:397-403`) does the same for `vex_timv`. `vdi_vex_butv/motv` return the previous vector in `CONTRL[9..10]`
  (`vdi/vdi_mouse.c:360-406`), `vdi_vex_timv` likewise (`vdi/vdi_misc.c:96-112`). A program asking therefore gets the
  AES's `far_bcha`/`far_mcha`/tick handler as `old`. A program's own `v_opnwk` runs `vdimouse_init`, resets the slots to
  `just_rts` (V53 note `TASK/V53.md` lines 20-24) and so cuts the AES off until the next session. (cited)
- **NewTOS.** The AES is not in the slots: the VDI mouse feed calls `user_but`/`user_mot` directly
  (`TASK/V53.md` "Nebenfunde", second bullet). `vex_butv/motv/timv` exchange the slot and answer the previous value,
  which during a session is the `just_rts` token (`tos-api/src/vdi/mouse.rs:1176@vex_butv`, `:1181@vex_motv`,
  `:1234@vex_timv`). More important than the returned `old`: the installed address is **stored and never executed**
  (doc comment of `vex_butv`, same file lines 1163-1175; ADR-031 table row for `vex_butv/motv/curv/timv`: "stored but
  never called"). (cited)
- **Programs that see it.** None: no `vex_butv|vex_motv|vex_timv` and no `v_opnwk` call in the sources searched (only a
  declaration in `sdk/gemlib/overlay/mt_gem.h.in`, comments in `programs/desktop/src/gsx.rs`); `tosdump/probes/wvprobe.c`
  and `tosdump/cases/COVERAGE.md` rows 118, 125, 126 (cases excluded, "installs a vector") are the only users, a test rig.
  `docs/MEMORY.md` ADR-031 Context says the survey of ported programs found only TeraDesk, Doom and two test programs
  installing hooks. (cited)
- **Cost of matching.** To return the AES vectors as `old` the kernel would have to publish addresses that mean
  something to an EL0 chain caller, and the call chain would have to run (a handler invoked from the VDI feed): that is
  the "never called" deviation ADR-031 sanctions, not a small change. `vex_motv`'s handler returns a modified position
  that the fire-and-forget upcall cannot carry (doc comment of `vex_butv`, ARCH03 stage 3a F4).
- **Classification: (b).** ADR-031 (table row for the `vex_*` hooks, user decision 2026-10-28) covers "never called";
  the `old` value and the missing `v_opnwk` cut-off are consequences of the AES being EL1 code that does not hold the
  slots. The `COMPATIBILITY.md` paragraph "OS hooks installed by programs" is the right home; it does not mention the
  returned `old` value, so one sentence is missing there.

## 3. Mouse moved during one long system call (pointer frozen)

- **EmuTOS.** The pointer moves from interrupts: the IKBD ACIA interrupt runs `mouse_int`, the cursor is redrawn from
  the VBL (`vdi/vdi_mouse.c:602,668-686`, `bios/aciavecs.S:249`), and the GEMDOS trap does not change the interrupt mask
  (`bdos/rwa.S:158-204`), as cited in `kernel/src/input_gate.rs:1@INPUT01`. I opened the three EmuTOS lines
  in this run: `vblqueue[0] = vb_draw` at `vdi_mouse.c:602`, `vb_draw` at `:668`, `_int_acia` at `aciavecs.S:249`, `_enter`
  at `rwa.S:158`. (cited)
- **NewTOS.** Kernel work runs with IRQs masked (that masking is the BDOS/AES/VDI mutual exclusion,
  `kernel/src/input_gate.rs:136@irq_pump_allowed` doc comment ("IRQs are masked")); the timer interrupt pumps USB only when it interrupted EL0 and no upcall is in
  flight (`kernel/src/input_gate.rs:136@irq_pump_allowed`). "What is deliberately **not** done: IRQs stay masked during
  kernel work, and no pump runs at safe points inside long traps (`Pexec`, the SD read loop ...)"
  (`kernel/src/input_gate.rs:77@deliberately`). The pointer therefore stands still for at most the longest single
  trap. (cited)
- **Measured size.** QEMU, zView start: longest stand-still 135 ms (one `Pexec(3)` of a codec), thumbnails 30 ms, a long
  AES/VDI call 85 ms; the Pi may be longer because a `Pexec` reads sectors from the card
  (`measurements/measurement-2026-10-08-input01/RUNINFO.TXT:33-41,108-112`). (measured)
- **Programs that see it.** Any program whose single call is long: `Pexec` of large programs (zView codecs, the
  evidence above; `sdk/zview` builds `ZVIEW.NAP` on the standard image, `tools/make-sd-image.sh:80@ZVIEW`), large `Fread`/`Fwrite`
  on the card, a long AES/VDI call. These are visible as a short freeze, not as wrong data. The difference to the pre-
  INPUT01 state (frozen for the whole non-trap computation) is closed. (cited, measurement)
- **Cost of matching.** Pumping inside a long trap means re-entering the input path while a BDOS call is half way: the
  module names `Pexec` (process half-created), the AES as caller and the AES motion handler running inline with no fork
  queue as the hazards (`kernel/src/input_gate.rs:77@deliberately`). A per-call-site pump in the SD read loop would be bounded,
  `Pexec` and AES calls are not. No cost estimate is possible without a design (a scheduler/IRQ-model change).
- **Classification: (c).** Not hardware, not an ADR; it is a consequence of the IRQ-masked cooperative kernel
  (the ADR-029 text does not mention IRQ masking; see Open points). The owner trade-off: sanction the
  at-most-one-trap stand-still (measured 30 to 135 ms in QEMU, Pi unmeasured) or open a ticket for safe-point pumping
  in the SD read loop only. Ask for a Pi number first (`docs/STATUS.md` already lists a tester scenario for the Pi).

## 4. `Fcreate` with a name longer than 8.3

- **EmuTOS.** `ixcreat` finds the path, then `builds(s, a)` formats the last component into the 11-byte FCB name
  (`references/emutos/bdos/fsopnclo.c:99-215`, `builds` at `:185`). `builds` copies at most `LEN_ZNODE` (8) characters of
  the name, skips the rest up to `.` or the path separator, then copies at most `LEN_ZEXT` (3) characters of the
  extension: the name is **truncated**, silently (`references/emutos/bdos/fsdir.c:737-790`; same function in the
  `#else` branch `:807-`). The same `builds` runs in `scan` (`:1536`), so `Fopen`, `Fsfirst` etc. of a long name
  address the truncated name too. The only refusal of a bad name in `ixcreat` is `contains_illegal_characters`
  (`fsopnclo.c:121-122`). (cited)
- **NewTOS.** `fcb_name` returns `None` when the name part exceeds 8 or the extension 3 characters
  (`tos-api/src/bdos/fs/dir.rs:148@fcb_name`); `Fcreate` maps that to `EPTHNF` (`tos-api/src/bdos/fs/file.rs:379@fcb_name`).
  Every caller of `fcb_name` is affected the same way (`dirops.rs`, `path.rs`, `file.rs`: seven call sites),
  so `Fopen`, `Fsfirst`, `Dcreate`, `Frename` also refuse where EmuTOS truncates (read; only `Fcreate` is measured).
  *Measured:* `Fcreate("C:\OUT_SCREEN.PGM") = -34 EPTHNF`
  (`measurements/measurement-2026-11-06-port12/RUNINFO.TXT:120`, side finding N1). The EmuTOS side is read, not
  measured on the oracle (the run says so). (cited; measured NewTOS side)
- **Programs that see it.** One measured case: the XGDOS upstream tests writing `OUT_SCREEN.PGM` (the run above; they
  continued, the test wrote nothing). In the other local sources I found no literal file name with a name part over 8
  or an extension over 3 characters in a create/write call; names built at run time (printf-built savegame, cache or
  temp names in Doom, zView, HighWire, TeraDesk, QED) were not enumerated. (cited for XGDOS; the rest is "not found",
  not "none")
- **Cost of matching.** One function: make `fcb_name` truncate like `builds` (8 and 3 characters, skip to `.`, ignore
  further dots), and decide the `*`/space terminators (`isnotdelim`, `fsdir.c:728`) for the create path. Tests that pin
  the refusal flip (not searched). The side effect is the EmuTOS one: two long names that share a prefix collide
  on one file.
- **Classification: (a).** No hardware or ADR reason is recorded for the refusal; `docs/COMPATIBILITY.md` has no
  "8.3"/LFN paragraph (searched `8\.3|long file|LFN`: no hit). Candidate fix ticket, with a tosdump case on the oracle
  first (the PORT12 run itself says "measure on the oracle first").

## 5. `Fclose` whose write-back fails

- **EmuTOS.** `xclose` calls `ixclose(fd, 0)` and frees the handle afterwards (`--ftab->f_use`, `sftdel`)
  (`references/emutos/bdos/fsopnclo.c:426-495`). A device write error does not return from `ixclose`: `longjmp_rwabs`
  leaves the BDOS (`bdos/fsbuf.c:80-100,165`), so the release code at `:487-492` never runs and the handle stays
  allocated. `TASK/HW08.md` line 111 calls this "ein Sprung-Nebeneffekt". (cited)
- **NewTOS.** `ixclose` writes the directory entry; if that entry is written the OFD is clean, a cache write-back
  failure is returned as the result and the handle **is** released (`tos-api/src/bdos/fs/file.rs:1287@xclose`,
  `:1329@use_`; the keep-the-handle path is only for an unwritten directory entry). The data stays dirty in the cache
  and lands with the next write-back (`docs/COMPATIBILITY.md` HW08 paragraph, lines 1249-1255). *Measured* (QEMU
  injection): after failing `Fclose`, EmuTOS `Fcreate` gives handles 7, 8, 9, 10; NewTOS reuses (`TASK/HW08.md`
  table line 68). (cited; measured)
- **Programs that see it.** Only a program that closes a file on a card that rejects a write and then keeps
  running, and only by what `Fcreate`/`Fopen` return afterwards (handle numbers; or `ENHNDL` after leaking handles).
  No program in the survey tests the handle number. (inferred from absence)
- **Cost of matching.** "Four lines" per `TASK/HW08.md` line 111 (their estimate; I did not re-derive it): keep the
  handle when `ixclose` returned an error. Consequence the HW08 author named: a card that keeps failing exhausts the
  handle table, which is the blocking-until-restart behaviour HW08 was created to remove. A second `Fclose` on the same
  handle would then retry the write-back (read from `xclose`'s structure, not run).
- **Classification: (c).** Not hardware, no ADR; either (a) with the handle-exhaustion cost, or a dated sanction citing
  HW08's reason. `docs/COMPATIBILITY.md` names the difference but carries no date or owner for it. The row says
  "user decision open", so this is a genuine owner decision, not a researcher recommendation.

## 6. `aux_stat`/`aux_vec` (`$50E`/`$512`)

- **EmuTOS.** `chardev_init` sets `aux_stat = just_rts; aux_vec = just_rts` (`references/emutos/bios/chardev.c:78-79`),
  `prt_stat`/`prt_vec`/`dump_vec` likewise (`:82-84`). (cited)
- **NewTOS.** **The row is stale.** BIOS20 writes the same stub: `write_bios20_cells` stores the `ret` stub in `$502`,
  `$50E`, `$512` ("EmuTOS `chardev_init` points them at `just_rts` (`references/emutos/bios/chardev.c:78-84`)",
  `tos-api/src/bdos/process/loader.rs:2240@write_bios20_cells`, called at `:1305@write_bios20_cells`); the loader test
  asserts `rd32(cell) == rd32(0x506)` for `$46A,$502,$50E,$512` (`loader.rs:2158@C10`); the oracle run
  `measurements/measurement-2026-11-20-bios20-test/RUNINFO.TXT:56` (C10): "$502/$50E/$512 equal $506 ... PASS" on NewTOS
  and the oracle. `docs/COMPATIBILITY.md` already says so at line 2270 ("`_aux_stat`, `_aux_vec` ... hold the `ret`
  stub") and ADR-031 Decision 1 gives no warning for them. The same file's line 1518-1520 still says "`aux_stat`/`aux_vec`
  are still 0": a contradiction inside `COMPATIBILITY.md`, and the `DEVIATIONS.md` row repeats the stale text. (cited,
  measured)
- **Programs that see it.** None; the values are equal now. (cited)
- **Classification: not a deviation any more.** No decision needed; the owner (or the lead) removes the row and fixes
  the sentence at `docs/COMPATIBILITY.md:1519-1520` and the "`prt_stat`/`prt_vec`" bullet at `docs/DEVIATIONS.md:241`.
  This is the "a fix removes its row" rule of `DEVIATIONS.md`, owed since BIOS20.

## 7. GEM trap whose `x0` has bits set above the low word

- **EmuTOS.** The selector is compared as a 16-bit word: `cmp.w #0x73,d0`, `cmp.w #0xffff,d0`
  (`references/emutos/vdi/vdi_asm.S:33-52`). (cited)
- **NewTOS.** The arm compares the full 64-bit `x0` (`kernel/src/arch/aarch64/exceptions.rs:529@regs`, `115`/`200`
  arms, `-1i64 as u64` at `:564@GEM_SEL_ADDR_QUERY`). A selector with stale upper bits (`115`, `200`, `-1`, `-2`) falls
  into the "leave `x0` unchanged" arm; for `-1` with the high half cleared (`0x0000_0000_FFFF_FFFF`) that returns a
  value that looks like an address instead of `0` (inferred from the arm structure, not run). (cited / inferred)
- **Programs that see it.** None today. Every in-tree trap site loads a full `long`/`u64` constant into `x0`:
  `kernel/src/vdi_client.rs:77@inout` (`inout("x0") 115u64`), `sdk/gemlib/overlay/_gc_aes.c:32@x0` (`register long x0 = 200`),
  `a__appl_yield.c:28@x0` (201), `_gc_vq_gdos.c:31@x0` / `_gc_vq_vgdos.c:24@x0` (`register long x0 = -2`: sign-extended to 64
  bits). `svc #2` occurs nowhere else in `kernel tos-api sdk programs tosdump` (grep). No m68k thunk exists
  (`docs/COMPATIBILITY.md:149-155`). (cited)
- **Cost of matching.** One expression: `match args.regs[0] as u16` with the three constants as `u16`
  (`115`, `200`, `0xFFFF`). Risk: `201` and other NewTOS-only selectors would then also match on their low word,
  which is correct for the EmuTOS-compatible ones and a new aliasing question for NewTOS-only ones (inferred).
- **Classification: (a), gated.** Matching EmuTOS is cheap and correct, but there is no observable case until the m68k
  thunk exists (`docs/COMPATIBILITY.md:142-155`, "nothing to fix before the m68k thunk"). Recommendation to the
  owner: open the ticket parked behind the thunk, with the sentence "the thunk must zero or sign-extend `d0`'s low
  word" as the alternative closure; not a sanction.

## 8. The `#K` line conflict of the keyboard-layout paragraph

- **EmuTOS.** No layout file and no layout line. The layout is the ROM country, overridden by the NVRAM keyboard byte
  (`references/emutos/bios/country.c:133-163`). In `EMUDESK.INF`/`NEWDESK.INF` the letter `K` is the 33 menu-shortcut
  bytes; the reader accepts it in every build (`references/emutos/desk/deskapp.c:967-974`, case `'K'`). (cited)
- **NewTOS.** Two readers of the same line with different meaning:
  `keymap::init_from_disk` (`kernel/src/keymap.rs:367@init_from_disk`) takes the **first** `#K` line's first token
  (`find_k_line`, `:386@find_k_line`); `select_builtin` accepts only `us`/`de` and ignores anything else (`:236`). The
  desktop reads `#K` as 33 hex bytes (`programs/desktop/src/inf.rs:472@shortcuts`) and *Save Desktop* writes `#K 00 00 ...`
  (`inf.rs:629@shortcuts`), writing only its own `#K` line. Consequences, all read from the code:
  (i) a desktop-saved file carries a hex token first, so `select_builtin` returns false and the layout stays US;
  (ii) a hand-written `#K de` is parsed by the desktop as shortcut bytes (garbage in the 33 slots); (iii) after any
  *Save Desktop* the hand-written line is gone. `C:\KEYBOARD.KBD` is unaffected, and `find_k_line` returns on the
  first `#K` so a second, later `#K de` line is never looked at. (cited, read; the line numbers named there for `find_k_line` and the desktop's `#K` reader/writer in `docs/COMPATIBILITY.md` have drifted, the content has not)
- **Programs that see it.** Only the desktop (EmuDESK rebuild, `programs/desktop/`) and the boot layout. No ported
  program reads `NEWDESK.INF` or `_AKP` for layout (not searched past `sdk`; inferred). The user-visible effect is the
  user's: a layout set by `#K de` does not survive saving the desktop. `tools/*.sh` and `boot/` carry no `#K` line
  (grep), so the standard image is not affected; only a hand-edited card is.
- **Cost of matching.** EmuTOS has no layout line, so "match" would mean dropping the `#K` layout route and keeping only
  `KEYBOARD.KBD` (cheap, but retracts half of the user's 2026-07-02 "beides" request, `docs/COMPATIBILITY.md:829-831`).
  The alternative keeps the feature and moves it to an unused INF letter: EmuTOS' reader uses
  `R Z T M G Y F P D I N X V O W E Q K` (`desk/deskapp.c:853-967`), so e.g. `L` or `B` would be free (EmuTOS' reader loop
  has a `switch` without `default`, `desk/deskapp.c:849-975`, so an unknown letter is skipped).
- **Classification: (c).** Not hardware or an ADR; a user-request feature that collides with an EmuTOS INF line. The
  owner picks: (1) drop the `#K` layout route; (2) rename its line to a free letter, which also needs the
  `_AKP`-unchanged note to stay; (3) sanction the collision as is (documented as "do not combine"). Fixing the
  collision is a product decision about a feature the user asked for, so it is not a researcher call.

---

## Open points

- STOP (row 3): no Pi measurement of the longest single trap; QEMU figures only.
- Inferred (rows 1-3, 5): "no program in the survey" means the directories listed at the top; runtime-built file names
  (row 4) and programs outside `sdk/`, `programs/`, `tosdump/` were not enumerated. The `build_example` programs of
  `tools/make-sd-image.sh` past line 92 were not mapped one by one.
- Inferred (row 7): the `0x0000_0000_FFFF_FFFF` outcome and the `u16` aliasing of NewTOS-only selectors are read from
  the match arms, not run.
- Inferred (row 5): that a second `Fclose` retries the write-back if the handle were kept.
- Row 8: whether NewDESK's own reader (`programs/desktop/src/inf.rs`) skips an unknown letter was not checked.
- ADR-029 (the cooperative kernel) was searched for IRQ masking with no hit; the "IRQ masking is the mutual exclusion"
  statement comes from `kernel/src/input_gate.rs:136@irq_pump_allowed` doc comment ("IRQs are masked") and `tos_api::bios::tick::publish`, not from an ADR. If it
  deserves one, row 3 could become (b).
- `docs/COMPATIBILITY.md:1519-1520` ("`aux_stat`/`aux_vec` are still 0") contradicts `:2270` and the code: row 6.
  Not edited here (acceptance forbids it).
- Out of scope: `Fopen`, `Fsfirst`, `Dcreate`, `Frename` share the row-4 refusal (`fcb_name` callers); the DEVIATIONS
  row names only `Fcreate`. A second handle on a growing file (HW08 (b)) is its own item.
