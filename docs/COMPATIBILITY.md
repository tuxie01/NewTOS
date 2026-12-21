# COMPATIBILITY — the contract NewTOS keeps, and what it is free to change

> The measuring stick for every spec, plan and implementation in NewTOS.
> Read alongside [`REQUIREMENTS.md`](REQUIREMENTS.md) (FR-1/FR-3),
> [`ARCHITECTURE.md`](ARCHITECTURE.md) (ABI Rules) and `CLAUDE.md` (Rule 1).
> When a doc or a piece of code is unsure "must this match EmuTOS exactly,
> or may we do it better?", this file decides.

## The goal, in one sentence

NewTOS is a **syscall- and variable-compatible reimplementation** of the
TOS API — **not a 1:1 port** of EmuTOS. EmuTOS is the *behaviour reference*;
the implementation is a clean, modern AArch64 design.

## Why this distinction matters

TOS and EmuTOS were written under 1980s constraints — kilobytes of RAM, a
slow 8 MHz 68000, ROM size limits. Many of their internal choices are
*workarounds for scarcity*, not part of what a program observes. On a
Raspberry Pi 4 those constraints are gone, so NewTOS can implement the same
*observable contract* with a cleaner, faster, safer design. Copying the
1980s internals would import their limitations for no benefit.

## Principle: clean first, optimise later

1. **First**: a correct, clean implementation of the compatibility contract
   (below). Verified against the EmuTOS behaviour and the documented ABI.
2. **Then** (and only then): optimisations and modern extensions, kept
   clearly separate so they never compromise the contract. See
   [Deferred optimisations](#deferred-optimisations-phase-2).

A program built for TOS must not be able to tell — through any documented
interface — that it is running on NewTOS rather than TOS.

## The compatibility contract — the invariant surface

These **must be exact**. They are what a program can observe, so they are
the contract:

| Surface | What is fixed |
|---|---|
| **Trap entry** | trap numbers / `svc` immediates (1 GEMDOS, 13 BIOS, 14 XBIOS; GEM `svc #2` with `x0` selector **115 = VDI**, **200 = AES**, parameter-block pointer in `x1`), function IDs |
| **Parameter ABI** | argument count, order, sizes, and register/stack placement per the two ABIs (m68k stack; AArch64 PCS, ID in `x8`) |
| **Return / error codes** | return values and the negative TOS error codes (`E_OK`, `EFILNF=-33`, …), bit-for-bit |
| **Data structures programs pass** | field layout + semantics of every struct crossing the boundary — DTA, FCB, BPB, MD, PD/basepage, OBJECT, TEDINFO, ICONBLK, BITBLK, AESPB, MFDB, … (offsets a program reads/writes are fixed; see [pointer width](#native-vs-m68k-struct-variants)) |
| **System variables** | the documented globals' *values and semantics* (`_hz_200`, `_bootdev`, `_v_bas_ad`, drive map, cookie jar, …) — see [System variables](#system-variables--compatible-how) |
| **Observable behaviour** | what a documented call *does*: side effects, ordering a program can detect, error conditions, defaults |

## Free implementation — what NewTOS may do differently / better

These are **not** the contract. NewTOS chooses them for cleanliness and
performance; a conforming program cannot observe them:

- Internal data structures, indexes, tables, caches.
- Algorithms (sorting, allocation strategy, FAT walking, scheduling policy).
- Memory layout, alignment, where things physically live (high-half kernel,
  per-process page tables, allocator design).
- Concurrency mechanics not exposed by the API.
- The EmuTOS-specific *scarcity workarounds* (packed bitfields to save ROM,
  re-using buffers, m68k-isms) — reimplemented straightforwardly.
- Anything behind a call whose *result* is unchanged.

> Rule of thumb: if a program can read it, time it, or depend on it through
> a documented interface, it is **contract**. Otherwise it is **free**.

### Sanctioned deviations, one by one

Not everything outside the contract is invisible. Where NewTOS deliberately
shows or does something EmuTOS does not, it is listed here — named, dated and
attributed, so that nobody later mistakes it for drift. The standing rule is
still *match EmuTOS*; an entry here means a human decided otherwise and said so.

**The boot screen reports the ST-RAM pool, not `phystop`** — user decision,
2026-09-04 (*"10Mb ist vollkommen OK"*). EmuTOS' `initinfo` prints
`stramsize = (long)phystop`, the machine's ST-RAM size
(`references/emutos/bios/initinfo.c:277`); on NewTOS that would be **14 MB**.
We print the **10 MiB pool** instead — what a program can actually be given.
Both are constants since `29a4581`; they differ by the 4 MiB the OS occupies
below `membot` and the `.dma` block above `memtop`. No program can observe
this: it is a screen line, not an interface — `Sysconf`, `Malloc(-1)` and the
memory-descriptor chain are untouched and stay EmuTOS-faithful.


**The AES's keyboard poll does not read through `v_string`** — sanctioned
2026-09-06, and it is the *remainder* of a divergence that was open here from
2026-09-04 to 2026-09-06. What was open: EmuTOS' AES reads a keystroke through
`gsx_char()`, which issues `vsin_mode(4, 2)` before every `v_string`
(`references/emutos/aes/gemgsxif.c:459-463`), and `chkkbd()` calls it from the
dispatcher's scheduler on every pass (`aes/gemdisp.c:157-177`), so on any
EmuTOS machine `vqin_mode(4)` reports **1** (SAMPLE) from the first AES tick
onward — measured twice on the reference TT
(`tosdump/reference/EMUTOS14-VDI-r2.BIN` record 16 / case 51,
`EMUTOS14-VDI-all.BIN` record 40 / case 77; devices 1, 2 and 3 read 0 in
records 6, 38, 39). NewTOS reported 0.

**That half is fixed.** `dsptch()` now calls `chkkbd()`, which performs the
same `vsin_mode(4, 2)` write into the same VDI-global state
(`tos-api/src/aes/mod.rs`, `tos-api/src/vdi/input.rs`); `v_opnwk` performs the
`vdimouse_init` reset that goes with it (`vdi/vdi_control.c:563`,
`vdi/vdi_mouse.c:575-578`). Checked against the dump itself by
`tos-api/tests/aes_reference.rs`'s
`aes_dispatch_leaves_the_string_device_in_sample_mode`.

**What stays deliberately different:** the *read*. EmuTOS' `chkkbd` pulls the
key out of the VDI with `v_string` and forks it into the mouse owner's
per-process AES key queue (`forkq(kchange, …)`, `aes/gemdisp.c:172-176`).
NewTOS' AES has no such queue — `evnt_keybd`, the form manager and the file
selector take the key straight from the IKBD ring — which is the same delivery
difference already recorded for the button side in
`tos-api/src/aes/input.rs`. Observable consequence: inside a running GEM
application the AES has *not* already consumed pending keystrokes, so a
`Bconin(2)` from that application still sees them. Closing it means giving the
AES a per-process key queue and is a scheduler change, not an input-mode one.
The mode half — the only part any measured case reaches — now matches.


**GEM trap selector −1 answers `0`, not a dispatcher address** — sanctioned
2026-09-12 with the V16 repair, and recorded here because it was previously
nowhere (audit finding F-2,
`docs/analysis/vdi-r2-improvement-traced-2026-09-12.md`). EmuTOS' `_vditrap`
treats `d0 = -1` (`cmp.w #0xffff,d0`) as *"give me the jsr-able address of the
VDI dispatcher"* and answers `move.l #_GSX_ENTRY,d0`
(`references/emutos/vdi/vdi_asm.S:40,51-52`); the extracted spec carries it
(`docs/api/vdi/_dispatcher.md`, "`d0` special values"). NewTOS has no such
entry point: the VDI is reachable **only** through `svc #2`, and the dispatcher
is EL1 kernel code that an EL0 caller can neither branch to nor read, so there
is no address that would answer the question truthfully. We return `0` — "no
jsr-able address" — which is the value a conforming caller tests for before
using the result, and the value NewTOS has always returned here
(`kernel/src/arch/aarch64/exceptions.rs`, arm `GEM_SEL_ADDR_QUERY`). It is
spelled out as its own trap arm so it cannot silently inherit the neighbouring
"leave `x0` alone" rule, which would hand back `-1` — a value that *looks* like
an address. Handing out a real kernel code address instead would be both
useless (EL0 cannot execute it) and a kernel-address leak. Covered by
`kernel/src/selftest_gemtrap.rs`.

**Not** a sanctioned deviation, and repaired in the same change: selector `-2`
(and every other unknown selector). There EmuTOS leaves `d0` untouched, and so
does NewTOS now — `vq_gdos()` reports *no* GDOS and `vq_vgdos()` returns `-2`,
as on Atari TOS.

**Latent width mismatch, no repair yet (A53, V16 follow-up):** EmuTOS compares
the selector as a **16-bit word** (`cmp.w #0x73,d0` / `cmp.w #0xffff,d0`,
`references/emutos/vdi/vdi_asm.S:33-52` — only the low-order WORD of `d0`
matters). NewTOS's arm (`kernel/src/arch/aarch64/exceptions.rs`, the
`TrapClass::Gem` `match args.regs[0]`) compares the **full 64-bit** `x0`.
Harmless today: no caller in the tree sets bits above the low word
(`grep -rn 'svc[[:space:]]*#2'` over `kernel tos-api sdk tosdump tools` turns
up none). It becomes relevant the day a real m68k binary is run through a
thunk that has to map its 32-bit `d0` into `x0` — if that mapping ever leaves
stale bits above bit 31 (e.g. a zero/sign-extension bug, or `x0` reused
across calls without being fully cleared), a selector NewTOS should recognise
(`115`, `200`, `-1`, `-2`) would instead fall through to the "leave `x0`
unchanged" arm here. No ticket — nothing to fix before the m68k thunk exists —
tracked as a comment at this entry per `TASK/A53.md` (V16 Nachtrag).


**`wind_get(WF_SCREEN)` answers FALSE when there is no menu/alert buffer;
EmuTOS answers TRUE with address 0** — sanctioned 2026-09-12 with the A54
repair, **narrowed 2026-09-20 with A57 to the buffer-less fallback**. EmuTOS'
field 17 hands out the AES' menu/alert screen-save buffer: `gsx_malloc` takes
it once when the AES goes graphic (`references/emutos/aes/gemgsxif.c:108-114`,
from `sh_tographic`, `aes/gemshlib.c:236`), `gsx_mret` reports its address in
`poutwds[0..1]` and its length in `poutwds[2..3]` (`:125-129`), and `wm_get`
returns TRUE (`aes/gemwmlib.c:1563-1565`). Measured on the reference TT
running the 1.4 ROM: address `0x01000218`, length `40960`
(`measurements/measurement-2026-09-12-aes-r4/`, cases 331, 332 and 439 of
`tosdump/cases/aes-r4-subfunctions.tsv`).

Since A57 NewTOS has that buffer (`tos-api/src/aes/gsxif.rs`: one
kernel-owned block of the BDOS pool, taken by the same `Mxalloc(…,
MX_PREFTTRAM)` from `sh_tographic`, used by the alert and the drop-down, handed
to an EL0 process read-write through its own address space) and answers
`WF_SCREEN` TRUE with the two LONGs, as EmuTOS does. What remains of this
entry is the one state in which `gsx_malloc` has nothing to report — the pool
could not supply the block at boot (`ENSMEM`). EmuTOS then leaves
`gl_tmp.fd_addr == NULL` and `gsx_mret` reports it: **TRUE, address 0**, a
pointer the program will scribble through. NewTOS answers **FALSE and writes
nothing** — `wm_get`'s own idiom for a field it cannot serve (`default: return
FALSE`, `aes/gemwmlib.c:1590-1591`), the same repair AUD-P5-014 got for
`WF_KIND`; a conforming caller tests the return code before using the
address, so FALSE is the one answer that cannot be misread as "here is a
buffer, at 0". The alert and the drop-down keep working in that state through
a per-save kernel-heap copy (the pre-A57 path), which no program can observe.
Covered by `tos-api/tests/aes_window_screen_buffer_absent.rs`; the round-1
reference case 166 compares directly again (the `SANCTIONED` list in
`tos-api/tests/aes_reference/harness.rs` is empty).


**The AES menu/alert screen buffer is one screen in device pixels, not
`MENU_BUFFER_SIZE` character cells** — sanctioned 2026-09-20 with A57
(design: `docs/analysis/a57-aes-screen-buffer-design-2026-09-20.md`). EmuTOS
sizes the buffer `gl_mlen = MENU_BUFFER_SIZE * gl_wchar * gl_hchar *
gl_nplanes / 8` with `MENU_BUFFER_SIZE = 640` cells ("somewhat arbitrary",
`aes/gemgsxif.c:44-73,98-104`) and, when a rectangle does not fit, clips the
saved **height** — "adjust height to fit buffer: this will leave droppings!"
(`:334-343`): the bottom of the box is never saved and never put back. At
NewTOS' profile (8×16 cell, 16 planes) the formula gives 163 840 bytes; the
largest `form_alert` the builder allows (three 20-character buttons,
`gemfmalt.c:173,231-239`) needs 172 800 and would overflow it. NewTOS takes
`stride16(W) * H * 2` bytes — `bb_save_words(W, H) * 4`, the whole screen:
614 400 at 640×480, 4 147 200 at 1920×1080 — from the same pool with the same
`Mxalloc`. Both users clamp their rectangle to the screen (`fm_alert`
`rc_intersect(&gl_rscreen, …)`, `gemfmalt.c:358`; the drop-down box lies on
it), so the overflow path is structurally unreachable; the guard stays as a
counted defence (`gsxif::clipped_saves`). **Observable:** the length
`wind_get(WF_SCREEN)` reports is larger than on a TOS/EmuTOS of the same
resolution (614 400 against 163 840 at 640×480/16 bit; 40 960 on the
four-plane TT). A program that takes the length as an upper bound for its own
saves (TeraDesk `sdk/apps/teradesk/resource.c:305-319`, which deletes thirteen menu entries when
its largest drop-down does not fit) gets more room, never less. Two more
things are internal and unobservable: the block is taken once at
`sh_tographic` and — unlike `gsx_mfree` in `sh_toalpha`
(`aes/gemshlib.c:258`) — never freed, so its address is stable across an alpha
interlude where EmuTOS' may move. (Until ARCH03 stage 1 the EL0 view of the
block was a per-process window VA; since stage 1 it is the block's own
address, the same for every process, as on EmuTOS.) Pop-ups and nested submenus are unchanged: a fresh ST-RAM block per
opening, as `popup_blit` does (`aes/gemmnext.c:136-215`).


**An AES handler that writes fewer than `OUT_LEN` words delivers 0 in the
unwritten words; EmuTOS delivers the uninitialised dispatcher stack there** —
sanctioned 2026-09-19 with A27, after the A15 measurement made the difference
visible. EmuTOS' `xif` builds every result in a **local, uninitialised**
`WORD int_out[O_SIZE]` (`references/emutos/aes/gemsuper.c:432`) and copies
`OUT_LEN` words of it back **unconditionally** (`:444-445`), whatever the
handler filled in. A handler that writes fewer words — `wind_get(WF_COLOR)`
writes `int_out[2..3]` and never `[1]` or `[4]` (`aes/gemwmlib.c:1569-1570`),
the slider fields and `WF_TOP` write `[1]` only (`:1542-1554`), the end of a
rectangle list writes `[3..4]` only (`:1240`), a refused field writes nothing
but the return code (`:1521-1523`, `:1591-1592`), `objc_sysvar`'s set mode
writes nothing but the return code (`aes/gemoblib.c:1355-1390`), an unknown
opcode writes `-1` and nothing else (`gemsuper.c:406-417`) — therefore hands
the caller whatever the supervisor stack held under those words: in practice
the previous AES call's answer. Measured on the reference TT: `1, 31, 63, 0, 0`
and `1, 0, 19, 0, 0` for two end-of-list `WF_NEXTXYWH` calls in one run
(`TASK/A15-STATUS-UNFINISHED.MD`, cases 127/133/204 of
`tosdump/cases/aes-r2b-rlist.tsv`; erratum in `tosdump/cases/ERRATA.md`), and
`graf_handle` with `OUT_LEN 7` answering `…, 0, 1` in `int_out[5..6]`
(case 283 of `aes-r4-subfunctions.tsv`). NewTOS zeroes the same local array
(`tos-api/src/aes/mod.rs`, `dispatch`) and copies back the same
`min(OUT_LEN, O_SIZE)` words, so the unwritten words read **0**. The full
per-opcode inventory — which handlers under-write, on which path, against
which binding — is `docs/analysis/aes-underwriting-handlers-2026-09-19.md`.

Three reasons, and they point the same way:

1. **Applications: no effect.** On real TOS the value is indeterminate; a
   program that reads an unwritten `int_out` word is already broken there and
   depends on its own call history. Conforming programs do not read them
   (QED gates `kreturn` on `event & MU_KEYBD`, `sdk/apps/qed/src/aktion.c:148`).
   And 0 is what the client binding itself *intends* for such a word: gemlib
   pre-zeroes `aes_intout[3..4]` before `wind_get` and `aes_intout[5]` before
   `graf_xhandle` "for AES that doesn't support this extension"
   (`sdk/gemlib/gemlib-0.44.0/a_wind_get.c:355-358`, `sdk/gemlib/gemlib-0.44.0/a_graf_xhandle.c:48-49`)
   — a pre-zeroing that EmuTOS' unconditional copy-back defeats and NewTOS
   honours.
2. **Measurement: real effect, and it must be read as noise.** Every
   under-writing call whose case declares more `OUT_LEN` than the handler
   writes diffs against the TT reference in exactly those words — the class
   the r4 assessment files as "S3-a, no soll"
   (`docs/analysis/aes-r4-subfunktionen-einordnung-2026-09-12.md` §4, 23
   cases). A comparison harness must state those words itself rather than
   hold them against the recorded stack, as `tos-api/tests/aes_reference/harness.rs`
   already does for `WF_OWNER`. Whoever does not know this reports a defect
   where there is none — which is why the deviation is named here.
3. **Protection boundary: an argument for 0, not merely a tolerance of it.**
   Between the handler and the application NewTOS has an EL0/EL1 boundary
   classic TOS did not have. Copying an uninitialised kernel-stack word to an
   application was harmless on a machine without protection; here it would be
   a kernel-stack leak into EL0 on every under-writing call. Zeroing the local
   array is the boundary being kept, and the same rule the dispatcher applies
   to the inputs (`int_in`/`addr_in` past `IN_LEN`/`AIN_LEN`, A19).

What is **not** changed by this: the copy-back boundary itself. Exactly
`OUT_LEN` words are written, none past it, none at all for `OUT_LEN 0` — the
caller's poison stays outside the declaration on both machines (measured on
every case of every table). Within `OUT_LEN` the caller **never** keeps its
own word, on either machine; a spec sentence claiming "unchanged" for such a
word was wrong for both and has been corrected (`window-graphics.md`, D-095
and the end-of-list note). Covered by
`tos-api/tests/aes_intout_underwrite.rs` (`wind_get(0, WF_COLOR)`,
`graf_handle` at `OUT_LEN 7`, `wind_get(0, WF_HSLIDE)` at `OUT_LEN 5`,
`objc_sysvar` set mode at `OUT_LEN 3`, with a poisoned caller array).


**`rsrc_gaddr`/`rsrc_saddr` refuse an index past the table; EmuTOS hands out
a pointer past it** — sanctioned 2026-09-20 with A50 (user decision, option
(a): match the return rule, keep the bound). EmuTOS' `get_addr`
(`references/emutos/aes/gemrslib.c:112-176`) checks the **type** only:
every defined `R_*` arm computes `rs_hdr + offset + size * index` with no
look at the header's counts (`get_sub`, `:102-106`), and `rs_gaddr` answers
`ret = (*rsaddr != (void *)-1L)` (`:720`) — TRUE for anything that is not
the `default:` arm's `-1L` (`:170-172`). `rs_saddr` stores through the same
address (`:733-738`). NewTOS resolves in a descriptor that knows each
table's count and its target/kernel-alias pair, and answers **not found**
where the computed address would leave the table. Written out, the three
cases where the two machines differ:

1. **Index at or past the table, or a table the resource does not carry**
   (`R_OBJECT` index 1000 on a 3-object resource, r4 case 626; `R_BITBLK`
   on a resource without BITBLKs). EmuTOS: `int_out[0] = 1`,
   `addr_out[0]` = a pointer past the array, and `rsrc_saddr` writes there
   and answers TRUE. NewTOS: `addr_out[0] = 0`, `int_out[0] = 0`;
   `rsrc_saddr` answers FALSE and writes nothing.
2. **Nothing loaded** — no blob the caller's `AESGLOBAL` names (the A39
   contract, `docs/api/aes/resource-fileselector.md` §1 callout item 4).
   EmuTOS re-binds to `ap_rscmem` (`rs_sglobe`, `:673-679`) and parses
   whatever header stands there — with `ap_rscmem == NULL` that is the m68k
   vector table, and every defined type still answers `1` with an address
   computed from it (r4 cases 598–614, 616–621, 626, 627: all 25 measured
   with `rs_hdr == NULL` on both machines, `int_out[0] = 1` on the TT).
   NewTOS: `0`/`0` for every defined type, FALSE from `rsrc_saddr`, no header
   parsed. The one answer that does **not** depend on the header — the
   unknown type's `-1L` — is given on both machines whether or not anything
   is loaded (cases 623–625 are word-for-word since A50).
3. **`rsrc_saddr` through a NULL slot** (`R_STRING`/`R_IMAGEDATA` on a NULL
   free-string / free-image entry). `get_addr` returns the slot's *content*
   (`:159-162`), i.e. 0; `rsrc_gaddr` reports it as found (`0 != -1`) — that
   half NewTOS matches since A50 — but `rs_saddr` then stores `rsaddr` **at
   address 0** and answers TRUE (`:735-738`). NewTOS answers FALSE and
   stores nothing.

Why the bound stays: between the AES and the application NewTOS has the
EL0/EL1 boundary classic TOS did not have. The resource lives in a pool
block of the process (since ARCH03 stage 1 at its own address, VA = PA) and
the AES reaches it through a kernel alias
(`tos-api/src/aes/resource.rs`, `Slot`); an address past the table names the
next section of the blob or, past its end, memory the blob does not own on
either side, and address 0 is mapped on neither, so `rsrc_saddr`'s store
would corrupt another table, fault at EL1, or scribble across the boundary —
and `rsrc_gaddr`'s pointer would be one the application may not be able to
dereference either. A conforming program never reaches any of the three: the
resource's own counts bound its indices, it loads before it asks, and it
re-points a free string through `R_FRSTR`, not `R_STRING`. The r4
measurement's 25 D-4 cases are all case 2 and stay a recorded difference by
this entry; they must be read as such, not as a defect.

What is **not** deviated, repaired by A50 in the same change: the return
rule. `int_out[0]` follows `ret = (addr != -1)`, so a NULL free-string /
free-image slot answers `1` with `addr_out[0] = 0` (it used to answer `0`),
and an unknown type answers `addr_out[0] = -1` at the caller's pointer width
(`0xFFFFFFFF` ILP32 — the TT's value — all ones LP64) with `0` (it used to
answer `0`/`0`; D-5 of `docs/analysis/aes-r4-subfunktionen-einordnung-2026-09-12.md`).
Covered by `tos-api/tests/aes_rsrc_gaddr_edges.rs` (unknown type with and
without a load, NULL slot, index past the table, absent table, nothing
loaded, `rsrc_saddr` on each).

**Resource-block ownership (A76, 2026-09-20).** Not a deviation, a contract
point with no prior entry: the blob `rsrc_load` returns is an ordinary
process-owned `Mxalloc` block (EmuTOS: `dos_alloc_anyram` =
`Mxalloc(_, MX_PREFTTRAM)`, `aes/gemrslib.c:775`, `util/gemdos.c:117-120`),
not a region `Mfree` must refuse — a program's direct `Mfree(ap_rscmem)`
succeeds on both machines, and only a *subsequent* `rsrc_free` then observes
the double free (`int_out[0] = 0`). NewTOS's `Kind::Rsc` refusal in
`usermem::free` (→ `EIMBA`) is accordingly a **defect**, not a sanctioned
choice; see `docs/api/gemdos/memory/49-mfree.md` § "AES resource block" and
`docs/api/aes/resource-fileselector.md` § `rsrc_free` / A39 callout item 8.


**`wind_set`'s `WF_NAME`/`WF_INFO`/`WF_NEWDESK` pointer accepts a native
`addr_in[0]` form in addition to EmuTOS's packed one; `WF_NEWDESK`'s root
index travels at a position that scales with the pointer's width, not a
fixed slot** — sanctioned 2026-09-20 with A81. EmuTOS's `wm_set` knows
exactly one convention: the tree/string pointer is packed as a raw LONG
across `int_in[2..3]` (`pinwds = &int_in[2]`, `references/emutos/aes/
gemwmlib.c:1623`), read back via `*(char **)pinwds`/`*(OBJECT **)pinwds`;
for `WF_NEWDESK` the desktop root index follows immediately at `pinwds[2]`
= `int_in[4]` (`gemwmlib.c:1685-1689`). Correct for the 68k ABI, where the
AESPB's `int_in` array holds 16-bit words and a pointer is always exactly
two of them.

NewTOS's `int_in` array holds the same 16-bit words for an LP64 caller, so
an 8-byte pointer does not fit in two words either — it needs four. Two
conventions coexist, discriminated by `control[3]` (`AIN_LEN`):

1. **Native** (`control[3] >= 1`): the pointer travels in `addr_in[0]`, the
   same slot every other AES pointer-class argument uses
   (`tos-api/src/aes/window.rs::wf_str_ptr`); `WF_NEWDESK`'s root travels in
   `int_in[2]`. This is what the native desktop sends
   (`kernel/src/desk/mod.rs::wind_set_newdesk`) and what gemlib's
   pointer-typed bindings (`wind_set_str`/`_ptr`/`_ptr_int`) are being moved
   to (overlay in `sdk/gemlib/overlay/`, a Developer task, not yet landed as
   of this note).
2. **Packed** (`control[3] == 0`): the pointer is packed at the caller's own
   width starting at `int_in[2]` — `int_in[2..3]` (2 words) for ILP32,
   `int_in[2..5]` (4 words) for LP64 (`tos-api/src/aes/mod.rs::intin_ptr`).
   `WF_NEWDESK`'s root sits in the word right after the packed pointer,
   `int_in[2 + ptr_words]` — `int_in[4]` for ILP32 (bit-exact with EmuTOS's
   `pinwds[2]`), `int_in[6]` for LP64 (`I_SIZE` is 16, in range).

Before A81, NewTOS's `set_newdesk` read the root at a fixed `int_in[4]` for
every caller width. For an LP64 caller that slot lies *inside* the packed
pointer's own bytes — bits 32..47 of the 8-byte value spanning
`int_in[2..5]` — and gemlib's `a_wind_set_ptr_int.c` writes the root exactly
there (`*(void**)(aes_intin+2) = v; aes_intin[4] = W3;`,
`sdk/gemlib/gemlib-0.44.0/a_wind_set_ptr_int.c:27-28`), so a non-zero root
silently overwrote the pointer's upper half instead of landing at its own
index. Measured: a tree at `0x0000_0001_0177_E4C0` packed with root 2
reassembles as `0x0000_0002_0177_E4C0` (`TASK/A81.md`). It went unnoticed
because every packed-form caller measured so far passes root 0 (TeraDesk,
`sdk/apps/teradesk/icon.c:2511`), and because EL0 addresses are currently
identity-mapped only in `0..4 GiB` on the stage-1 boot tables
(`kernel/src/arch/aarch64/el0.rs:16-18`), so the pointer's own upper half is
already 0 and a root of 0 leaves it unchanged either way.

Not a deviation from EmuTOS's field semantics: a packed-form caller at its
own pointer width, with the root at the position generalised above, gets
exactly the contract D-094 (`docs/api/aes/window-graphics.md`) documents for
EmuTOS — the ILP32 case is bit-identical to EmuTOS's fixed slot; the LP64
case has no EmuTOS equivalent to diverge from (68k TOS has no 8-byte
pointer). The native `addr_in[0]` convention is additive, not a replacement:
`wf_str_ptr` still accepts the packed form when `control[3] == 0`.

**Status as of this note:** this entry states the decided contract
(`TASK/A81.md`); the kernel fix (`tos-api/src/aes/window.rs::set_newdesk`
reading the width-scaled root position instead of a fixed `int_in[4]`) and
the gemlib overlay move to the native form are Developer work, open at the
time of writing — see `TASK/A81.md` for the current status.


**A `LONG` in `int_in`/`int_out`/`ptsin`/`ptsout` is 32 bits over two
WORDs, low word first — natively in place on a little-endian machine (not
`AESGLOBAL`, whose rule is under "A `LONG` inside `AESGLOBAL`"); a
pointer packed into one of those WORD arrays occupies the caller's own
pointer width (T04, 2026-09-21).** Not a deviation, a contract point with
no prior entry: one rule, not two, for every value wider than a WORD that
travels inside the AES/VDI WORD arrays. It is what EmuTOS does and what
NewTOS's readers and writers do (audit `docs/analysis/t04-lp64-intin-long-
contract-2026-09-21.md`; pinned by `tos-api/tests/aes_t04_intin_long_contract.rs`).

*The rule.* A value whose EmuTOS type at the access site is `LONG`/`ULONG`
(32 bits, `references/emutos/include/portab.h:119,123`) occupies **two** WORDs,
`int_x[n]` = bits 0..15, `int_x[n+1]` = bits 16..31, at every NewTOS caller
width. EmuTOS spells such a value in two ways. They give the same WORDs on
little-endian AArch64 but **not** on its big-endian 68k (correction
2026-12-22, TOOL79: this paragraph said they coincided there): the
explicit form `MAKE_ULONG(int_in[1], int_in[0])` — `int_in[0]` is the
**low** word (`evnt_timer`, `aes/gemsuper.c:143`, `T_LOCOUNT`/`T_HICOUNT`
in `include/aesdefs.h:190-191`, `MAKE_ULONG(hi, lo)` itself `include/portab.h:139`;
`evnt_multi`, `:150`, `:220-221`) — and
the native form `*(LONG *)poutwds` at `&int_out[1]` and `&int_out[3]`
(`wind_get(WF_SCREEN)`, `aes/gemwmlib.c:1564`, `gemgsxif.c:125-129`), which on
the 68k leaves the **high** word at `int_out[1]`. On a
little-endian machine a native 32-bit store at `&int_x[n]` leaves exactly
`[low, high]`, so the two forms are one contract: NewTOS reads
`evnt_timer`/`evnt_multi` as `int_in[n] | int_in[n+1] << 16`
(`tos-api/src/aes/event.rs`) and writes `WF_SCREEN` with one unaligned
32-bit store per LONG (`tos-api/src/aes/mod.rs::set_intout_long`, A57).
`WF_SCREEN` **stays LONG-class** — EmuTOS types it `LONG *`, the buffer's
user VA is under 4 GiB — it is not widened to a pointer for an LP64 caller
(that would move the length out of `int_out[3..4]` and break every
`mt_wind_get` reader, TeraDesk among them). The VDI has no LONG in
`intin`/`intout` today (EmuTOS neither); the rule covers `ptsin`/`ptsout`
for the NVDI extensions gemlib binds.

A value whose EmuTOS type at the access site is a **pointer** (`char **`,
`OBJECT **`: `wind_set`'s packed `WF_NAME`/`WF_INFO`/`WF_NEWDESK` form at
`int_in[2]` — `wm_set(…, &WM_IX)` with `WM_IX = int_in[2]`, `aes/gemsuper.c:346`,
`include/aesdefs.h:504`, read as `*(char **)pinwds`/`*(OBJECT **)pinwds`,
`aes/gemwmlib.c:1661,1687`; the MFDB pointers in
`CONTRL[7..]`, `gsx2.h:32-34`) occupies the caller's own pointer width —
`N_PTRINTS = sizeof(void *) / sizeof(short)` WORDs, four for LP64, two for
ILP32 and the 68k — and the declared count (`IN_LEN`, `N_INTIN`) counts
those WORDs (A81 above; `tos-api/src/aes/mod.rs::intin_ptr`/`ptr_words`,
`tos-api/src/vdi/mod.rs::contrl_ptr`). Where the opcode has no EmuTOS source
(NVDI 200-series, `x_*`/`fnts_*`/`pdlg_*` AES extensions), the type
criterion is gemlib's own accessor kind: `*_long` → LONG, `*_ptr` → pointer.

*Two consequences for the LP64 binding side.* (1) A binding's LONG accessor
**must be a 32-bit access**: gemlib's pristine `*(long *)(array + n)` is an
8-byte access on LP64 — its store spills the upper half over the two WORDs
after the LONG (past the end of an exactly sized local array in
`v_create_ctab`, `vst_track_offset`, `v_value2color`, `vst_arbpt32`, where
at `-O2` it overwrote the binding's own `control[0]` — the VDI received
opcode 0 — or the caller's frame), and its load takes the two WORDs after
the LONG as the upper half. `sdk/gemlib/overlay/gem_aesP.h`/`gem_vdiP.h`
define the accessors on a 32-bit, 2-byte-aligned, `may_alias` type
(`gem_wire_long`): one `str w`/`ldr w` at `&array[n]`, sign-extended on the
way out like a 68k `long`. (2) A native **8-byte read of a 32-bit store is
wrong**: at `&int_out[1]` after `wind_get(WF_SCREEN)` it yields
`address | length << 32`, not the address (measured, `aes_t04_intin_long_
contract.rs`). `sdk/gemlib/overlay/a_wind_get_ptr.c` reads `WF_SCREEN` as
the LONG it is; the pristine `mt_wind_get` (four WORD copies) was never
affected. cflib's `purec.c` reader of the same shape (`sdk/cflib/cflib-21/purec.c:166,171`) is
`__PUREC__`-only and not compiled into NewTOS's `cflib.a` (`purec.o` has no
symbols; cflib's `wind_get` *is* gemlib's `mt_wind_get`). Host guards:
`sdk/gemlib/tests/intin_long_words.c` (the four bindings, the `WF_SCREEN`
read, AddressSanitizer for the array bounds; pristine headers fail),
`sdk/gemlib/tests/ptr_word_count.c` (the six pointer-count overlays).

What this entry does **not** decide: the `vex_*` vector exchange in
`CONTRL[7..]`/`[9..]` (`tos-api/src/vdi/mouse.rs`, fixed 8 bytes at a fixed
index; EmuTOS two 32-bit slots, `vdi/vdi_mouse.c:372-373`) lies outside the
`intin`/`intout` arrays and has its own ticket, `TASK/T08.md`. TeraDesk's
`union { long size; struct { _WORD high, low; } words; }` around
`wind_get(0, WF_SCREEN, …, &buffer.words.high, &buffer.words.low)`
(`sdk/apps/teradesk/resource.c:233-241,307,315`) receives the correct low
32 bits under this contract; the upper 32 bits of its 8-byte `long` are the
application's own uninitialised stack, an app-side LP64 matter noted for
Pi observation in `TASK/T04-STATUS-DONE.MD`, not an overlay.


**Kernel-side AES message posts into a full queue are dropped; EmuTOS blocks
the poster** — narrowed 2026-10-22 with A116 from the A75 entry of
2026-09-20 ("`appl_write` on a full application-message queue returns 0"),
which is withdrawn: `appl_write` now blocks like EmuTOS's. `aqueue` parks a
write that does not fit (`qpb_cnt > QUEUE_SIZE - p_qindex`,
`references/emutos/aes/gemqueue.c:96-97,120-124`; `QUEUE_SIZE = 128`,
`aes/struct.h:56`) on the target's `p_qnq` until a read of that queue
services it (`:108-118`); NewTOS reproduces that for `appl_write`, including
the self-targeted case (`tos-api/src/aes/appl.rs` `appl_write`,
`tos-api/src/aes/pd.rs` `park_write`/`after_read`; contract in
`docs/api/aes/application.md` "Blocking behaviour (A75)"). What remains:

1. **The AES's own posters drop instead of blocking.** In EmuTOS every
   internal message goes through `ap_sendmsg` → `ap_rdwr(MU_SDMSG)`
   (`aes/gemctrl.c:84,125`, `aes/gemwmlib.c:904`, `aes/geminput.c:419`,
   `aes/gemmnlib.c:747`) and blocks the poster exactly as `appl_write` does —
   the Screen Manager posting `WM_TOPPED`, a window call posting `WM_REDRAW`,
   `mn_cleanup` posting `AC_CLOSE`. NewTOS's posters (`pd::post_msg`) run
   **inline** inside whatever AES call caused them — `wind_*`, the inline
   Control Manager in the application's own `evnt_multi`, `appl_exit` — and
   that call has already committed state (a window moved, a menu tracked) by
   the time it posts, so it cannot be aborted and re-executed (the S2
   restartable block needs a call that has committed nothing). A post into a
   full queue is therefore refused (`MsgQueue::enqueue` → `false`) and the
   message is lost; the posting call completes. `WM_REDRAW`/`WM_ARROWED`/
   slider posts still coalesce into a queued one first (`doq`,
   `gemqueue.c:44-72`), which keeps the common case below capacity. Reaching
   it needs an application that leaves eight messages unread while the AES
   posts to it; EmuTOS would stall the poster (often the Screen Manager, i.e.
   the whole GUI) there. Revisit when the AES's posters run in a context that
   can park (a Screen Manager process of its own, H02).
2. **A writer parked on an identity that ends is released with 1, its message
   discarded** (`pd::release` → `release_parked_writes`). NewTOS-only:
   EmuTOS's descriptors are never released — its accessories never end
   (`docs/api/aes/accessories.md` §4 point 6) and the chain's `D.g_int[0]`
   outlives every program (`aes/gempd.c:32-35`) — so a parked writer there
   always has a reader left. A NewTOS identity (a desk accessory that ends,
   A113; a chain slot that is released) takes its queue with it, and without
   this the writer would wait forever. The `1` is the value `aqueue` gives
   every serviced write (`gemqueue.c:117`); the message is discarded with the
   rest of the dead identity's queue.

`SCRENMGR` (pid 1) has no queue in NewTOS: a write to it returns 1 at once and
never blocks (EmuTOS's `ctlmgr` reads its queue on every pass,
`aes/gemctrl.c:445-448,480-483`, so a writer there also gets 1 after at most
one turn of the Screen Manager). What `ctlmgr` does with the message is not
reproduced (`tos-api/src/aes/appl.rs` `appl_write`).

**An application does not run while a drop-down menu is open** — sanctioned
2026-09-23 with A91 (found as a side observation of A73). EmuTOS's Control
Manager is a *process*: `gl_mowner = ctl_pd = iprocess("SCRENMGR", ctlmgr)`
(`references/emutos/aes/geminit.c:888`), and `ctlmgr` runs its own endless
`w_setactive(); ev_multi(…); wm_update(BEG_UPDATE); …` loop
(`aes/gemctrl.c:427-486`), so the menu track (`mn_do`'s state machine,
`aes/gemmnlib.c:530-690`) blocks `ctl_pd` and **not** the application: an
application waiting in `evnt_multi` keeps being dispatched while the drop-down
is on the screen and its `MU_TIMER` keeps firing (`tchange`,
`aes/gemflag.c:33-64`). NewTOS has no AES scheduler and no `ctl_pd` process;
the Control Manager runs **inline** in the application's own `evnt_multi` trap
(`tos-api/src/aes/event.rs` `menu_intercept` / `window::intercept` →
`tos-api/src/aes/menu.rs` `track`), so that call does not return until the
track ends — no `MU_TIMER`, no other arm. Since A73 the track also persists in
`OUTSIDE_STATE` (pointer between bar and box, `gemmnlib.c:415-443,559-585`),
which makes the stall arbitrarily long rather than momentary. Nothing about
the messages, their contents or their order changes; what an application can
observe is a timer-driven animation or clock standing still while a menu is
open. **Resolution path:** the cooperative kernel (milestone 2b,
`docs/analysis/aes-audit/00-MASTER.md`) turns the Screen Manager into a real
AES process, and the deviation ends by construction, with no separate fix.
`TASK/ACC03.md` — accessory process model, which already names A91 as a
dependency — is the ticket that reaches the decision first: an accessory is a
second `AESPD` parked in `evnt_multi` (`aes/geminit.c:654-745`), so ACC03 has
to settle whether the inline Control Manager can stay at all. Recorded in full
in `docs/api/aes/event.md` § "NewTOS deviation — the application does not run
while a drop-down is open".


**The VDI speaks EdDI: `EdDI` cookie and `vq_scrninfo`** — user decision,
2026-10-02 (E1–E9 of `docs/api/vdi/eddi-vq_scrninfo.md` §7, approved as
recommended; E3 = `0x02`). EmuTOS has no EdDI at all (spec §0: no hit for
`EdDI`/`scrninfo` in `references/emutos/`); NewTOS adds it so ported programs
can learn the 16-bit device word and fill device-format MFDBs themselves
(Doom, PORT06 "Weg 2"; zView, HighWire already ask). What differs from
EmuTOS, each observable:

1. **The jar has an `EdDI` cookie** (`0x45644449`), seeded at boot
   (`tos-api/src/cookie.rs` `seed_defaults`).
2. **Its value is a marker, not a dispatcher** (E2, option b):
   `0x00000001` — non-zero, odd. On TOS the value is the address of an m68k
   function dispatcher (opcode in `d0`, Pure C convention); that convention
   has no AArch64 mapping and the jar stores 32-bit values. The in-tree
   consumers only test the cookie's presence (zView `sdk/zview/z-tools-04805b7/zview/zvdi/vdi.c:28`,
   HighWire `sdk/apps/highwire/src/romvdi.c:70`); the probe `tosdump/core/scrninfo.c` does not call
   a zero or odd value. **A program that calls the dispatcher faults** —
   accepted until a callable trampoline exists (E2 option a, later). There is
   therefore no dispatcher opcode 0 and no reported EdDI version.
3. **VDI 102 reads `CONTRL[5]`** (EmuTOS ignores it, `vdi_main.c:77`):
   `CONTRL[5] == 1` **and** `INTIN[0] == 2` answer the 273-word
   `vq_scrninfo` table (E7). A program issuing that exact call without
   checking for the cookie got `INQ_TAB` on EmuTOS and gets the EdDI table
   on NewTOS (E8); every other 102 call is unchanged.
4. **The answer is the Falcon HiColor one**: format 2, software CLUT, 16
   planes, 32768 colours, 5/5/5 + 1 genlock bit, red bits 11..15, green
   6..10, blue 0..4, genlock 5, `[14] = 0x02`, `[5..7] = 0` (no accessible
   screen line width or address, E5). It equals word for word what the VDI
   Enhancer 1.00 (a real EdDI) reports on EmuTOS Falcon truecolor, except
   `[14]` (Enhancer: EdDI 1.00, no `[14]`, leaves 0) and the output counts
   (Enhancer leaves `CONTRL[2]/[4]` untouched; NewTOS writes 0 / 272) —
   `measurements/measurement-2026-10-02-eddi/`. The genlock bit is reported
   but programs are to leave it 0 (E9).
5. **At the 32-plane setting (`vdiplanes=32`) the answer is NewTOS's own**
   (ADR-038 point 8, TASK/V66; spec `docs/api/vdi/eddi-vq_scrninfo-32.md`).
   No real EdDI at 32 planes was available to measure and EmuTOS has none, so
   every value is NewTOS contract, not a measured equality:

   | Word | 16 planes | 32 planes |
   |---|---|---|
   | `[2]` planes | 16 | 32 (equals `vq_extnd(1)` `INTOUT[4]`) |
   | `[3]:[4]` colours | `0:0x8000` (32768) | `0x0100:0` (16 777 216) |
   | `[5..7]` line width, address | 0 | 0 (no accessible screen; a 64-bit address does not fit two words) |
   | `[8..10]` bits per gun | 5/5/5 | 8/8/8 |
   | `[11]`/`[12]`/`[13]` alpha / genlock / unused | 0 / 1 / 0 | 0 / 0 / 8 (the X byte of `0xXXRRGGBB`) |
   | `[14]` bit order | `0x02` (Falcon) | `0x01` (usual; bits counted on the native `u32`, not `0x81`) |
   | red / green / blue bits | 11..15 / 6..10 / 0..4 | 16..23 / 8..15 / 0..7 |
   | genlock / unused bits | `[80] = 5` / none | none / `[96..103] = 24..31` |

   A pixel a program builds from these tables, written into a 32-plane memory
   form and copied with `vro_cpyfm`, reads back through `v_get_pixel` equal to
   its R, G, B bits; a bit the table lists as unused is dropped on every read.
   The cookie and the call form are the same at both depths.

Implementation `tos-api/src/vdi/eddi.rs`; tests
`tos-api/tests/vdi_eddi_scrninfo.rs` (16 planes) and
`tos-api/tests/vdi_v66_scrninfo32.rs` (both depths). `v_opnbm`/`v_clsbm`/`v_open_bm`/
`v_resize_bm` are **not** provided (E1).

**A raster copy into or out of a memory form stops at the form's `fd_h`
rows; EmuTOS runs on past it** — user decision 2026-11-05 (*"ja a"*: memory-form
geometry like EmuTOS), TASK/V26. Inside the form NewTOS addresses a memory
MFDB exactly as EmuTOS: pixel `(x, y)` of a chunky form (9..16 planes) is
WORD `y × fd_wdwidth × fd_nplanes + x` (V28), group `⌊x / 16⌋` of a planar form is linear group
`y × fd_wdwidth + ⌊x / 16⌋` (`setup_info`, `references/emutos/vdi/vdi_raster.c:919-923`,
`:933-938`; `vro_cpyfm16` `:986-990`, `vrt_cpyfm16` `:1241-1250`). `fd_w` is
no limit — a block wider than the row runs on into the next row, the padding
columns are read and written. EmuTOS reads neither `fd_w` nor `fd_h` for a
copy (in `vdi_raster.c` only `vr_trnfm` reads `fd_h`, `:198,300`), so a block
that runs past the last row, or starts before WORD 0, reads and writes the
memory behind or before the form. NewTOS does not: a pixel outside
`[0, fd_h × fd_wdwidth × fd_nplanes)` WORDs (planar: `fd_h × fd_wdwidth` groups)
reads as 0 and is not written, and only the part of the form between the
block's first and last pixel is checked against the caller's rights and
touched. Reason: kernel memory safety — the VDI runs in the kernel, and
memory past the form is not the program's to give (unmapped, or another
process's). **Observable difference:** only for a block that leaves its form
— past `fd_h` rows or before the first pixel: EmuTOS changes (or reads) the
bytes there, NewTOS leaves them alone and reads 0. A block inside the form
behaves identically, including one with `fd_w > fd_wdwidth × 16`.
Spec `docs/api/vdi/raster/_raster.md` (§ "NewTOS memory-MFDB format", Row
geometry and bound; § "Memory → memory below nine planes").

**A line drawn with clipping off stops at the edges of the logical screen's
memory; EmuTOS writes on past them** — user decision A, 2026-11-05 (TASK/V18,
*"ja das passt so"*), implemented by TASK/V20. With `vs_clip(0)` EmuTOS'
`polyline` does not clip a segment (`references/emutos/vdi/vdi_line.c:1115-1116`)
and writes every pixel at `v_bas_ad + y * v_lin_wr + x * 2` without a bounds
check (`get_start_addr16`, `references/emutos/vdi/vdi_inline.h:14-17`). NewTOS
does the same inside the logical screen: a pixel past the right edge lands in
the next row, one left of `x = 0` at the end of the previous row, at the store
index `y * stride + x` (stride = the framebuffer pitch in pixels; a pitch wider
than the screen puts such pixels into the padding, as it would on EmuTOS). A
pixel whose index falls before the first or past the last pixel of the logical
screen (`height * stride` pixels from `Logbase`) is not drawn; EmuTOS writes the
memory there — the line runs on above row 0 or below the last row. Reason:
kernel memory safety; that memory is not the program's (the screen's
neighbours, another page, unmapped). **Observable difference:** only for a
line with clipping off that leaves the screen through its top or bottom edge
(or runs past the first/last pixel sideways): EmuTOS changes the bytes there,
NewTOS leaves them alone. Everything on the screen, the run-on into the
neighbouring rows included, is EmuTOS'. Code `tos-api/src/vdi/line.rs:83@index`;
spec `docs/api/vdi/output/_lines-markers.md` (§ "One segment: `abline`",
Addressing).

**Text drawn with clipping off stops at the same edges; EmuTOS writes on past
them** — user decision 2026-11-06 (TASK/V30, the rule of the entry above, same
term "in the logical screen's memory"). With `vs_clip(0)` EmuTOS' `check_clip`
and `do_clip` return 0 at once (`references/emutos/vdi/vdi_textblit.c:128-133`,
`:176-183`) and `screen_blit16` writes every pixel of a glyph cell at
`v_bas_ad + DESTX * 2 + (UWORD)(DESTY + DELY - 1) * v_lin_wr` and one `v_lin_wr`
less for each row above it (`:1033-1037`), without a bounds check; the underline
is `abline` without `clip_line` (`references/emutos/vdi/vdi_text.c:519-534`).
NewTOS does the same inside the logical screen, at every right angle and in
every writing mode: a cell pixel past the right edge lands in the next row, one
left of `x = 0` at the end of the previous row, at the store index
`y * stride + x`, and the underline runs on like any line. A pixel whose index
falls before the first or past the last pixel of the logical screen is not
drawn; EmuTOS writes the memory there. Reason: as above, kernel memory safety.
**Observable difference:** only for text with clipping off that leaves the
screen through its top or bottom edge (or runs past the first/last pixel
sideways), for example a cell above row 0: EmuTOS changes the bytes there, NewTOS
leaves them alone. Everything on the screen, the run-on into the neighbouring
rows included, is EmuTOS' (one exception, a run of more than 4095 8-pixel
characters: `docs/api/vdi/output/_text.md`, § Clipping off). Code
`tos-api/src/vdi/line.rs:114@glyph_unclipped`,
`tos-api/src/vdi/text.rs:1080@underline_lines`; spec
`docs/api/vdi/output/_text.md` (§ Clipping off); host test
`tos-api/tests/vdi_reference/cases_v30.rs`; run
`measurements/measurement-2026-11-06-v30/RUNINFO.TXT`.

**`v_get_pixel` outside the logical screen's memory answers 0; EmuTOS reads
on past it** — user decision B, 2026-11-05 (TASK/V18, *"ja das passt so"*),
implemented by TASK/V24. EmuTOS' `pixelread` has no bounds check
(`references/emutos/vdi/vdi_fill.c:671-690`) and reads the word at
`v_bas_ad + x * 2 + y * v_lin_wr` (`get_start_addr16`,
`references/emutos/vdi/vdi_inline.h:14-17`; planar `get_start_addr`,
`references/emutos/vdi/vdi_misc.c:166-177`). NewTOS does the same inside the
logical screen: a point past the right edge reads the start of the next row,
one left of `x = 0` the end of the previous row, at the store index
`y * stride + x` — the store lines with clipping off run on in (entry above),
padding pixels of a wider pitch included (measured: `tosdump/cases/vdi-v18.tsv`
cases 15/18/21, `(640,10)` → `(0,11)`, `(-1,11)` → `(639,10)`,
`(700,10)` → `(60,11)`). A point whose index falls before the first or past the
last pixel of the logical screen (`height * stride` pixels from `Logbase`)
reads 0: `INTOUT[0] = 0`, `INTOUT[1] = 0`. EmuTOS returns whatever word lies
there. Reason: kernel memory safety; that memory is not the program's.
**Observable difference:** only for `v_get_pixel` above row 0 or below the
last row (or sideways past the first/last pixel): EmuTOS answers a foreign
memory word, NewTOS 0. `v_contourfill` reads only inside its clip rectangle
cut to the screen and is not affected. Code
`tos-api/src/vdi/contour.rs:162@pixelread`,
`tos-api/src/vdi/backend.rs:421@get_device_pixel_wrapped`; spec
`docs/api/vdi/inquiry/_color-pixel-input.md` (§ "Coordinates outside the
screen"); host test `tos-api/tests/vdi_reference/cases_v24.rs`.

**`v_fillarea` with 1024 or more vertices closes the polygon cleanly; EmuTOS
overruns its vertex buffer** — user decision C, 2026-11-05 (TASK/V18,
*"ja das passt so"*), recorded by TASK/V22 (finding VDI-DRAW-006). EmuTOS'
`GSX_ENTRY` caps `CONTRL[1]` at `MAX_VERTICES` = 1024 and copies that many
vertices into `local_ptsin[2*MAX_VERTICES]`
(`references/emutos/vdi/vdi_asm.S:95-107`); `polygon` then appends the closing vertex at `ptsin[count]`
(`references/emutos/vdi/vdi_fill.c:596`). For `count` = 1024 that is one
vertex past `local_ptsin`, the start of `fill_buffer`
(`references/emutos/include/vdiext.h:47-51`), which `clc_flit` overwrites with
the scan-line crossings while it still reads the vertex as the last edge's end
— the fill and the outline (`:608`) go to whatever the crossings left there.
That is a buffer overrun, not a defined result (probe K5D, 1030 vertices
whose first 1024 form a triangle: EmuTOS fills nothing and draws the outline
to a wrong point, `measurements/measurement-2026-11-05-v18-t1/RUNINFO.TXT`).
NewTOS takes the first 1024 vertices and closes them back to vertex 0 like
any other polygon. **Observable difference:** only for `v_fillarea` with
`CONTRL[1]` >= 1024 (the filled GDP shapes have at most `MAX_ARC_CT` + 2 = 130
points, `references/emutos/vdi/vdi_defs.h:85`): EmuTOS draws an undefined
shape, NewTOS the polygon of the first 1024 vertices. Up to 1023 vertices
both draw the same, 1 and 2 vertices included. Code `tos-api/src/vdi/primitives.rs:786@v_fillarea`; spec
`docs/api/vdi/output/_fill.md` (§ "PTSIN vertex contract"); host test
`tos-api/tests/vdi_reference/cases_v22.rs`.

**A negative `CONTRL[1]` reaches the VDI handler unchanged, but NewTOS does
not copy past a buffer for it** — TASK/V23 (2026-11-06). EmuTOS' `GSX_ENTRY`
compares the caller's `CONTRL[1]` signed with `MAX_VERTICES` (`cmpi.w` /
`jle`, `references/emutos/vdi/vdi_asm.S:95-96`), so a negative count is not
capped; its copy loop (`:100-107`, `subq.l #1` then `dbra` on the low word)
then moves 65536 − |n| vertex pairs — 256 KiB for `-1` — from the caller's
`PTSIN` into `_vdishare` and on over whatever lies behind it. What that
overwrites depends on the memory layout of the ROM build; it is foreign
memory, not a reproducible result. NewTOS keeps the observable rest: the
dispatcher (`tos-api/src/vdi/mod.rs:391@dispatch_in`) leaves the negative
count as it is, the three handlers that read `PTSIN` by `CONTRL[1]` draw
nothing for it — as EmuTOS' do for a count below 1 resp. 2 (`v_pmarker`
loop `references/emutos/vdi/vdi_marker.c:124`, `polyline` and `wideline`
`references/emutos/vdi/vdi_line.c:1106,1397-1398`) — its local `PTSIN` copy
gets the first 1024 pairs, which is what EmuTOS' loop leaves in the buffer
(65536 − |n| ≥ 32768 pairs; V35, entry below), and the caller reads its
count back after the call (`vdi_asm.S:115-116`). **Observable difference:**
only for `CONTRL[1]` < 0, on any opcode (the trap copies `PTSIN` before it
dispatches): EmuTOS overwrites up to 256 KiB behind its buffer, NewTOS nothing.
Spec `docs/api/vdi/_dispatcher.md` (§ "`PTSIN` vertex clamp"); host tests
`tos-api/tests/vdi_reference/cases_v23.rs`, `tos-api/tests/vdi_reference/cases_v35.rs`.

**The local `PTSIN` copy is a buffer of its own; EmuTOS shares its memory
with the text scratch buffer and the contour-fill queue** — user decision
2026-11-06 (TASK/V35, "Alle wie empfohlen"; finding VDI-TEXT-013). EmuTOS'
`GSX_ENTRY` copies the caller's `CONTRL[1]` pairs into `lcl_ptsin` and the
handlers read `PTSIN` there, never in the caller's array
(`references/emutos/vdi/vdi_asm.S:21,79-81,93,99-108`); a handler that reads
more words than the caller announced reads what earlier VDI calls left. NewTOS
does the same with one static buffer of 2048 WORDs for every call,
workstation and process (`tos-api/src/vdi/mod.rs:403@dispatch_in`,
`lcl_ptsin_copy`). EmuTOS' buffer is the first member of the union
`VDISHARE`, whose other members are the `v_contourfill` seed queue and the
text scratch buffer (`references/emutos/include/vdiext.h:47-56`; every
workstation's `scrtchp` points there, `references/emutos/vdi/vdi_text.c:578,1360`,
and the effect blits write it, `references/emutos/vdi/vdi_textblit.c:396-682`);
after a contour fill or text with effects the buffer holds their data. NewTOS keeps those in their own memory
(`tos-api/src/vdi/contour.rs:137@QUEUE`), like decision C (V22) an internal
memory arrangement. **Observable difference:** only for a call whose
`CONTRL[1]` is smaller than what its handler reads (gemlib always passes the
full count): after a contour fill or effect text EmuTOS' handler reads queue
or scratch words, NewTOS' the pairs of the last call that copied any.
Not part of this entry, open in TASK/V35: EmuTOS' handlers also write into
the copy (`arb_corner`, arc and rounded-box points, arrows, …; probe TPH),
NewTOS' do not. Spec `docs/api/vdi/_dispatcher.md` (§ "Local `PTSIN` copy");
host test `tos-api/tests/vdi_reference/cases_v35.rs`.

**Key auto-repeat runs in the polled input pump, not in the timer
interrupt** — user decision 2026-10-02 (variant (b) of
`TASK/PORT06-KEYS-DIAGNOSIS.MD`), landed as KEYS01 2026-10-03. EmuTOS
generates the repeat in the BIOS: `do_key_repeat` runs on every 4th timer-C
interrupt (`references/emutos/bios/ikbd.c:451-536`, `bios/vectors.S:521`) and
re-pushes the last key until its break (`bios/ikbd.c:815-817`). NewTOS keeps
those semantics — delay and rate from `Kbrate`'s `kb_initial`/`kb_repeat`,
`conterm` bit 1, only the last-pressed key repeats, Home/Insert breaks stop it,
re-conversion when the shift state changes — but runs the step in the input
pump right after each USB poll (`kernel/src/ikbd.rs` `poll_repeat`,
`kernel/src/key_repeat.rs`), crediting the 50 Hz steps `_hz_200` crossed since
the previous poll. **Reason:** the Pi's USB-HID boot keyboard reports changes
only, and its break reaches the decoder only when somebody polls; an
interrupt-driven repeat would go on queueing words while nobody polls and
deliver ghost keys after the release. **Observable difference:** one poll
emits **at most one** repeat (burst guard) — a program that pumps input less
often than every `kb_repeat` ticks sees the repeat rate drop to its poll rate,
and a long gap without any poll leaves no backlog, where EmuTOS would have
queued one word per `kb_repeat` ticks. Every key reader pumps (AES waits,
blocking reads, `Bconstat` on an empty queue), so in practice the cadence is
EmuTOS'. Spec: `docs/api/xbios/_state.md` §"Key-repeat handler",
`docs/api/xbios/23-kbrate.md` §"Pi / BCM2711 binding"; host tests in
`kernel/src/key_repeat.rs` (run via `tools/xtask`) and
`tos-api/tests/xbios_kbrate_repeat_source.rs`.

**The boot keyboard layout comes from `C:\KEYBOARD.KBD` or a `#K` line in
`C:\NEWDESK.INF` — a NewTOS extension** — user request 2026-07-02 (*"beides"*,
both mechanisms), `23ba4c38`; recorded here 2026-10-26, moved from the STATUS
log. EmuTOS picks the layout from its ROM's default country, overridden by the
NVRAM keyboard byte (`detect_akp`, `references/emutos/bios/country.c:133-163`,
the low byte of `_AKP` selects the table, `:95-106`); it has no layout file
(`KEYTBL.TBL` is listed as not supported, `bios/ikbd.c:20-23`). NewTOS has no
NVRAM. At boot, after the card is mounted, `keymap::init_from_disk`
(`kernel/src/keymap.rs:329-349`, called from `kernel/src/lib.rs:400`) loads
`C:\KEYBOARD.KBD` if it is a valid native layout file (magic `KBD1`, three
128-byte tables `norm`/`shft`/`caps` plus three AltGr pair groups, `load_kbd`,
`:381-441`; built from any EmuTOS `keyb_*.h` by `tools/mkkbd.py`); otherwise a
`#K us` or `#K de` line in `C:\NEWDESK.INF` picks one of the two built-in
tables, which are EmuTOS' `bios/keyb_us.h`/`keyb_de.h` verbatim; otherwise US.
Translation itself follows EmuTOS' `struct keytbl` and `ascii_cnv`, and XBIOS
`Keytbl` works as on EmuTOS. XBIOS `Bioskeys` restores this boot selection —
the NewTOS power-up table in the place of EmuTOS' `get_keytbl()`, which is
likewise fixed at boot (XBIOS02, `docs/api/xbios/18-bioskeys.md`).
**Observable differences:** (1) the two files above are read; (2) `_AKP`
stays `0` (US) whichever layout is active
(`tos-api/src/cookie.rs:225`), where on EmuTOS its low byte names the active
keyboard. **Open conflict, reported 2026-10-26, not sanctioned:** EmuDESK's own
`NEWDESK.INF` already has a `#K` line — the 33 menu-shortcut bytes
(`references/emutos/desk/deskapp.c:967-974`) — and NewTOS' desktop reads and
writes it the same way since DESK05 (`09c940b2`;
`programs/desktop/src/inf.rs:472-476`, `:625-633`). `find_k_line`
(`keymap.rs:351-377`) takes the first `#K` line's first token: a desktop-saved
file yields a hex byte there and no layout, the desktop parses a hand-written
`#K de` as shortcut bytes, and *Save Desktop* writes only its own `#K` line.
`C:\KEYBOARD.KBD` is not affected.

**The IKBD vector table is per process, and a `kbdvec` hook ends with its
process** — user decision 2026-10-04 (D1/D8 of `docs/api/xbios/22-kbdvbase.md`),
landed as KEYS02. EmuTOS has **one** global `kbdvecs` table in BIOS BSS
(`references/emutos/bios/aciavecs.S:126-141`); `Kbdvbase` returns its address
(`bios/xbios.c:716-719`), and nothing in the BDOS touches it at process exit
(`bdos/proc.c:110-140,601-618`) — a hook a program forgot to restore stays
installed and the next key jumps into freed memory (spec A8). NewTOS keeps the
table in each process's own **private read-write page** (`0x7F000`, since
MEM12; `Kbdvbase()` returns `0x7F010`, measured:
`measurements/measurement-2026-10-28-xbios-chardev-audit/runs/PROBE-NEWTOS-raspi4b/XCPROBE.LOG`
V01; `tos-api/src/bdos/process/mmu.rs:259@PRIV_PAGE_VA`) and returns that
process's EL0 VA. **Reason:** a
hook is code of its process (the same rule as `vex_wheelv`); the table goes
away with the process, so a dangling hook cannot exist, and `free_slot` drops
any bytes still queued for it. (Since ARCH03 stage 1 every other user address
is shared by all processes; the table stays per process until after stage 3,
plan decision E4.)
**Observable differences:** (1) a hook left installed at `Pterm` simply stops
being called — strictly safer than EmuTOS; (2) a `Pexec` child starts with the
default table, a parent's hook does not see the child's keys (EmuTOS: global,
it would); (3) a TSR that installs a hook for later programs (`Ptermres`) cannot
work; (4) the hook is not called from an interrupt but as an EL0 upcall at the
running process's next return from a syscall, one byte per upcall in arrival
order; blocking key waits (`evnt_*`, `Cconin`/`Cnecin`/`Crawcin`/`Bconin(2)`)
and, on qemu-virt, the AUX wait (`Bconin(1)`/`Cauxin`, XBIOS18) give way and are
re-executed after the hook ran. Spec:
`docs/api/xbios/22-kbdvbase.md` Teil B/C; tests
`tos-api/tests/xbios_kbdvecs.rs`; measurement
`measurements/measurement-2026-10-04-keys02/`.

**One shared user address space, page 0 per process**
(ARCH03 stage 1, 2026-10-05; plan `docs/analysis/arch03-implementation-plan.md`,
decisions E1/E3 as recommended; E9 since 2026-10-05 EmuTOS' largest free
block, see below). Like EmuTOS — and FreeMiNT with memory
protection off — every user address means the same in every process: it is
its own physical address (both pools, published kernel structures, the
screen), `Malloc` returns `m_start`, `Pexec(PE_LOAD)` returns a real PD
pointer, `p_parent`/`p_env` are readable by anybody, and — with memory
protection off — no process is protected from another (stage 3b below). **Observable differences:**
(1) page 0 `[0, 0x1000)` is per process — the system variables, the OSHEADER
and its `os_run` cell (`0x5B8`, holding the process's own PD — a desk
accessory's holds EmuTOS's `run`, TASK/PROC03 B5 below), the cookie-jar
mirror and the two `Keytbl` areas (`Keytbl`'s struct and the default struct
`Bioskeys` returns, TASK/XBIOS19) — so a pointer *into page 0* means something
different in another process (on EmuTOS the area is global but
supervisor-only); page 0 is EL0 read-only outside the super state (next
paragraph); (2) `p_tbase` is `p_lowtpa + 0x1000`,
not `+ 0x100` (a position-independent image keeps its link-time page
offsets), and the TPA starts on a page: without memory protection the
less-than-a-page slack in front of the largest free block stays in the pool.
**The TPA is EmuTOS' largest free block** (ARCH03 E9, lead decision
2026-10-05, replacing the fixed 4 MiB of stages 1–3c): `alloc_tpa`
(`bdos/proc.c:460-502`) with its pool choice and bits 31-28 tie-break,
`p_hitpa = p + max`; the SDK start-up code shrinks it like mintlib's
`_crtinit` and the accessory loader like EmuTOS `pgmld`
(`util/gemdos.c:29-47`), so `Malloc(-1)` right after start reports the rest of
the pool, as on TOS.

**Page 0 is read-only outside the super state; `Super`/`Supexec` switch it**
(TASK/MEM12, user decisions 2026-10-26/27; spec `docs/api/_super-state.md`).
On the Atari, `$0..$7FF` is reachable in supervisor mode only; a program
writes a system variable after `Super()` or from a `Supexec` callback, and a
user-mode access is a bus error. NewTOS maps that onto the page tables: a
process has a **super state**, off at load, which `Super(0L)`/`Supexec` turn
on (`tos-api/src/bdos/process/superstate.rs:66@super_call`,
`kernel/src/arch/aarch64/exceptions.rs:1877@handle_super`,
`:1857@handle_supexec`). In super state page 0 is EL0 read-write, in user
state EL0 read-only, never executable
(`tos-api/src/bdos/process/mmu.rs:769@set_page0_writable`, with the TLB
maintenance ARM ARM `RGPPYH` requires); a write in user state ends the
program with "Bus Error" and the report line "page-0 system-variable memory"
(`kernel/src/arch/aarch64/exceptions.rs:1471@kill_crashed_program`). The
super state grants **nothing else**: the code still runs at EL0, memory
protection is unchanged. The EL0 stubs (upcall trampoline, `G_USERDEF`
callout, `kbdvec` stubs, OSHEADER reset entry) moved to one shared stub page
at `0x7E000`, EL0 execute-only; what a program may write — the `Kbdvbase`
table, the `G_USERDEF` `PARMBLK` — to its private read-write page at
`0x7F000` (`tos-api/src/bdos/process/mmu.rs:256@STUB_PAGE_VA`). The `kbdvec`
hook runs in super state, as EmuTOS calls it from the IKBD interrupt in
supervisor mode. The kernel reads page 0 only as documented input:
`conterm` (bits 0–3) and the `memvalid` magics of the reset entry.
**Observable differences:** (1) a user-mode **read** of page 0 does not fault
(on the Atari it does) — native programs read `_hz_200`, `_sysbase` and
`_p_cookies` directly; (2) `Super(stack)` does not switch the stack, an
explicit `stack` is ignored, and `Super(0L)` returns the caller's stack
pointer as its token (S4/S5); (3) a `Supexec` callback may make system calls;
(4) a desk accessory's `kbdvec` hook is never called — keys go to the
innermost started program's table (`tos-api/src/xbios/kbdvecs.rs:372@hook_owner`;
EmuTOS's one table is global), and the kernel logs a warning when an
accessory installs one; (5) a program built before MEM12 with the SDK's former
EL0 `Super`/`Supexec` macros keeps its reads, but its page-0 writes fault
until it is rebuilt. Tests `tos-api/tests/mem12_super_state.rs`,
`tos-api/tests/xbios_kbdvecs.rs`; oracle cases `tosdump/cases/super-r1.tsv`.

**`p_parent` and the environment as on EmuTOS, through two stand-in PDs**
(TASK/PPARENT, user decision 2026-10-06 "Way A"). EmuTOS's `run` while the
BIOS runs the AUTO folder is `initial_basepage`, while the AES initialises the
AES PD, and from then on the **accdesk PD** (the process `gem_main` makes with
the AES PD as parent, `aes/geminit.c:894`, `aes/gemshlib.c:570-581`) between
programs — the AES PD is *not* the parent of the desktop or of `#Z`/desktop
programs (`bdos/bdosmain.c:337-342`, `bios/bios.c:685-695,855-866`,
`aes/gemshlib.c:600-611,645`; **corrected 2026-10-18, TASK/PROC03**: this
paragraph named the AES PD). NewTOS runs the AES and the desktop in the kernel,
so `initial_basepage` and the AES PD exist as read-only stand-ins in a
published kernel page with EmuTOS's field contents, and so (since TASK/PROC03
stage 1, 2026-10-18) do the accdesk PD (one per AES session) and the EmuCON PD
(one per console start; `docs/api/gemdos/process/_parent-and-environment.md`
§2.3-2.4, §4.4). An AUTO program's
`p_parent` is the `initial_basepage` stand-in, a desktop / `#Z` / `shel_write`
program's the accdesk stand-in (whose parent is the AES PD), a program started
from EmuCON the EmuCON stand-in, an accessory's 0 (never `proc_go`ed,
`bdos/proc.c:370,541`);
every process gets an environment (`alloc_env`, `bdos/proc.c:413-432`; the
AES's is `default_env` `"PATH=\0X:\\\0"`, `bios/bios.c:626-636`), and
`shel_envrn` searches the AES-PD stand-in's. **Observable differences:** the
stand-ins are read-only to programs, never the running process (a program's
`*os_run` names itself; only a desk accessory reads a stand-in there — the
accdesk PD between programs, TASK/PROC03 B5 below), the AES, accdesk and EmuCON PDs have
`p_hitpa = p_lowtpa + 0x100` and `p_tbase = 0` (no TPA, no code in the user
address space; decisions D-1/D-2 in
`docs/api/gemdos/process/_run-ownership-curdir.md` §6.4). `Pterm` returns
through `p_parent` (`bdos/proc.c:609`); a value changed to something that is
not an ancestor on the launch chain returns to the recorded parent instead of
EmuTOS's crash (D-5).
Spec: `docs/api/gemdos/process/_parent-and-environment.md`.

**`PRGFLAGS` travel in an ELF note** (ARCH03 stage 2a, plan E8b, user
decision 2026-10-05). A NewTOS program is an ELF file, not a `0x601A` PRG, so
there is no `h01_flags` header word; the flags are a note `"NewTOS"`/type 1/one
`u32` under a `PT_NOTE` header, written by the SDK crt0 (default
`PF_STANDARD`) and changed with `cargo xtask prgflags` instead of
`PRGFLAGS.PRG`. What EmuTOS does with the flags is kept: they become `p_flags`,
`PF_TTRAMLOAD` chooses the pool of TPA and environment with `alloc_tpa`'s
ST/TT tie-break by the bits 31-28 quantum (`bdos/proc.c:283-313,413-502`), and
`PF_FASTLOAD` limits the clear to the image (`bdos/kpgmld.c:212-221`; since
E9). **Observable difference:** the format — a tool that patches the PRG
header finds no such header. Spec: `docs/api/gemdos/process/4b-pexec.md`
(NewTOS notes); tests `tos-api/tests/loader_prgflags.rs`,
`tos-api/tests/arch03_e9_tpa.rs`.

**Only an owner frees; a block can have several owners; resident memory stays
on the allocated list** (ARCH03 stage 2c/2d, plan E15 and §3.4/§3.8 as
recommended, FreeMiNT's model). EmuTOS frees a block for whoever names it
(`bdos/umem.c:135-159`), knows one owner per block (`m_own`) and drops a
TSR's MDs from both lists (`reserve_blocks`, `bdos/proc.c:75-89`). NewTOS keeps
`m_own` as the first owner and adds FreeMiNT's links (`sys/memory.c:512-660`):
a `Pexec` 4/6 child becomes an owner of its basepage and environment
(`sys/k_exec.c:518-520`), a mode-4 child shares its caller's memory space
(`FORK_SHAREVM`, plan E6); `Mfree` drops the caller's ownership and frees with
the last owner; `Mfree`/`Mshrink` by a non-owner and `Pexec` 4/6 of a PD the
caller does not own answer `EIMBA` (FreeMiNT's `EFAULT`, the same −40);
`Ptermres` hands every link to a TSR holder, so resident memory stays
allocated and owned. **Observable differences:** (1) freeing or shrinking
another process's block — or a TSR's — fails with `EIMBA` (EmuTOS: succeeds;
for a TSR's block EmuTOS answers `EIMBA` too); (2) a block shared with a
running child goes back to the pool only after both let go; (3) a TSR's
blocks stay on NewTOS's internal allocated list, owned by a sentinel
(EmuTOS: on no list). This is not visible through `Getmpb`: on both systems
it returns `mp_mal = NULL` and a single free MD (probe G02/G03,
`measurements/measurement-2026-10-28-bios-core-audit/RUNINFO.TXT`), so no
list can be walked. Specs: `docs/api/gemdos/memory/
49-mfree.md`, `4a-mshrink.md`, `docs/api/gemdos/process/4b-pexec.md`,
`31-ptermres.md`; tests `tos-api/tests/arch03_region_owners.rs`,
`arch03_pexec_567_ptermres.rs`.

**Memory protection per process (FreeMiNT `PROT_P/G/S/PR/I`); page grain**
(ARCH03 stage 3b, plan §3.2–§3.4, decisions E5/E10/E16 as recommended).
EmuTOS has no memory protection; FreeMiNT's model is adopted
(`sys/arch/mprot030.c`, ADR-023): every pool block has a protection mode
(`Mxalloc` nibble with FreeMiNT's +1 encoding, else the program's `PRGFLAGS`;
the kernel's own blocks `PROT_S`), and each process reaches a block with
owner rights or non-owner rights. Default on; the boot argument
`memprot=off` gives exactly stage 3a (FreeMiNT `MEM_PROT=NO`),
`memprot=strict` FreeMiNT's `MPF_STRICT`. **Observable differences:**
(1) a program touching another process's `PROT_P`/`PROT_S` memory, writing
another's `PROT_PR` memory, or touching memory after `Mfree` ends with the
crash report (+ a `Memory violation:` line) — EmuTOS lets it; (2) a
`Pexec` 0/6 child keeps access to what its parent's space owned at its start
(not strict), a `Pexec` 4 child shares its caller's space, resident
(`Ptermres`) private memory becomes `PROT_G` — FreeMiNT's rules; (3) the
pools hand out whole 4-KiB pages: lengths are rounded up to a page and
every block starts on a page (FreeMiNT `QUANTUM`, `sys/mint/mem.h:152`), so
`Malloc(-1)`, `Getmpb` and `Mshrink`'s effective size show page multiples
(16 bytes with `memprot=off`). Specs: `docs/api/gemdos/memory/44-mxalloc.md`
(rights per process), `48-malloc.md`, `49-mfree.md`, `4a-mshrink.md`,
`docs/api/bios/_exception-crash.md` (memory protection); tests
`tos-api/tests/arch03_3b_memprot.rs`, probe `sdk/examples/mprot3b.c`.
Stage 3c: `memprot=strict` concerns `Pexec` 0/6 children only — a `Pexec` 4
child shares its caller's space in every mode (E6); a `G_USERDEF` routine of
another process runs in the current one with the owner's rights for the
callout (E10 (a), EmuTOS behaviour, `aes/gemoblib.c:411-426`, in every mode);
a process that cannot get a private page table keeps non-owner rights there
and is reported once on the serial line (`[memprot] page-table arena
exhausted …`).

**`Mxalloc` `F_KEEP` (`0x4000`)** (ARCH03 stage 3c). EmuTOS clears the bit
(`bdos/umem.c:241`); NewTOS honours it as FreeMiNT does
(`sys/dosmem.c:131-135,161-165,365-398`, `sys/proc_help.c:242-258`): the
block survives its last owner's termination, passes to the system and can
then be freed by any process. In every protection mode. Spec
`docs/api/gemdos/memory/44-mxalloc.md`, `49-mfree.md`; tests
`tos-api/tests/arch03_3c_keep.rs`.

**No fixed memory-descriptor limit; a per-process limit instead** — user
decision, 2026-10-13 (MEM05; analysis `docs/analysis/mem05-md-pool-2026-10-13.md`,
design `docs/analysis/mem05-design-2026-10-13.md`, follow-up decision B in
`TASK/MEM05.md`; `docs/MEMORY.md` ADR-025). EmuTOS draws its memory
descriptors from a fixed OS pool of 118 blocks, at most 354 MDs for the whole
system, shared with directory and file structures (`bdos/osmem.c:36-39,
62-64,104-109`); Atari TOS 1.0 allowed 20 `Malloc` blocks per process and
1.04 replaced that by the shared pool (`doc/tos14fix.txt:822-833`). NewTOS
has **no fixed MD count**: the MD supply grows page by page on demand from
kernel memory, and a **per-process** limit — default 8192 allocated blocks,
boot argument `mdlimit=<n>`, `0` = off — takes its place. The MD pages and
the kernel's per-block tables (protection records, the block snapshot of the
protection sync, `F_KEEP` flags) share one budget of 512 pages (2 MiB of
kernel memory); that budget is the remaining system-wide bound — roughly
13 000–17 000 live blocks in total with memory protection on, 30 000–60 000
with `memprot=off`. When a process reaches its limit, or the budget is
reached, `Malloc`/`Mxalloc` return 0, `Mshrink` returns `ERROR`, `Maddalt`
and `Pexec` return `ENSMEM`, exactly as EmuTOS does on exhaustion of its
pool; `Malloc(-1)` still reports the largest free block, as on EmuTOS. The
kernel, memory left resident by `Ptermres` and `F_KEEP` blocks the system
inherited are not limited per process (they count against the budget).
**Observable differences:** (1) a program can hold far more blocks than any
TOS (thousands, not 20 or ~350); (2) the number of blocks `Mxalloc(1, …)`
can take until it fails is no longer a system constant: it is the process's
remaining allowance, or what the budget or free memory allows; (3) with
memory protection on, each allocation and free costs time proportional to
the number of live blocks in the system (the protection sync rebuilds its
block snapshot; known limit, ticket MEM10). The MD structure, the
`mp_mfl`/`mp_mal` chains and `Getmpb` are unchanged. (4) The SDK half
(MEM05 part B): mintlib programs built with the NewTOS SDK ask the OS for heap
in hunks that keep doubling up to 16 MiB instead of stopping at 32 KiB
(`sdk/libc/overlay/mintlib/malloc.c`, `docs/sdk/07-mintlib-limits.md` §10),
so a large heap needs tens of blocks, not thousands; a program calling
`_mallocChunkSize()` is unaffected.

**No DND tree, no OS memory pool** — user decision, 2026-10-29 (TOOL17
group C, `docs/MEMORY.md` ADR-033). EmuTOS caches directory nodes per drive
(`references/emutos/bdos/fsdir.c`) and draws them, file structures and MDs
from its fixed OS pool (`references/emutos/bdos/osmem.c:92-100`). NewTOS names
a directory by its path and keeps the current directory as a path string per
drive and process (`tos-api/src/bdos/fs/curdir.rs`); BDOS-internal blocks
are ordinary kernel allocations. **Observable differences:** OS-pool
exhaustion and the folder limit that follows from it ("too many folders"
after deep trees) do not occur; behaviour that depends on a directory node's
identity rather than its path may differ and is measured case by case
before it is accepted (e.g. TASK/FS24).

**`Dsetpath` after a media change may take the change where EmuTOS does
not, and vice versa** — user decision, 2026-10-30 (TASK/FS24, under
`docs/MEMORY.md` ADR-033). EmuTOS checks a `Dsetpath` path in its DND tree
without a disk access when the folder is cached, so a pending media change on
a fixed disk stays pending (`Mediach` 2) and a cached folder is accepted even
if it is gone from the new medium (`references/emutos/bdos/fsdir.c:1407-1487`).
NewTOS has no DND tree and reads each path step, so it takes the change and
logs the drive in again. Measured with `tosdump/cases/gemdos-mc-fs24.tsv`
(`measurements/measurement-2026-10-29-fs24/RUNINFO.TXT`): case 76 (S04) and
V3 (case 149: the folder survived buffer traffic in EmuTOS's DND tree) differ;
a peek into NewTOS's sector cache (option B) would have made V2 (case 117,
folder never logged) newly differ and left V3 different, so no folder cache is
built. No known program depends on it. After the re-login NewTOS' `Dgetpath`
always returns the path `Dsetpath` set (TASK/FS28); EmuTOS may return the root
depending on which current-directory slot is free when `ckdrv` repairs the
byte (`references/emutos/bdos/fsdrive.c:121-130`, `fsdir.c:1129-1179`) —
derived from the source, not measured; parked (user decision 2026-10-30).

**Dragging several desktop icons processes all of them** — user decision,
2026-10-17 (DESK48, option b). EmuTOS' `fun_file2any` calls
`desk_clear(DESKWH)` inside the `win_isel` loop of
`fun_desk2desk`/`fun_desk2win` (`references/emutos/desk/deskfun.c:1187`), so
after the first icon nothing is selected any more and only the **first** of
several dragged desktop icons is copied/moved. NewTOS keeps processing every
selected icon and deselects once after the loop
(`programs/desktop/src/dir.rs`). Desktop-internal behaviour, no interface: no
program can observe it.

**`Cconrs` from a redirected stdin stops at `max` read unsigned** — user
decision, 2026-10-18 (TASK/PROC04 point 1, "Anwenderentscheidungen zu Punkt 1").
With stdin forced to a file, EmuTOS' `osif` answers `Cconrs` itself and reads
the limit as `max = *pb2++` — a plain, signed `char` into an `int` — then loops
`while (max--)` (`references/emutos/bdos/bdosmain.c:535-553`, `:537-539`). A
`max` of 128..255 is negative there, so only a CR or the end of the file stops
the loop, and the bytes run past the caller's record. NewTOS reads `max` as
the unsigned byte 0..255 and stops after that many bytes
(`tos-api/src/gemdos/console.rs`, `redirect_to_file`, the `0x0A` arm). For
`max` <= 127 both are identical; above that NewTOS never writes beyond the
record. Spec `docs/api/gemdos/_dispatcher.md` §5,
`docs/api/gemdos/console/0a-cconrs.md`; test
`tos-api/tests/proc04_console_redirect.rs` `a_cconrs_max_is_unsigned`.

**A file deleted while open no longer reaches the card through its
handles** — user decision, 2026-10-18 (TASK/PROC04 point 5, "Anwenderentscheidung
Punkt 5", variant b). `Fdelete`, `Fcreate` over an existing file and `Ddelete`
run EmuTOS' `ixdel` (`references/emutos/bdos/fsopnclo.c:652-699`) unchanged in
everything a program can ask for: a file open in **another** process is refused
with `EACCDN` (`:667-668`, without rolling back closes already done, `:660-669`);
a file open by the **caller** is `ixclose`d (`:665-666`, `:511-581`), deleted,
and the call returns `E_OK`, while the caller's handle and every `Fdup`/`Fforce`
alias stay valid and a later `Fclose` returns `EINTRN` and frees the entry
(`:552-566`, `:484-496`). EmuTOS then keeps working on the OFD's remembered
clusters: `Fread`/`Fwrite` go to a chain the FAT lists as free (another file may
own it by then), and a dirty OFD's `Fclose` rewrites the directory slot,
whatever entry holds it by then (`:530-549`). NewTOS marks every OFD on the
deleted entry and lets nothing done through it touch the card
(`tos-api/src/bdos/fs/file.rs`, `ixdel`, `Ofd::deleted`). **Observable
differences**, all only on a handle whose file was deleted while open:
(1) `Fread` returns 0 (EmuTOS: the bytes of the freed clusters) and does not
move the position; (2) `Fwrite` of one or more bytes returns `EACCDN` (EmuTOS:
the byte count, written into the freed clusters); zero bytes still return 0;
(3) `Fseek` returns the target position or `ERANGE` from the OFD alone, exactly
as `ixlseek` bounds it (`references/emutos/bdos/fsio.c:360-361`) — EmuTOS may
answer `EINTRN` instead, because it walks the freed chain (a freed entry reads 0
and the walk ends on the media word); (4) `Fdatime` reads and sets the time and
date the entry had at the delete, kept with the OFD — as EmuTOS' `o_td`
(`references/emutos/bdos/fsdir.c:684-707`) — but a set is never written to the
card; (5) `Fclose` returns `EINTRN` like EmuTOS but writes no directory entry
and flushes no buffers. Redirected character I/O over such a handle follows (1)
and (2). Unchanged: `Fdelete`/`Fcreate`/`Ddelete` results, `eof` (Cconis on a
redirected stdin) from the OFD's position and length. One addition on the delete
itself: an OFD the owner check does not see (a handle shared through
`Fforce`/`Fdup` after its first close) has its pending length/start cluster
written back before the chain is freed, so no cluster is left allocated. Spec
`docs/api/gemdos/file/41-fdelete.md` edge case 3 and "PROC04 point 5"; tests
`tos-api/tests/proc04_fdelete_open.rs`.

**A file moved to another directory while open stays reachable through its
handles** — TASK/FS18, 2026-10-19, from the user-approved FS18 assignment ("a
cross-directory move keeps any open OFD consistent with where the entry now
is"), confirmed by the user 2026-10-19 (same line as `Fdelete` variant (b):
visible behaviour as EmuTOS, without the data loss). `Frename` itself is EmuTOS' `xrename`
(`references/emutos/bdos/fsdir.c:895-1101`): in the **same** directory it only
overwrites the name in place (`:1076-1083`), so an open file's OFD still names
the live entry and nothing differs. **Across** directories EmuTOS makes a new
entry (`ixcreat`, `:1014`), erases the old one (`:1021-1027`) and leaves every
OFD open on the file pointing at the erased slot (`o_dirfil`/`o_dirbyt`): the
`ixclose` of a handle written after the move stores its start cluster and length
in the erased slot (`references/emutos/bdos/fsopnclo.c:530-549`), while the
moved entry keeps the length (and, for a file that was empty, the start
cluster 0) it had at the move — the data written afterwards is lost and its
clusters leak. NewTOS points such OFDs at the new entry
(`tos-api/src/bdos/fs/file.rs`, `move_ofds`). **Observable difference**, only
for a file moved across directories while open and then written, or its
`Fdatime` set, through such a handle: the moved entry gets the length, start
cluster and time/date the handle leaves (EmuTOS: those of the move, the rest
lost). `Frename`'s results, and everything for a closed file or a
same-directory rename, are unchanged. Spec
`docs/api/gemdos/file/56-frename.md` edge case 9 and "NewTOS implementation
notes"; tests `tos-api/tests/fs18_frename.rs`
(`cross_dir_rename_of_open_file_follows_the_entry`).

**A sector whose write-back fails stays in the cache, dirty** — TASK/HW03,
2026-09-27 (`f3a468fb`), from the ticket's acceptance rule *"Kein Sektor darf
bei fehlgeschlagenem Rueckschreiben aus dem Cache verschwinden"*
(`TASK/HW03.md`, "Abnahme"); recorded here 2026-10-26, moved from the STATUS
log. EmuTOS' `flush` sets `b_bufdrv = -1` before the write ("invalidate in case
of error", `references/emutos/bdos/fsbuf.c:93`), and when the failed write
`longjmp`s back into `osif`, the error branch invalidates every buffer of the
drive (`mark_bcbs_invalid(errdrv)`, `bdos/bdosmain.c:490`). The buffer cannot
travel with the jump, so the only up-to-date copy of the sector is dropped — a
consequence of the jump, not an integrity choice. NewTOS does not jump:
`write_back` keeps the slot's data, `valid` and `dirty` flags on failure, and
eviction does not hand such a slot out (`tos-api/src/bdos/fs/cache.rs:225-243`).
The error still reaches the caller as on EmuTOS (`Fwrite` → `EWRITF`, `Fread` →
`EREADF`, `Rwabs` → the driver's code). Until HW08 automatic retries were bounded:
`WRITEBACK_ATTEMPTS = 3` per slot, a policy value, not a specification one
(EmuTOS retries once, `RWABS_RETRIES = 1`, `bios/blkdev.h:34`); after that the
slot stayed dirty and every later `flush`
reported the stored error without touching the device, until the sector was
written again. **Observable difference**, only after a device write error: a
later `cache::flush()` (the file and directory calls that write, e.g.
`tos-api/src/bdos/fs/file.rs`, `dirops.rs`) can still land the sector, where
EmuTOS would read the old one back from the card, and the clean buffers of that
drive survive. Tests `tos-api/tests/gemdos_fs_device_error.rs`;
run `measurements/measurement-2026-09-27-hw03/`. The attempt limit is gone since
HW08, next entry.

**A kept sector is really tried again by every later write-back, with no
limit** — user decision, 2026-11-06 (TASK/HW08, "Entscheidungen fuer den Fix" = decisions for the fix,
way B), against HW03's limit of three attempts. With the limit one sector given
up on made every later `flush` report its old code, and so every `Fcreate` fail
until a restart, card good again or not
(`measurements/measurement-2026-11-06-hw08/RUNINFO.TXT`, case `b3`). EmuTOS has
no such state: the buffers go (previous entry), and the next call starts clean.
NewTOS now does not stick either, and keeps the data. **Observable difference**,
only after a device write error:

* FAT sector refused while saving a file, then the card is good again: EmuTOS
  `Fclose` -10 and the file 0 bytes on the card, its data gone. NewTOS `Fclose`
  -10, the same code, and the next write-back lands the FAT: the file is
  complete, `fsck` clean (cases `a2`, `a5`, `b3`,
  `measurements/measurement-2026-11-06-hw08-fix/RUNINFO.TXT`). EmuTOS `Fclose`
  leaves the handle taken (`Fcreate` then gives 7, 8, 9, 10); NewTOS frees it,
  because the file is closed and what is missing is in the cache.
  (`docs/api/gemdos/file/3e-fclose.md`.)
* While the card stays bad, every access that has to write back costs the
  driver's wait for each dirty sector (a timeout: `WRITE_BUSY_MS` plus
  recovery). EmuTOS pays it once and forgets.
* A restart while a sector is dirty loses it without a word, as any dirty sector
  on any TOS.

Tests `tos-api/tests/hw08_writeback.rs`.

**A write that times out does not re-initialise the card and does not report a
media change** — TASK/HW08, open until the Pi run decides, no user decision yet.
EmuTOS' SD driver, on a timeout: forget the card, initialise it again, return
`E_CHNG` (`references/emutos/bios/sd.c:192-201`, `:171-179`); `osif` then frees the
drive's handles and buffers, logs it in again and restarts the call
(`bdos/bdosmain.c:456-487`). Read, not measured: Hatari has no SD; case `c1` of
`measurements/measurement-2026-11-06-hw08/RUNINFO.TXT` shows only the BDOS half.
NewTOS on a timeout: the SD-HC recovery, `CMD13` to see what the card does,
`CMD12` only for a running transfer, both software resets, and `EDRVNR` (-2) to
the caller (`kernel/src/host_env.rs`, `block_error_code`). The handles and the
dirty buffers survive, which a restart under `E_CHNG` would lose. Sufficient in
QEMU (`measurements/measurement-2026-11-06-hw08-fix/RUNINFO.TXT`, cases `t1`, `u2`
to `u6`, `w1`, `p1` to `p4`), and on EMMC2 the two resets brought the controller
back in the one case photographed
(`measurements/measurement-2026-11-06-hw08-pi/RUNINFO.TXT`: `dat_inhibit` timeout,
then the next `CMD24` answered). Whether a real card needs more is the Pi run's
to say, `measurements/measurement-2026-11-06-hw08-fix/PI-RUN.TXT`.

**A media change restarts a call at most three times** — user decision,
2026-10-29 (TASK/FS22, work item 3: *"Wiederholungsgrenze: EmuTOS startet
unbegrenzt neu. NewTOS begrenzt (z. B. 3), danach `E_CHNG` … (laut statt
Haenger)"*). EmuTOS' `osif` logs a drive in again after a media change and
restarts the call with `goto restrt` (`references/emutos/bdos/bdosmain.c:
455-486`) — every time, with no count: a call that meets a change on every run
never returns. NewTOS runs the same re-login and restart
(`tos-api/src/gemdos/mod.rs:214@restartable`, used by the GEMDOS dispatcher
and by the kernel's own file-system paths, `docs/api/gemdos/_state.md` §4a),
but restarts one call at most `RESTART_LIMIT` = 3 times
(`tos-api/src/gemdos/mod.rs:183@RESTART_LIMIT`, a policy value); a run that
still meets a change after that gets
the re-login and then `E_CHNG` (-14), the code EmuTOS returns when the
re-login's `Getbpb` fails (`:471-476`). **Observable difference**, only where
EmuTOS hangs: a single change needs one restart (the re-login's `Getbpb`
disarms `forcechange`, and no BDOS path issues an `Rwabs` that could arm it
again), so the bound is reached only when the medium changes again during
every restarted run, or a driver keeps answering "changed" after `Getbpb`.
There EmuTOS loops for ever; NewTOS reports the change. Test
`tos-api/tests/fs22_media_change_kernel_paths.rs`
(`the_restart_gives_up_with_e_chng_after_restart_limit_restarts`); run
`measurements/measurement-2026-10-29-fs22/RUNINFO.TXT`.

**A desk accessory's GEMDOS calls act on the accessory; only `*os_run` and
the `p_parent` of its children follow `run`** — user decision, 2026-10-18
(TASK/PROC03 B5, option 2, "Anwenderentscheidung B5"; kernel memory follows
FreeMiNT, `docs/MEMORY.md` ADR-027). EmuTOS never starts an accessory as a
GEMDOS process — it is `PE_LOAD`ed and entered by a plain `jmp` from an AES
context (`references/emutos/aes/gemasm.S:83-110`) — so every GEMDOS call it
makes executes with `run` unchanged: the innermost started process, i.e. the
program in front, that program's running `Pexec` child, or the accdesk PD
between programs (`docs/api/gemdos/process/_run-ownership-curdir.md` §1.2,
§1.3). Everything GEMDOS keeps in the PD is then `run`'s: the `Malloc` owner
(`bdos/iumem.c:134`, `m_own = run`) and pool choice (`bdos/umem.c:120`), the
owner of files it opens (`bdos/fsopnclo.c:348`, `bdos/fshand.c:107`; closed
at `run`'s `Pterm`, `bdos/proc.c:121-124`) and the `Fdelete` owner test
(`bdos/fsopnclo.c:665`), the standard handles (`bdos/console.c:161-535`), the
DTA (`bdos/fsmain.c:396,405`), the current drive and directory
(`bdos/fsmain.c:420-441`, `bdos/fsdir.c:1124-1145`), what a child inherits
(environment, handles, directories, `bdos/proc.c:391-409,419-420`), and an
accessory's own `Pterm` ends `run` (`bdos/proc.c:604-617`). NewTOS builds the
two parts that only *name* `run`: `*os_run` read by an accessory is EmuTOS's
`run` (its page-0 cell is rewritten every time it gets the CPU,
`tos-api/src/bdos/process.rs` `set_current`/`emutos_run`; the accdesk
stand-in between programs, the EmuCON stand-in while EmuCON runs), and a
process it `Pexec`s gets `p_parent = run` (`bdos/proc.c:541`) while that
child's `Pterm` still resumes the accessory. Everything else stays with the
accessory itself: memory ownership and pool choice (its own `p_flags`),
protection (its rights, and those its children inherit, E5), the current
drive and directory, the DTA, the standard handles, file ownership, the
environment, handles and directories its children copy, and its own `Pterm`
ends the accessory. E15 (only an owner frees) is unchanged. **Observable
differences:** (1) memory an accessory allocates while program P is in front
is the accessory's and survives P's `Pterm` (EmuTOS: freed with P — the
pitfall `wait_for_accs(AP_MESAG)` and `ap_exit`'s `AP_ACCLOSE` wait mitigate,
`aes/geminit.c:569-598`, `aes/gemaplib.c:251-261`); an accessory's `Mfree` of
a block P owns answers `EIMBA` (E15; EmuTOS: freed); (2) an accessory's
`Dsetdrv`/`Dsetpath`/`Fsetdta`/`Fforce`/`Fopen`/`Fcreate` change the
accessory's state, not P's, and a file it opens is closed only by its own end;
(3) its children inherit the accessory's environment, handles, directories
and rights, so with memory protection on such a child cannot read the PD its
`p_parent` names unless that PD's block is readable to it (P's TPA mode;
see the memory-protection entry above); (4) an accessory's
`Pterm` ends the accessory, never P; (5) if P ends while a child the
accessory started still lives, `*os_run` names that child and then the
stand-in, never P's freed PD (EmuTOS: `run` names the dead P after the
child's end). Spec `docs/api/gemdos/process/_run-ownership-curdir.md` §6.6,
`_parent-and-environment.md` §4.4; test
`tos-api/tests/proc03_b5_accessory_run.rs`; QEMU probe
`measurements/measurement-2026-10-19-proc03-b5/`.

**Without a screen, or without a loadable desktop, the shell's desktop arm
runs the console** — the one named deviation of the AES shell loop (`sh_main`/
`sh_ldapp`, `47b29a96`, 2026-09-03), extended by DESK43 D6-c/D6-d (user
decision 2026-10-14, `TASK/DESK43.md` "U9-Vorbereitung entschieden"); recorded
here 2026-10-26, moved from the STATUS log. EmuTOS decides at **build** time
which user interface a machine has: `exec_os` is the AES entry `#if WITH_AES`,
EmuCON `#elif WITH_CLI`, otherwise `#error You must provide a main UI`
(`references/emutos/bios/endrom.c:28-35`), because every Atari has a screen.
On NewTOS a board may come up without a raster backend, so the same choice is
made at **run** time, in one place: `sh_ldapp`'s `DESKTOP_APP` arm
(`kernel/src/shell_loop.rs:427-454`, module note `:23-31`). `have_graphics()`
(`:321-325`) is EmuTOS' `WITH_AES` as a runtime fact; `go_graphic` and
`sh_chgrf` clamp the graphics switch to it (`:300-319`, `:400-414`), and with
no screen the arm reports it on the serial line and runs the console arm
(EmuCON, `endrom.c:33` `coma_start`). D6-c/D6-d: a desktop program (`NEWDESK`)
that fails to **load** is not retried this boot and the console runs instead
(`:455-466`, `:487-501`) — a ROM desktop cannot fail to load, so EmuTOS has no
counterpart. **Observable difference:** none on a machine with a screen and a
loadable desktop; there every arm follows `gemshlib.c:592-689`, and a missing
`#Z` program or an `.INF` without `#Z` leads to the built-in desktop as on
EmuTOS. Spec `docs/api/aes/shell-loop.md`.

**Double-clicking a file no application claims shows nothing; there is no
built-in file viewer** — user decision, 2026-09-24, confirmed 2026-10-18
(*"es macht Sinn, eine App als Betrachter zu haben, damit ist man etwas
flexibler"*). The reference build has `CONF_WITH_SHOW_FILE` = 1
(`references/emutos/include/config.h:1838-1844`, `docs/api/_emutos-config.md`):
EmuDESK then shows such a file in its own text view. NewTOS does not build that
view. A viewer is an ordinary application with an extension assignment
(e.g. `.TXT` → QED), the same mechanism as for any other document, and
replaceable. **Observable difference:** without an assignment the double-click
does nothing. EmuCON's `more` is a separate question ([CON03](../TASK/CON03.md)).
Ticket [GUI01](../TASK/GUI01.md).

**The VT52 console (`Bconout(2)`) — four named deviations** — user decisions
2026-10-22 (`TASK/CON04.md` "Entscheidungen", spec `docs/api/bios/_vt52.md`
§13). Everything else of the console is EmuTOS' (`bios/vt52.c`,
`bios/conout.c`): every sequence, the swallowed unknown escapes, the
clamping, the cursor as an inverted cell with `disab_cnt`, wrap off at boot,
non-destructive BS, clamping HT, LF/VT/FF without CR, Handle 5 without the
automaton.

* **Q3 — erasing under reverse video uses the background throughout.**
  EmuTOS' `erase_to_eol_impl`/`erase_from_bol_impl` clear the border cell
  with `ascii_out(' ')` because `blank_out` needs an even start and odd end
  column on interleaved bit-planes (`bios/vt52.c:471-500,752-775`,
  `bios/conout.c:586-596`); under `ESC p` that cell is painted in the
  *foreground*. Checked on the reference (pinned EmuTOS on Hatari Falcon
  truecolor, `measurements/measurement-2026-10-22-con04/`, probe rows 2–7):
  with reverse video on, `ESC K` at an odd column and at the last column and
  `ESC o` at an even column (and column 0) leave one cell in the foreground,
  `ESC K` at an even and `ESC o` at an odd column do not. The pairing is an
  artefact of the bit-plane layout, not a feature; NewTOS erases the whole
  run — `ESC K`, `ESC o`, `ESC J`, `ESC d` — with the background register.
  **Observable difference:** that one cell, only with `ESC p` active.
* **Q5 — the cursor blink runs on the 200 Hz counter.** EmuTOS counts
  `v_period` (default 30) in VBLs (`blink()` per VBL, `bios/vectors.S:355`),
  so the default lasts 0.43–0.6 s depending on the monitor's frame rate — a
  device parameter. NewTOS has no VBL; it counts one `v_period` unit as
  1/60 s on `_hz_200` (EmuTOS' own comment on the default, "0.5 second blink
  rate (@ 60Hz vblank)", `vt52.c:933`), so the default is exactly 0.5 s on
  every board. `Cursconf(4)`/`Cursconf(5)` set and return `v_period` as in
  EmuTOS. **Observable difference:** the blink period in real time.
* **Q6 — `vs_curaddress` sets the position directly.** EmuTOS sends
  `ESC Y` with `0x20 + INTIN - 1` cut to a byte (`vdi/vdi_esc.c:177-182`),
  so no column beyond 223 is reachable and out-of-range values wrap. NewTOS
  has up to 240 columns (1920 pixels); `vs_curaddress` calls the console's
  `move_cursor` with `INTIN - 1`, which clamps to the screen. The `ESC Y`
  stream sequence itself stays byte-coded as in EmuTOS. **Observable
  difference:** columns 224..239, and clamping instead of wrap-around for
  values outside the screen; also, a half-received escape sequence in the
  console is not disturbed by `vs_curaddress`.
* **D4 — BEL plays NewTOS's own bell tone** (changed by TASK/SND06, ADR-012
  amendment 2026-11-27). `do_bell` evaluates `conterm & 4` as EmuTOS does
  (`vt52.c:213-218`); EmuTOS' `bell()` calls `bell_hook`, whose default
  installs the bell script with `dosound` (`bios/sound.c:251-261`). NewTOS
  installs the same script into its call-level PSG (so `Dosound(-1)` and the
  `Giaccess` image after a bell equal the oracle's, measured by
  `tosdump/probes/psprobe.c`) and plays a native tone through the sound
  backend. **Conforms:** the trigger, the `conterm` gating, the image, the
  pointer, the cut-off of a running script. **Differs:** the tone itself
  (waveform, pitch, length, level; silent without a sound backend), and a
  program cannot hook the bell through `bell_hook` ($5AC, ADR-031). The key
  click (`conterm` bit 0) follows the same rule. Rows in `docs/DEVIATIONS.md`
  ("XBIOS PSG calls, bell and key click").

**OS hooks installed by programs: most are not served, never silently** —
user decision 2026-10-28, ADR-031 (`docs/MEMORY.md`); built by TASK/BIOS15
(`tos-api/src/bdos/process/hooks.rs`). On TOS a program can
hang code into OS vectors that the OS later calls (`etv_*`, `hdv_*`,
`Kbdvbase`, `vex_*`, trap/CPU vectors, …;
`docs/analysis/os-hooks-adr-proposal-2026-10-28.md`). NewTOS serves
`kbdvec`, `etv_term` (installed through `Setexc(0x102)`), `vex_wheelv`,
`Supexec` and `G_USERDEF`; every other hook is stored (by `Initmous`,
`Mfpint`, `Xbtimer` not even that) but never called. `Mfpint` and `Xbtimer`
answer what EmuTOS leaves in `d0` — the MFP interrupt mask register after the
call, or `Xbtimer`'s `control` for a timer outside 0–3 — from an image of the
two mask registers as the oracle has them while a program runs (IMRA 0x14,
IMRB 0x60; user decision 2026-10-29, `docs/api/xbios/0d-mfpint.md`);
`Initmous` answers EmuTOS' `d0` too (2 after an IKBD byte, else 0) and writes `mousevec` as EmuTOS (TASK/XBIOS16).
The first installation per hook and process writes one line
`[hook] warning: slot <n> (PD …) installed <hook> = <value> via <where>;
NewTOS never calls it: <reason> (ADR-031)` to the serial log. Where it is
seen: in `Setexc` (`etv_timer`, `etv_critic`, vectors `< 0x100`); in page 0
(`hdv_rw`/`hdv_bpb`/`hdv_mediach`, `swv_vec`, `exec_os`, `resvector`,
`dump_vec` — compared with the `ret` stub it holds since TASK/BIOS20 —, a routine
in one of the eight `vblqueue` slots `$4CE`-`$4EA` (the cell `$456` points at them
since BIOS20 and is not compared), `bell_hook`/`kcl_hook`, and `etv_*` or CPU vector
cells written directly — those compared with the shared `Setexc` cell they
copy, and `$008`–`$407` then taken over as the cell, TASK/BIOS16, below),
compared with the loader's value **before** (TASK/BIOS16) and **after
every trap it makes in super state** (TeraDesk's `force_mediach` hooks
`hdv_*` around one `Fopen` and restores them before it leaves), when the
process leaves the super state, when it ends in super state, and after a
`Setexc` into page 0; for the `Kbdvbase` slots `mousevec`, `statvec`,
`clockvec`, `joyvec`, `midisys`, `ikbdsys` — and a desk accessory's
`kbdvec` — at the first input event that would call them on EmuTOS; for
`Initmous` (types 1, 2, 4 with a vector), `Mfpint`, `Xbtimer` and
`vex_butv`/`vex_motv`/`vex_curv`/`vex_timv` in the call. No warning for hooks
EmuTOS itself never calls (`etv_xtra`, `hdv_init`, `hdv_boot`,
`prt_stat`/`prt_vec`, `aux_stat`/`aux_vec`), nor for `midivec`, `vkbderr`,
`vmiderr`, whose events (MIDI bytes, receiver overruns) never occur.

**Owner of a hook in a shared cell** (ADR-031 rule 3). The `Setexc` vectors
up to `etv_xtra` and `vex_butv`/`motv`/`curv`/`timv` are one cell for all
processes (every page 0 carries a copy of the `Setexc` cells, TASK/BIOS07);
the process that wrote it — through `Setexc`, or for `$008`–`$407` straight
into page 0 (TASK/BIOS16) — owns it. When it ends without
unhooking, the cell gets its previous value back if it still holds the
process's hook (top of the XBRA chain); if another hook has been chained on
top, the cell keeps it and the log gets `[hook] warning: … ended without
unhooking …`. After `Ptermres` the hook stays, as the code it points at
stays resident. EmuTOS gives nothing back: a vector a terminated program
left points into freed memory there.

**`Setexc` and page 0** (TASK/BIOS07, `docs/api/bios/05-setexc.md`
decisions D1–D3, P3). `Setexc(num, …)` answers from page 0 for every
`num < 0x200`, as EmuTOS reads `*(LONG *)(4 * num)`: the vectors and `etv_*`
(`num <= 0x103`) are the shared cells above, the system variables above them
the calling process's own page-0 cell. A vector NewTOS does not serve, and
`etv_timer`/`etv_critic`/`etv_term`, start at the `ret` stub (EmuTOS'
`just_rts`), never at 0; vectors 0/1 hold the OSHEADER's first two LONGs.
The answer is the 32-bit cell sign-extended; `-1` is recognised in the low
32 bits. Deviation: `num >= 0x200` answers 0 (EmuTOS reads RAM there).

**A vector cell written directly in page 0** (TASK/BIOS16, option B, user
decision 2026-10-30; `docs/api/bios/05-setexc.md` "Page 0 written
directly"). On EmuTOS a direct write of `*(long *)(4 * num)` in supervisor
mode IS the vector. On NewTOS a program in super state that writes its
page-0 copy of `$008`–`$407` (vectors 2…0xFF, `etv_timer`, `etv_critic`, the
cells NewTOS only stores) changes the shared cell at the edges of its next
system call (before it is served, after it, on leaving the super state, at
its end): `Setexc(num, -1)` answers the written value, as on EmuTOS
(measured, `tosdump/probes/vwprobe.c` W01–W04, S01). It gets the page-0
warning once per hook (ADR-031); nothing is ever called through it.
**Observable differences:** (1) the writer owns the value like a `Setexc`
write — its `Pterm` puts the previous value back while the cell still holds
the written one (ADR-031 rule 3; `Ptermres` keeps it); EmuTOS gives nothing
back, the vector keeps the terminated program's value (`vwprobe` T02); (2)
`etv_term` (`$408`) is not taken over: `Setexc(0x102, -1)` answers, and
`Pterm` calls, the value set through `Setexc`, the direct write only warns —
EmuTOS calls the written value (`references/emutos/bdos/proc.c:607-608`;
`vwprobe` E01); (3) vectors 0/1 and `etv_xtra` (`$40C`) written directly are
not looked at. Evidence: `measurements/measurement-2026-10-30-bios16/RUNINFO.TXT`.

**`prt_stat`/`prt_vec`** (`$506`/`$50A`) hold a `ret` stub, EmuTOS' `just_rts`
(`references/emutos/bios/chardev.c:82-83`), not 0; `aux_stat`/`aux_vec`
are still 0.

**Observable difference:** a RAM disk or disk cache hooked into `hdv_*` does
not take over a drive (NewTOS GEMDOS uses the block layer directly);
TeraDesk's `force_mediach` has no effect; `etv_timer` and the `Kbdvbase`
mouse/status/clock/joystick hooks are never called (accepted deviations
BIOS-CORE-002, XBIOS-CHARDEV-003); a hook a terminated program left in a
shared cell is gone when nothing was chained on top of it.

**IKBD commands are not interpreted, no response packets** — user decision
2026-10-30, TASK/XBIOS04 option 1
(`docs/analysis/xbios04-ikbdws-scope-2026-10-30.md`). On EmuTOS `Ikbdws(cnt,
ptr)` and `Bconout(4, c)` send the bytes through the IKBD ACIA to the 6301
(`references/emutos/bios/ikbd.c:948-954`, `:933-937`): the controller switches
mouse or joystick mode, stops or resumes its output, sets or reads its clock,
and answers queries with packets the OS hands to `statvec` (`0xF6`), `clockvec`
(`0xFC`) or `joyvec` (`0xFD`) (`references/emutos/bios/aciavecs.S:484-531`).
NewTOS has no IKBD controller — keyboard and mouse come from USB HID and are
put into IKBD form by `kernel/src/ikbd.rs` — and no command interpreter:
`Ikbdws` answers `0` (`void`) and `Bconout(4, c)` answers `1`, the bytes are
dropped (`docs/api/xbios/19-ikbdws.md`, `docs/api/bios/03-bconout.md`). The
three hooks would not be called anyway (ADR-031, TASK/XBIOS03, finding
XBIOS-CHARDEV-003, above). Never silent: the first IKBD bytes of a process,
through either call, write one line `[hook] warning: slot <n> (PD …) sent IKBD
command bytes via Ikbdws|Bconout(4); IKBD commands ignored: …` to the serial
log — one warning per process for both calls together
(`tos-api/src/bdos/process/hooks.rs:724@note_ikbd_ignored`). **Observable
difference:** a program that waits for the IKBD clock (`0x1C`), a status reply
(`0x87`–`0x9A`) or a joystick packet (`0x16`) runs into its own timeout;
mouse off (`0x12`), pause output (`0x13`), the mouse mode commands and the
IKBD reset (`0x80 0x01`) have no effect. Measured by the audit probe W01–W04
(`measurements/measurement-2026-10-28-xbios-chardev-audit/RUNINFO.TXT`:
EmuTOS calls each hook once, NewTOS never) — **ACCEPTED** with this entry. No
program on the standard card calls `Ikbdws` (scope note, section 2).

**`Iorec`: the key queue is the IKBD `IOREC`, in a page every process may
write; three named limits** — user decisions E1-E6 of 2026-10-28, TASK/XBIOS01
(`docs/api/xbios/0e-iorec.md`, "Entscheidungen" and "NewTOS implementation").
As on EmuTOS the record `Iorec(1)` returns **is** the console key queue: a
program flushes the keyboard with `io->ibufhd = io->ibuftl`, entries are the
32-bit `shifty<<24|scancode<<16|ascii` with the shift state of the key press.
The records are laid out as the SDK's LP64 `_IOREC` (24 bytes, device 0 56), not
the 14-byte m68k form (native vs m68k struct variants, below).
**Observable differences:** (1) keys reach the ring only at a trap-side input
pump — a program that polls `ibuftl` and never makes a trap sees no key (E3 (a);
EmuTOS fills it from the ACIA interrupt); (2) a buffer or size a program writes
into a record is not adopted: at its next use, at the latest after the next
trap, the kernel restores its own buffer, empties the ring and logs one
`[iorec] warning` per process (E4 (a); EmuTOS adopts it,
`bios/aciavecs.S:331`); indices outside the ring empty it likewise; (3) the
records of devices 0 (RS-232) and 2 (MIDI) exist with the oracle's values;
MIDI stays empty — no driver fills it (E5 (a)). Device 0's input ring is
filled from the serial line and read by AUX (`Bconstat(1)`, `Bconin(1)`,
which waits as `bconin1`), as EmuTOS' `push_serial_iorec` — on qemu-virt
since TASK/XBIOS15 (measured equal to the oracle), on real Pi 4 since
TASK/BIOS09 (2026-10-30; before, serial input was dropped there). Its output ring stays empty on both
boards: AUX output is discarded at once. The survey behind E3/E4 found no
ported program that calls `Iorec` (`docs/analysis/iorec-survey-2026-10-28.md`).

**qemu-virt: AUX output is discarded** — user decision 2026-10-29
(TASK/XBIOS17.md). Since XBIOS15, AUX *input* on qemu-virt reads device 0's
IOREC ring, but `Bconout(1)`/`Bcostat(1)` still go to the no-cable driver
(`tos-api/src/bios/chardev.rs:132@AuxNoCable`): output is dropped. The UART is
shared with the kernel log (`kernel/src/console.rs:106-111@SerialConsole`), and
qemu-virt is a development board only. raspi4b reads AUX input from the ring
too since BIOS09 (2026-10-30); its AUX output stays the "no cable" discard
(`docs/api/gemdos/file/3f-fread.md` item 1a).
**Reopen** when a port writes to AUX.

**`Bconmap` MAPTAB function pointers are not callable from programs** —
user decision 2026-10-28 (TASK/XBIOS05.md). EmuTOS calls the six pointers of
a `MAPTAB` entry itself for handles 6 and up
(`references/emutos/bios/bios.c:928`, `:972`, `:1005`, `:1157`; layout
`references/emutos/bios/serport.h:102-117`). No ported program reads
`maptab` or calls through it (`docs/analysis/abi-assumptions-check-2026-10-28.md`
§5). On NewTOS the table is published with the EmuTOS field order in the
LP64 layout (`docs/api/structures/bconmap.md`), but a call through one of its
pointers from EL0 fails loud rather than silently: each of the five function
slots holds its own address in a never-executable stretch of the IOREC page,
so the call is an instruction abort; the crash report reads "Memory
violation: Bconmap MAPTAB function (not callable) memory, execute" and the
program ends with `Pterm(-1)` (TASK/XBIOS05, measured:
`measurements/measurement-2026-10-29-xbios05/RUNINFO.TXT`, probe BMCALL).
The sixth slot, `Iorec`, is `Iorec(0)`'s record and readable as on EmuTOS.
**Requirement to revisit** when a ported program (e.g. a terminal program)
calls through it.

**`Bconmap`: one entry, the AUX port, device 6** — user decision 2026-10-28
(TASK/XBIOS05.md, option 1; `docs/api/xbios/2c-bconmap.md`). NewTOS builds
the table EmuTOS builds on a machine that is neither Falcon nor TT
(`references/emutos/bios/serport.c:962-966,972`): `Bconmap(-1)` = 6,
`Bconmap(-2)` = `{maptab, 1, 6}`, every device but 6 = 0. The two oracle
profiles are machines with more ports, so these cells differ **by the
machine** — **ACCEPTED device parameters per profile**:

| Case | Call | Oracle TT | Oracle Falcon | NewTOS | Status |
|---|---|---|---|---|---|
| `bios-r1` 183, `xbios-chardev-r1` 43 | `Bconmap(-1)` | 6 | 7 (`serport.c:966`) | 6 | TT EQUAL; Falcon ACCEPTED |
| `xbios-bconmap-r1` 18 | `BCONMAP.maptabsize` | 4 (`serport.c:993`) | 3 (`:981`) | 1 (`:965`) | ACCEPTED on both |
| `xbios-bconmap-r1` 18 | `BCONMAP.mapped_device` | 6 | 7 | 6 | TT EQUAL; Falcon ACCEPTED |
| (probe only; the dumper's guard refuses 6..9) | `Bconmap(7..9)` | a switch to the SCC / TT-MFP port | `7`, `8`: a switch | 0 | ACCEPTED: no such port |
| `bios-r1` 70 | `Bcostat(7)` | -1 (SCC B) | -1 (SCC B) | 0 | ACCEPTED: no port 7 (BIOS08) |
| `bios-core-r1` 65 | `Bcostat(8)` | -1 (TT-MFP) | -1 (SCC A) | 0 | ACCEPTED: no port 8 (BIOS08) |
| `bios-core-r1` 66 | `Bcostat(9)` | -1 (SCC A) | 0 (3 entries) | 0 | TT ACCEPTED, Falcon EQUAL (BIOS08) |
| (probe only; the dumper refuses `Bconout(6..9)`) | `Bconout(7,'A')` (audit probe B05) | 1 (SCC B) | 1 (SCC B) | 0 | ACCEPTED: no port 7 (BIOS08) |

Every other `Bconmap` case is EQUAL on both profiles (`bios-r1` 184-186,
`xbios-chardev-r1` 44-53; the pointers in `xbios-bconmap-r1` 18 by PTR_RAM).
**Observable difference besides:** the kernel answers from its own state and
never reads the published table back: a program that writes `maptab`,
`maptabsize` or `mapped_device` into it changes what it reads, not what
`Bconmap` does (EmuTOS reads `bconmap_root` live,
`references/emutos/bios/serport.c:1086-1096`). What EmuTOS writes, NewTOS writes
too: `Bconmap(6)` stores entry 0 back and sets `mapped_device`.
**BIOS handles 6 and up (TASK/BIOS08.md, 2026-10-30):** the BIOS character
calls take handles `>= 6` from this table, as EmuTOS does
(`references/emutos/bios/bios.c:923-928,967-972,1000-1005,1152-1157`): handle 6
= entry 0 = the AUX port, the same answers as handle 1 (`bios-r1` 36
`Bconstat(6)` and 69 `Bcostat(6)` EQUAL, probe B04 `Bconout(6)` 1 = EmuTOS);
from 7 up `0`, which is what the same ROM answers on a machine with one
entry (`map_index >= maptabsize`, `references/emutos/bios/bios.c:925-926`,
`references/emutos/bios/serport.c:965`). The oracle's further ports make the
rows above ACCEPTED.

**`Rsconf` answers as the TT's MFP port** — user decision 2026-10-30
(TASK/XBIOS06.md, option (a), matching `Bconmap` device 6 above;
`docs/api/xbios/0f-rsconf.md`). The packed old-register return
`(ucr << 24) | (rsr << 16) | (tsr << 8)` is the MFP handler's
(`references/emutos/bios/serport.c:217-249`), from a software image of the
three registers (no MFP on the Pi): power-up UCR `0x88`, RSR `0x01`, TSR
`0x81`, and a written `tsr` reads back as `(tsr & 0xFF) | 0x80` (TSR bit 7
"buffer empty", read 1 on the oracle tt after every write; a fit to four
measured writes on Hatari's MFP, not a real 68901). `Rsconf` writes
`baudrate` (0..15) and `flowctrl` (0..3) into the record `Iorec(0)` returns
and answers `Rsconf(-2)` from that record's `baudrate` byte
(`references/emutos/bios/serport.c:222-223,231-238`). The Falcon routes
device 1 to SCC port B (`rsconf_scc`, `references/emutos/bios/serport.c:775-864`),
a different register set — **ACCEPTED device parameters per profile**:

| Case | Call | Oracle TT | Oracle Falcon | NewTOS | Status |
|---|---|---|---|---|---|
| `bios-r1` 105, `xbios-chardev-r1` 31 | `Rsconf(-1 x6)` | `0xFFFFFFFF_88018100` | `0xFFFFFFFF_88000000` (RSR 0, TSR 0) | `0xFFFFFFFF_88018100` | TT EQUAL; Falcon ACCEPTED |
| (probe `tosdump/probes/rsprobe.c` S19-S21r) | `tsr` written, then `Rsconf(-1 x6)` | written `\| 0x80` | only bit 3 (`:788-790`) | written `\| 0x80` | TT EQUAL; Falcon ACCEPTED |
| (probe P12-P15) | `ucr` written, then `Iorec(0)` `ucr`/`datamask`/`wr5` | unchanged `88/ff/ea` | follow `ucr` (`:811-832`) | unchanged | TT EQUAL; Falcon ACCEPTED |

Probe lines measured on both sides:
`measurements/measurement-2026-10-30-xbios06-rsprobe/RUNINFO.TXT`. The
cases with a baud rate set stay probe-only while the dumper refuses them
(TASK/TOOL27.md).

**`_MCH` is `0xFFFFFFFF` ("no Atari hardware")** — ADR-012 amendment
2026-10-28. The value is EmuTOS' `MCH_NOHARD`
(`references/emutos/include/cookie.h:50`, assigned at
`references/emutos/bios/machine.c:401` when `CONF_ATARI_HARDWARE` is 0); the
pinned make-512 oracle never reports it, so every `_MCH` cookie case is an
**ACCEPTED deviation** per profile (measured values: "Cookie jar vs. the
oracle" below, TASK/TOOL18.md).

**Cookie jar vs. the oracle** — measured 2026-10-29 on the pinned ROM,
table `tosdump/cases/jar-r1.tsv`, references `EMUTOS-1a7484ab-BIOS-jar` (tt),
`-BIOS-jar-falcontc`, `-BIOS-jar-disk`
(`measurements/measurement-2026-10-29-tool18/RUNINFO.TXT`). NewTOS seeds six
cookies (`tos-api/src/cookie.rs:223@seed_defaults`); the oracle's jar has twelve.
falcontc and disk are byte-identical, so their columns are one.

| Case | Cookie | Oracle tt | Oracle falcontc = disk | NewTOS | Status | Reason |
|---|---|---|---|---|---|---|
| 41 | `jar:*` | 12: `_CPU _VDO _FPU _MCH _SWI _SND _FRB _AKP _IDT _FDC XHDI SCSI` | same | 6: `NTOS _MCH _IDT _AKP EdDI _VDO`; 7 with a sound backend (`_SND` added by the sound driver, TASK/SND05) | ACCEPTED | follows from the per-cookie rows; re-measure when the seeded set changes |
| 44 | `_CPU` | `0x0000001E` | `0x0000001E` | absent | ACCEPTED | ADR-012 amendment 2026-10-28: no m68k CPU |
| 45 | `_VDO` | `0x00020000` | `0x00030000` | `0x00030000` | EQUAL (falcontc), ACCEPTED (tt) | ADR-012 amendment 2026-11-18 (TASK/XBIOS22): `VDO_FALCON`, a Falcon video description for the Falcon calls NewTOS answers ("XBIOS Falcon video" below), not Videl hardware; replaces the user decision 2026-10-29 (TASK/ARCH06) "stays absent"; not measured on NewTOS yet |
| 46 | `_FPU` | `0x00060000` | `0x00000000` | absent | ACCEPTED | ADR-012: no m68k FPU |
| 47 | `_MCH` | `0x00020000` | `0x00030000` | `0xFFFFFFFF` | ACCEPTED | ADR-012 amendment 2026-10-28: `MCH_NOHARD` |
| 48 | `_SWI` | `0x000000BF` | `0x000000BF` | absent | ACCEPTED | user decision 2026-10-29: no DIP switches (missing hardware; EmuTOS adds it only with them, `bios/machine.c:702-706`) |
| 49 | `_SND` | `0x00000003` | `0x0000001F` | `0x00000014` with a sound backend (the Pi 4 jack), absent without one (QEMU) | ACCEPTED | ADR-012 amendment 2026-11-12: `SND_16BIT` + `SND_MATRIX` (`0x04` + `0x10`); no PSG, no 8-bit STe register image, no DSP, no GSXB `SND_EXT`; set by the sound driver after its probe, not seeded (TASK/SND05) |
| 50 | `_FRB` | `0x00013350` | `0x00013350` | absent | ACCEPTED | user decision 2026-10-29: no ACSI/SCSI DMA, so no bounce buffer (`bios/machine.c:478`) |
| 51 | `_FLK` | absent | absent | absent | EQUAL | ADR-012 amendment 2026-10-26: not set |
| 52 | `_AKP` | `0x00000100` | `0x00000100` | `0x00000000` | ACCEPTED | user decision 2026-10-30 (TASK/COOK02.md): the oracle's low byte 0 is Hatari's default NVRAM keyboard byte (EmuTOS byte 7), not a property of the `de` ROM — measured with four Hatari NVRAM variants (`0x0100`, `0x0101`, `0x0100`, `0x0102`; `measurements/measurement-2026-10-30-cook02/RUNINFO.TXT`, `docs/analysis/cook02-country-facts-2026-10-30.md` §3); the high byte 1 is the ROM header country. NewTOS has no NVRAM and stays `0` until a machine-wide country setting exists (COOK02, parked) |
| 53 | `_IDT` | `0x0000112E` | `0x0000112E` | `0x0000112E` | EQUAL | user decision 2026-10-30 (TASK/COOK02.md): NEWDESK takes its date separator from `_IDT` when the date preference is "Standard" (`programs/desktop/src/model.rs:194-201@rendered`, as EmuTOS `references/emutos/desk/deskinf.c:140-145`), so NewTOS seeds the oracle's value (`.`, DD-MM-YY, 24 h; until then `0x0000112F`, `/`); measured EQUAL against all three references (`measurements/measurement-2026-10-30-cook02-idt/RUNINFO.TXT`) |
| 54 | `_FDC` | `0x01415443` | `0x01415443` | absent | ACCEPTED | ADR-012: no floppy controller |
| 55 | `__NF` | absent | absent | absent | EQUAL | — |
| 56 | `XHDI` | `0x00E0F702` | `0x00E0F702` | absent | ACCEPTED | ADR-032: no XHDI, no SCSI driver API |
| 57 | `SCSI` | `0x000050B6` | `0x000050B6` | absent | ACCEPTED | ADR-032 |
| 58, 61-64 | `_5MS _CF_ _MCF _NET NVDI` | absent | absent | absent | EQUAL | — |
| 67 | `NTOS` | absent | absent | `0x00000100` | ACCEPTED | ADR-012 (+ amendment 2026-10-28): NewTOS identity |
| 68 | `EdDI` | absent | absent | `0x00000001` | ACCEPTED | "The VDI speaks EdDI" (this file): marker, spec E2 |

**No Line-A: no opcode trap, no LINEA variable block** — user decision
2026-10-26, ADR-030 (`docs/MEMORY.md`). On TOS the m68k opcodes
`$A000`–`$A00F` trap through vector `$28` into 16 graphics routines, and op 0
hands out the LINEA variable block (`references/emutos/bios/bios.c:176`,
`references/emutos/bios/linea.S:156-163`, `:230-249`; spec
`docs/api/_line-a.md`). NewTOS has neither:

* **No opcode trap.** Native AArch64 programs have no `$Axxx` instruction,
  and NewTOS adds no substitute; `Setexc(10, …)` only stores into the vector
  cell, which nothing dispatches (`tos-api/src/bios/vectors.rs:114@setexc`).
  m68k binaries, and with them the Line-A trap, belong to the later m68k
  emulator (FR-4).
* **No LINEA variable block.** Screen geometry, mouse position and buttons
  come from the documented calls: `vq_extnd`/`v_opnvwk` `work_out`,
  `vq_mouse`, `v_show_c`/`v_hide_c`, `vq_chcells`, `graf_mkstate`,
  `graf_handle`.
* **`__aline`, `__fonts`, `__funcs` are null by design**
  (`sdk/libc/mintlib/mintlib/alglobal.c:7`, `:11`, `:16`), so a reader fails
  loud: the named variables of `<mint/linea.h>` (`V_REZ_HZ`, `MOUSE_BT`,
  `V_CEL_MX`, …) lie at negative offsets from `__aline`
  (`sdk/libc/mintlib/include/mint/linea.h:154-315`) and end the program with
  an EL0 data abort (`kernel/src/arch/aarch64/exceptions.rs:303-309`). Not
  so the `__LINEA` struct fields (`__aline->_VPLANES`, the MWC macros,
  `sdk/libc/mintlib/include/mint/linea.h:485`ff.): null plus their positive
  offset lies in page 0, which is EL0 **read-only** outside the super state
  (TASK/MEM12, `tos-api/src/bdos/process/mmu.rs:789@UserRoNx`): such a read
  does not fault and returns system-variable bytes, a write ends the program
  with a bus error — unless it runs in super state, inside `Super()`/`Supexec`.
* **mintlib's `linea.c` is excluded from the SDK build by ADR-030**; there is
  no `linea0()` … `lineaf()`, and a port that calls them does not link.

**Observable difference:** a Line-A opcode, a Line-A binding or a LINEA
variable read has no NewTOS counterpart; a port uses the VDI/AES calls above
instead. No ported program is affected
(`docs/analysis/line-a-readers-2026-10-26.md`). EmuDESK's two readers are
rebuilt in NEWDESK through VDI values ([DESK69](../TASK/DESK69.md)).

**No RTC: the clock starts at the build date on every boot** — user decision
2026-10-31 ([XBIOS12](../TASK/XBIOS12.md)), until [RTC01](../TASK/RTC01.md)
adds a battery clock. The start value itself is EmuTOS's: with no RTC
answering, the clock is `DEFAULT_DATETIME = MAKE_ULONG(os_header.os_dosdate,
0)`, the OS build date at 00:00:00 (`references/emutos/bios/ikbd.h:95`; the
unset IKBD clock is set to it, `references/emutos/bios/clock.c:1211`, a build
without one returns it, `references/emutos/bios/clock.c:1319`), and GEMDOS
seeds its clock from `Gettime()` at boot (`references/emutos/bdos/time.c:160`).
NewTOS does the same with its own build date, the OSHEADER's `os_dosdate`
(`tos-api/src/gemdos/time.rs:237@DEFAULT_DATETIME`,
`tos-api/src/gemdos/time.rs:247@time_init`), and runs on from there with the
generic timer, as the IKBD clock runs on. The one clock serves XBIOS
`Gettime`/`Settime` and GEMDOS `Tgetdate`/`Tgettime`/`Tsetdate`/`Tsettime`.
Until 2026-10-31 the start value was 1980-01-01, or the FAT date of
`C:\KERNEL8.IMG` on the Pi board; that seed is gone (EmuTOS has no such
source). **Observable difference** from the reference machines, which all
have an RTC (the Falcon's NVRAM; Hatari passes the host clock): a value set
with `Settime`/`Tsetdate`/`Tsettime` does not survive a restart, and each
boot starts again at the build date.

**`Settime` with impossible fields: NewTOS normalises, EmuTOS keeps them raw** — owner decision
2026-11-19, option B ([XBIOS08](../TASK/XBIOS08.md), finding XBIOS-SYS-001; reason given: a DS3231,
[RTC01](../TASK/RTC01.md), cannot store impossible values either). EmuTOS' `settime` copies the two
words into the GEMDOS cache unchecked (`references/emutos/bios/clock.c:1218-1222`; `Tgetdate`/`Tgettime`
return the cache, `references/emutos/bdos/time.c:98-135`) and `tikfrk` counts the raw fields on
(`references/emutos/bdos/time.c:175-230`). NewTOS stores one seconds count (`BASE_SECS`), so the packed
LONG is turned into one: month clamped to 1..12, day clamped to 1..days of that month (year
rule `year % 4`), the year not clamped, and hour (0..31), minute (0..63) and second (2 x 0..31) summed in
seconds, so they roll the clock forward (`tos-api/src/gemdos/time.rs:210-221@xbios_settime`,
`compose` `tos-api/src/gemdos/time.rs:107@compose`). A read-back is therefore a valid date and time.
Valid values are equal on both sides (probe T01-T08). Measured, set -> read by `Tgetdate`/`Tgettime`
at once (EmuTOS / NewTOS; run
`measurements/measurement-2026-10-28-xbios-system-audit/RUNINFO.TXT`, logs `measurements/measurement-2026-10-28-xbios-system-audit/runs/PROBE-EMUTOS-tt/XSPROBE.LOG`
and `measurements/measurement-2026-10-28-xbios-system-audit/runs/PROBE-NEWTOS-raspi4b/XSPROBE.LOG`, diff `measurements/measurement-2026-10-28-xbios-system-audit/probe-diff-emutos-tt-vs-newtos.txt`):

| Probe | Set (date time) | EmuTOS | NewTOS |
|---|---|---|---|
| T10 | 2001-02-03 25:00:00 | 2001-02-03 25:00:00 | 2001-02-04 01:00:00 |
| T11 | 2001-02-03 31:63:62 | 2001-02-03 31:63:62 | 2001-02-04 08:04:02 |
| T12 | 2001-02-03 04:61:00 | 2001-02-03 04:61:00 | 2001-02-03 05:01:00 |
| T13 | 2001-02-03 04:05:60 | 2001-02-03 04:05:60 | 2001-02-03 04:06:00 |
| T14 | 2001-02-03 04:05:62 | 2001-02-03 04:05:62 | 2001-02-03 04:06:02 |
| T15 | 2001-13-03 04:05:06 | 2001-13-03 04:05:06 | 2001-12-03 04:05:06 |
| T16 | 2001-15-03 04:05:06 | 2001-15-03 04:05:06 | 2001-12-03 04:05:06 |
| T17 | 2001-00-00 04:05:06 | 2001-00-00 04:05:06 | 2001-01-01 04:05:06 |
| T18 | 2001-02-30 04:05:06 | 2001-02-30 04:05:06 | 2001-02-28 04:05:06 |
| T19 | 2001-02-29 04:05:06 | 2001-02-29 04:05:06 | 2001-02-28 04:05:06 |
| T20 | 2001-04-31 04:05:06 | 2001-04-31 04:05:06 | 2001-04-30 04:05:06 |
| T21 | `0x00000000` (1980-00-00 00:00:00) | 1980-00-00 00:00:00 | 1980-01-01 00:00:00 |
| T22 | `0xFFFFFFFF` (2107-15-31 31:63:62) | 2107-15-31 31:63:62 | 1980-01-01 08:04:02 |

Probes T23-T28 wait for the GEMDOS clock to move (`xsprobe.c` `set_and_roll`, polling until the
read-back differs from the raw set value). On EmuTOS that is one tick later and shows how `tikfrk`
carries the raw fields (set -> read: T23 2001-02-03 23:59:62 -> 23:60:00; T24 04:05:62 -> 04:06:00;
T25 25:00:00 -> 25:00:02; T26 04:61:58 -> 04:62:00; T27 2001-02-30 23:59:58 -> 2001-03-01 00:00:00;
T28 2001-00-00 04:05:06 -> 2001-00-00 04:05:08). On NewTOS the normalised value already differs from the
raw one, so the loop ends at once and the read is the at-once value, not a later one (T23 2001-02-04
00:00:02; T24 04:06:02; T25 2001-02-04 01:00:00; T26 05:01:58; T27 2001-02-28 23:59:58; T28 2001-01-01
04:05:06). **Observable difference:** a program that sets impossible fields and reads them back
sees a valid, shifted value (clamped month/day, hour/minute/second carried into the date); it
also sees no `23:60:00`-style value after a tick. Programs that set valid times are
unaffected (T01-T08 equal); the year overflow 2107 -> 1980 is the same on both sides (T08), and T22 on NewTOS
ends in 1980 as well (2107-12-31 plus the carried fields). Spec: `docs/api/xbios/16-settime.md`; table row: `docs/DEVIATIONS.md` (XBIOS section).

**The mouse wheel scrolls the file list of the file selector** — owner request
2026-11-04 (*"ueberall anders funktioniert es, nur in der Fileselektor box
nicht"*: it works everywhere else, only not in the file selector box),
[A128](../TASK/A128.md). EmuTOS' `wheel_change` sends nothing
(`references/emutos/aes/geminput.c:411-420`, commented out); NewTOS sends
`WM_ARROWED` to the window under the pointer ([GUI04](../TASK/GUI04.md)). While
`fsel_input`/`fsel_exinput` is open, the file selector consumes the wheel
notches and scrolls the list by 1 line per notch when the pointer is over the
list or its slider; elsewhere the notch is discarded. **No** `WM_ARROWED`
message goes to a window behind it. No program can observe this except by a
missing `WM_ARROWED` during the selection; the returns of `fsel_*`, path and
name are unchanged. Other `form_do` dialogs: unchanged. Spec:
`docs/api/aes/resource-fileselector.md` (A128); code:
`tos-api/src/aes/input.rs:1034@WheelClaim`.

**GDOS font chain (`vst_load_fonts`, TASK/V33)** — user decisions D1, D2, D3 of
2026-11-06. The chain works as in the ROM (rules R1-R14 of
`docs/api/vdi/attributes/_text.md`, measured: probe T13A/T13B, TX*, run
`measurements/measurement-2026-11-06-v33/RUNINFO.TXT`). Contract points:

- **D1, `CONTRL` cells:** every pointer in the caller's width, the offset WORD
  directly behind the first (T04, A81): LP64 scratch `[7..10]`, offset `[11]`, chain
  `[12..15]`; ILP32 bit-equal to EmuTOS `[7..8]`, `[9]`, `[10..11]`. gemlib follows by
  overlay (`sdk/gemlib/overlay/vst_load_fonts.c`, `VDI_CNTRLMAX` 16); a program
  linked against the gemlib before this change that calls `vst_load_fonts` hands the
  kernel its uninitialised `CONTRL[14..15]` as half a chain pointer and must be
  relinked. cflib's selector calls it only with GDOS (`vq_gdos`, which answers none).
- **D3, `Fonthead`:** native in the caller's ABI, like `MFDB` and `OBJECT`; the LP64
  offsets stand in the spec and in mintlib's `__FONT` (overlay, with `reserved` added
  and static assertions). A loader relocates a font file into this form.

Deviations, each where EmuTOS has no defined result or the difference is the point
of the system:

- **D2, NULL chain:** answers 0, changes nothing, the one chance stays open. EmuTOS
  dereferences it (`references/emutos/vdi/vdi_text.c:1316-1340`), no defined result.
- **The scratch buffer: used by text effects only** (TASK/V41 decision D1, owner
  2026-11-08, withdrawing the V33 "not used" for this buffer). A glyph with thicken,
  skew or outline is built in the caller's buffer as in EmuTOS, overlap of the two
  halves included (`tos-api/src/vdi/text/effect.rs:753@glyph`). For a plain glyph the
  V33 decision stands: scaled or rotated, it does not write the buffer (EmuTOS' `scale`
  and `rotate` do); a program that reads its buffer after plain scaled text sees its own
  bytes.
  A plain glyph cell keeps a limit of its own, 512 × 512 pixels, an effect cell 1024 ×
  1024 (`docs/api/vdi/output/_text.md`, Open points); the rest is not drawn, where
  EmuTOS' limit is the size of the caller's buffer (read, not measured).
- **A current face gone from the ring** (another workstation's `v_opnvwk` or unload, R13)
  and `vst_height`/`vst_point`: EmuTOS follows a NULL `test_font` into low memory
  (`vdi_text.c:692-704`), no defined result. NewTOS goes on from `fon6x6`.
- **Memory of an ended program.** `font_ring[2]` is global and outlives the loader; the
  loader reads with its own rights, a bad pointer in its font ends it (EmuTOS: bus
  error). Everyone else follows the chain through `usermem::resolve_kva`: memory no
  longer allocated ends the walk, a current font there reads as `fon6x6`. EmuTOS
  reads the freed RAM. **Observable:** after the loader ended without unloading, its
  fonts are gone at once instead of until the RAM is reused.
- **Bounds on garbage:** a walk stops after 4096 headers (EmuTOS hangs on a cycle); a
  font's `top` or `bottom` of 0 in the skew alignment's division gives the term 0
  (a divide-by-zero exception on the 68000). A name of the full 32 characters
  ends at the field; EmuTOS reads on into `first_ade`, whose high byte is 0 in any font
  of 8-bit codes (measured, TXP) and otherwise goes on.

Code `tos-api/src/vdi/font.rs`, `tos-api/src/vdi/attributes.rs:416@vst_load_fonts`; host test
`tos-api/tests/vdi_reference/cases_v33.rs`.

**`v_contourfill` stops after 16 spans per screen pixel (emergency brake)** — user
decision 2026-11-06 ([V38](../TASK/V38.md), from [V21](../TASK/V21.md)). EmuTOS' seed fill
ends only when its queue runs empty or overflows
(`references/emutos/vdi/vdi_fill.c:1034-1036`, `:929-932`); `SEEDABORT` is `no_abort` for
the VDI (`references/emutos/vdi/vdi_fill.c:1076-1090`). It does not always end: once the
spans a pass seeds stop changing what the next search reads, the queue can return to an
earlier state and repeat it for ever. The smallest case found is a 5x3 clip with black
dots at (3,1) and (1,2) and the seed at (0,2), filled red up to black or while-same with
the region's own colour: the fill circles the dot at (3,1), four spans per round. NewTOS'
fill and the independent Python model of `vdi_fill.c` from V21 both loop on it
(`measurements/measurement-2026-11-07-v38/RUNINFO.TXT`). On the oracle EmuTOS does not return
either: no return in 30000 VBL, while the same clip and seed without the dots returns in seconds
(`measurements/measurement-2026-11-07-v38-test/RUNINFO.TXT`, probe `cfprobe.c`). A VDI trap runs with IRQs masked from exception entry on (ARM ARM
DDI 0487M.c D1.4.2, rule R_WTXBY; `kernel/src/arch/aarch64/exception_vectors.s:23@EXC_BODY`
unmasks nothing on the way to `tos_api::vdi::dispatch_in`), so such a fill stops the
machine: no timer tick, no USB input, no way out but a reset.

NewTOS counts the spans the fill takes from its queue and ends the fill when
16 x screen width x screen height of them are taken, returning as from a finished fill:
what is drawn stays drawn, the rest is not filled, no error (there is no error channel)
(`tos-api/src/vdi/contour.rs:118@BRAKE_SPANS_PER_PIXEL`, the check in
`tos-api/src/vdi/contour.rs:404@budget`). The bound comes from the geometry: a span is at
least one pixel, and the largest real fills measured take at most one span per screen pixel
(the whole 1920x1080 screen 1080 spans, a serpentine maze of one-pixel corridors over it
1,035,841, a comb of one-pixel teeth 0.5 per pixel, the V21 dot lattice 6480 at 640x480).
Sixteen per pixel is 33,177,600 spans at 1920x1080 and 4,915,200 at 640x480; the screen,
not the clip, sets it.

**Observable difference:** only for a fill that takes more spans than that. Where EmuTOS
never returns, NewTOS returns. A fill that would end after more spans than the bound is cut
as well; such fills exist, but not among real ones: among 6000 random fills on small screens
of their own (random dots of three colours, patterns, all write modes) the longest that ended
drew 17.4 million spans, and in the 20 longest the picture had stopped changing within the
first 12,000 draws in every one outside XOR mode, so a cut leaves the same picture there. The
long XOR fills (up to 4.35 million draws) changed the screen to their end. Host tests
`tos-api/src/vdi/contour.rs` (`tests`, red on the code without the brake).

**Skewed text stays inside the clip rectangle (TASK/V41 D2, owner 2026-11-08).** EmuTOS cuts a
skewed glyph cell as a rectangle (`do_clip`) and then slides the window right as it draws up the
glyph, so the top rows can land up to `LOFF + ROFF` pixels past the right clip edge
(`docs/api/vdi/output/_text.md`, "Text effects in a 16-bit mode"; measured: probes ZD010 64 px,
ZD011 13, ZD014 72, ZD015 16, `measurements/measurement-2026-12-18-v41/RUNINFO.TXT`). NewTOS draws
the same pixels as EmuTOS and drops those outside the clip rectangle. **Observable:** only for
italic text cut by the right edge of a clip rectangle; row in `docs/DEVIATIONS.md`. The left, top
and bottom edges are an inferred reading of D2, not measured.

**`v_opnwk` with a video-mode request does not switch modes** — K23 of the V18 part 3
audit, accepted 2026-11-08 ([SPEC04](../TASK/SPEC04.md)); the ground is ADR-017
Revision 2 ("there is no runtime resolution switch", `docs/MEMORY.md`) and the
hardware exception (no Shifter, no Videl). EmuTOS reads the request from
`work_in[0]`: `newrez = INTIN[0] - 2` (`references/emutos/vdi/vdi_control.c:506`); for
ST low/medium/high (and TT low/medium with `CONF_WITH_TT_SHIFTER`) that differs from
`Getrez()` it calls `Setscreen(-1L, -1L, newrez, 0)` (`:507-515`), and for the Falcon
mode it reads the new Videl mode from `INTOUT[45]` (sic) and calls
`Setscreen(0L, 0L, newrez, newvidel)` (`:517-525`, `CONF_WITH_VIDEL`). The tables
copied afterwards (`:529-539`, `update_rez_dependent`) then describe the new mode.
NewTOS ignores `work_in[0]` — `tos-api/src/vdi/workstation.rs:360@v_opnwk` reads
no request, `work_out` always describes the running geometry (spec:
`docs/api/vdi/workstation/01-v_opnwk.md`, "NewTOS implementation notes").

**Observable difference** (measured, `tosdump/cases/vdi-v18-t3.tsv`, case 13 =
`v_opnwk` with `work_in[0]` = 2 after `v_clswk`, case 12 = the `v_clswk`; wkprobe Z2-Z8;
oracle EmuTOS 1a7484ab profile `falcontc` against NewTOS 640x480): `work_out[0,1,3,4,13,39]`
is 319, 199, 556, 556, 16, 4096 on EmuTOS (ST low) and 639, 479, 278, 278, 256, 0 on
NewTOS (`measurements/measurement-2026-11-07-v18-t3/RUNINFO.TXT`; the audit
`docs/audits/2026-11-07-v18-t3-vdi-workstation.md` section 8 lists modes 2/3/4 and the
Falcon request with `INTOUT[45]` = 0x1B). A program that asks for a mode and checks the
returned geometry sees the running one and must adapt, as it must for any resolution
`config.txt` sets. A program that only passes the usual 1 is unaffected.

**`v_opnwk` while the physical workstation is open (no `v_clswk` before)** — VDI-WK-005,
recorded 2026-11-08 ([SPEC04](../TASK/SPEC04.md)). EmuTOS has no defined result: its
`vdi_v_opnwk` runs `timer_init()` on every call (`references/emutos/vdi/vdi_control.c:562`),
which saves the old `etv_timer` in `tim_chain` and installs `tick_int`
(`vdi/vdi_misc.c:119-133`). On the second call the old vector already is `tick_int`, so
`tim_chain = tick_int`, and `tick_int` ends by calling `tim_chain(u)`
(`vdi/vdi_misc.c:88`): at the next timer tick it calls itself without end.
**Measured:** wkprobe W9 — the EmuTOS log ends at "W9 before" in both runs and Hatari had to
be stopped (`measurements/measurement-2026-11-07-v18-t3/probe/e1/WKPROBE.LOG:112-113`,
`run.txt` `hatari w9-no-end`); NewTOS returns, three `Vsync` run, `hz_200` counts
(`measurements/measurement-2026-11-07-v18-t3/probe/n1/WKPROBE.LOG:118-122`). The cause on
the EmuTOS side is read from the code, not shown in a debugger.

NewTOS returns because it has no `etv_timer` chain (ADR-031; `tick_int`, `timer_init` and
`timer_exit` are `design:ADR-031` in `docs/analysis/deps/mapping.tsv`): the mechanism of
the hang does not exist, and a hang is not something to reproduce. **What is *not*
sanctioned here:** where EmuTOS returns (the first `v_opnwk` of a session) it sets
`vwk_ptr[2..]` to NULL, closing virtual workstations left open
(`vdi/vdi_control.c:545-546`); NewTOS `tos-api/src/vdi/vwk.rs:396@open_physical` resets
only the physical slot (read; whether a left-open workstation survives is VDI-WK-006,
PLAUSIBLE, measuring case in `TASK/SPEC04.md`). That difference is an open defect
candidate, not part of this entry.

**`Getmpb(NULL)` ends the program, the system keeps running** — owner
decision 2026-11-11 (TASK/BIOS06, O3; spec `docs/api/bios/00-getmpb.md` V3).
EmuTOS does not check `mpb`: its first store `mpb->mp_mfl = &themd`
(`references/emutos/bios/biosmem.c:149`) takes a bus error in supervisor
state and EmuTOS panics ("Panic: Bus Error ... addr=00000000") and waits for
a key — the system halts (measured on the oracle, profiles tt and falcontc,
`measurements/measurement-2026-10-29-bios06/RUNINFO.TXT`, "O3"). NewTOS
treats a program's NULL MPB as a store it cannot make, in user and in super
state alike (`tos-api/src/bios/getmpb.rs:162@refuse_user_write`): nothing
is written, page 0 included, the fault is recorded as a refused write to
address 0 (`tos-api/src/uaccess.rs:890@refuse_user_write`), and the program
is ended with the crash report "Bus Error" and `Pterm(-1)`, like any other
unwritable pointer (`tos-api/src/uaccess.rs` module comment).
**Observable difference:** the halt — on NewTOS only the calling program
ends and the system keeps running (memory protection). Test
`null_mpb_from_a_program_is_refused_before_any_store_in_any_state`
(`tos-api/src/bios/getmpb.rs`).

**XBIOS floppy group: no floppy, every call answers `EUNDEV`** — owner
decision 2026-11-12 ("the floppy routines are obsolete since we have no
floppy, unless one wants to support a USB floppy"; ADR-012: no floppy
controller, `_FDC` absent). `Floprd`, `Flopwr`, `Flopfmt`, `Flopver`,
`Floprate`, `DMAread` and `DMAwrite` return `EUNDEV` for every drive
(`tos-api/src/xbios/mod.rs:86@FLOPRATE`; spec `docs/api/xbios/_floppy-stubs.md`);
`Protobt` is pure software and stays equal to EmuTOS.
EmuTOS answers `EUNDEV` only for a drive outside its floppy table
(`references/emutos/bios/floppy.c:1044-1045`); for drive A: and B: it
reads and sets the step rate and drive type (`references/emutos/bios/floppy.c:1047-1063`)
and runs the transfer functions against the drive.
**Observable difference:** `Floprate(0,-1)` and `Floprate(0,-4)` (cases in
`tosdump/cases/bios-r1.tsv`) and the transfer functions on drive A:/B:
answer `EUNDEV` instead of a rate, a drive type or a transfer result;
these cases count as ACCEPTED, and the floppy group needs no further
oracle cases. Reopen when USB floppy support is wanted (a new ticket and
an owner decision).

**XBIOS for absent Atari hardware: NVRAM, TT shifter, DSP** — owner
decision 2026-11-12 ("the same goes for DSP, TT shifter, NVMaccess", after
the floppy group above). The Pi has none of them, and NewTOS does not
emulate them: no DSP bit in `_SND` (ADR-012 and its amendment 2026-11-12;
`_VDO` announces a Falcon video description only, "XBIOS Falcon video" below). Each of these calls takes
the dispatcher's catch-all arm and returns its own function number
(`tos-api/src/xbios/mod.rs:162@other`):
`NVMaccess` (0x2E) answers `0x2E`, which is also what EmuTOS returns on a
machine without an NVRAM chip (`references/emutos/bios/nvram.c:161-162`,
ADR-012, TASK/XBIOS10); the TT-shifter calls `EsetShift` ... `EsetSmear`
(0x50-0x57) answer 0x50-0x57; the DSP calls (0x60-0x7F) are unimplemented
slots below the last entry 0x8D (TASK/SND05) and answer their number. EmuTOS on the tt and falcontc profiles runs
the real NVRAM, TT-shifter and DSP code
(`references/emutos/bios/nvram.c:155-214`, `references/emutos/bios/xbios.c:917-956`,
`references/emutos/bios/xbios.c:1004-1062`).
**Observable difference:** against those profiles, every NVRAM, TT-shifter
and DSP case differs (e.g. `NVMaccess` in `tosdump/cases/bios-r1.tsv`);
these cases count as ACCEPTED, and the three groups need no further oracle
cases. Reopen when a port needs one of them (a new ticket and an owner
decision).

**XBIOS Falcon video: `VsetMode(-1)`, `VgetMonitor`, `VgetSize`, `VgetRGB` describe the Pi screen;
`VsetMode(mode)` and `Vfixmode` do not switch modes** — owner decisions 2026-11-12 and 2026-11-18
([XBIOS22](../TASK/XBIOS22.md)); ADR-017 (no run-time mode switch: the mode is `config.txt`'s), ADR-012
amendment 2026-11-18 (`_VDO` = `VDO_FALCON`). Specs `docs/api/xbios/58-vsetmode.md`,
`docs/api/xbios/59-vgetmonitor.md`, `docs/api/xbios/5b-vgetsize.md`, `docs/api/xbios/5e-vgetrgb.md`; code
`tos-api/src/xbios/screen.rs:455@vsetmode`, `:464@vgetmonitor`, `:482@vgetsize`, `:533@vgetrgb`.
NewTOS claims a Falcon *video description*: `VsetMode(-1)` answers `0x001C` (`VGA|80COL|TRUECOLOR`, case 211
EQUAL on `falcontc`), `VgetMonitor` 2 (`MON_VGA`, case 212 EQUAL), `VgetRGB` the 16-entry Falcon default table
(case 214 EQUAL), with `-1` for a bad range as EmuTOS (`references/emutos/bios/videl.c:872-879`). Against the `tt`
profile (no Videl, function numbers) these cases differ: ACCEPTED, NewTOS claims the Falcon.

* **`VsetMode(mode != -1)` and `Vfixmode` (0x5F) answer their function number** (`0x58`, `0x5F`), the dispatcher's
  catch-all (`tos-api/src/xbios/mod.rs:162@other`). EmuTOS fixes the word up for the monitor, programs the Videl
  and returns the old mode (`references/emutos/bios/videl.c:619-659,917-956`). A switch would need `config.txt`
  (ADR-017). **Observable difference:** case 215 `Vfixmode(0x1C)` answers `0x5F` against the oracle's `0x1C`
  (falcontc; tt `-32`): ACCEPTED. A program that sets a mode gets `0x58` back (not the old word), the screen
  stays as it was, and the next `VsetMode(-1)` still answers `0x001C`. TeraDesk changes the mode through
  `shel_write(SHW_RESCHNG, mode, 1)` (`sdk/overlays/teradesk/video.c:407-408@shel_write`), not through `VsetMode`:
  NewTOS records the request and restarts the AES but never switches (`tos-api/src/aes/shell.rs:484-492@SHW_RESCHNG`),
  so TeraDesk offers Falcon modes it cannot honour and, after the restart, reads `0x001C` again.
* **`VgetSize(mode)` answers the size of the current screen, whatever `mode` says** (option B1): one 32-bpp
  screen as `Physbase` shows it, stride padding included (`ScreenInfo::size_bytes`, 8 294 400 bytes at
  1920x1080, 1 228 800 at the QEMU 640x480); before a framebuffer is up the function number `0x5B`. EmuTOS
  computes the bytes of the named Falcon mode from its Videl tables (`references/emutos/bios/videl.c:724-757`).
  **Observable difference:** case 213 `VgetSize(0x1C)` answers the screen size against the oracle's `614400`
  (falcontc): ACCEPTED, no Falcon mode word can describe the real screen. A program that sizes a buffer for a
  Falcon mode it intends to set gets the (larger) current-screen size.
* **`Getrez` (0x04) answers `ST_HIGH` (2)** (ADR-017 Revision 3, owner decision 2026-11-12,
  [XBIOS23](../TASK/XBIOS23.md); spec `docs/api/xbios/04-getrez.md`): EmuTOS's answer for every Videl mode word
  without `VIDEL_COMPAT`, such as `0x001C` (`references/emutos/bios/screen.c:948-987`), so case 87 is expected EQUAL
  on `falcontc`. **Observable difference:** against `tt` (TT shifter, `TT_MEDIUM` 4) case 87 differs: ACCEPTED,
  NewTOS claims the Falcon. A program written for ST codes reads "640x400 monochrome", as on a Falcon in
  truecolor; depth and geometry come from VDI `vq_extnd` / `DEV_TAB` and `Physbase`.
* **At the 32-plane setting (`vdiplanes=32`, ADR-038 point 9) every answer above is the same** (`VsetMode(-1)`
  `0x001C`, `Getrez` 2, `VgetSize` the 32-bpp screen, `VgetMonitor` 2, `VgetRGB` the Falcon table): none of the calls
  reads the VDI depth. The mode word then says 16-bit truecolor beside a 32-plane VDI; the note is in "The VDI device
  depth: 16 planes by default, 32 planes by a boot setting" below.
* **Not covered:** `Vsetsync` (0x5A), `VsetMask` (0x5C), `VsetRGB` (0x5D) answer their function number (outside
  the owner's scope); without `VsetRGB` the `VgetRGB` table is constant. `VgetMonitor`, `VsetMode(-1)` and
  `VgetRGB` answer the same with or without a framebuffer. Index of the differences by trigger:
  `docs/DEVIATIONS.md` ("XBIOS, keyboard, system variables").

**The VDI device depth: 16 planes by default, 32 planes by a boot setting** — owner decision 2026-11-18
([V61](../TASK/V61.md), option C), ADR-038 (points 3-9 here; point 2 is the selector, 10 the AES, 11 the kernels), slices
V62-V67 (landed) and V68 (the XBIOS words and this text). Two depths, one default: at 16 planes (no argument, or
`vdiplanes=16`) everything in this file stands and EmuTOS decides every pixel; at 32 planes (`vdiplanes=32` in
`cmdline.txt`, read once at boot, never changed by a program: ADR-038 point 2, `kernel/src/bootargs.rs:158@VDIPLANES`,
`kernel/src/lib.rs:1376@apply_vdi_planes`) EmuTOS has no path (`references/emutos/vdi/vdi_defs.h:22`), so ADR-038 is
the contract (ADR-038 point 12, amending ADR-035 point 1). "Contract" below means what a program observes at the 32
setting; the oracle cannot decide it, a tosdump table at 32 planes is labelled "NewTOS contract", never "oracle"
(ADR-038 point 13). Specs: `docs/api/vdi/workstation/100-v_opnvwk.md` ("32-plane setting"),
`docs/api/vdi/raster/_raster.md` (the four "32-plane setting" sections), `docs/api/vdi/eddi-vq_scrninfo-32.md`,
`docs/api/bios/_vt52-32plane.md`, `docs/api/xbios/58-vsetmode.md`, `5b-vgetsize.md`, `04-getrez.md`. Per point, **whose**
contract it is: *EmuTOS rule generalised* (EmuTOS's formula or behaviour with the depth as a parameter; the rule is
cited) or *NewTOS own design* (no EmuTOS value exists; an ADR choice, a plausibility witness at most).

| ADR-038 point | What a program sees at 32 planes | Whose contract |
|---|---|---|
| 3 workstation answers | `vq_extnd(1)` `INTOUT[4]` = 32; `DEV_TAB[13]` = 256 and `[35]` = 1; `DEV_TAB[39]` = 0; `ap_planes` = 32; the 256 pens and the `planes > 8` truecolor gates stay | EmuTOS rule generalised: `INQ_TAB[4] = v_planes`, the `[13]`/`[35]` formulas (`references/emutos/vdi/vdi_control.c:206-210`), `ap_planes = gl_nplanes` (`references/emutos/aes/gemsuper.c:97`), `TRUECOLOR_MODE = v_planes > 8` (`references/emutos/vdi/vdi_defs.h:22`) |
| 3 video lookup table | `INQ_TAB[5]` = 0 (EmuTOS writes 0 only `== 16`, so a literal copy would say 1, "table present") | NewTOS own design (fVDI writes 0 for every depth, `references/fvdi/fvdi/drivers/aranym/spec.c:389`, a witness) |
| 4 device pixel | one 32-bit `0xXXRRGGBB`, 8 bits per gun, equal to the store word; the X byte is unused: pens write 0, reads mask it, `v_clrwk` may leave `0xFF` there; a cleared screen reads as the white pen | NewTOS own design (owner choice O1); the read mask generalises EmuTOS's overlay-bit mask (`references/emutos/vdi/vdi_fill.c:702-709,755`) |
| 4 pens | 8 bits per gun: pen to pixel `q = (c * 255 + 500) / 1000`; `vq_color` returns the last request or, for "actual", `(q * 1000 + 127) / 255` | EmuTOS rule generalised to 8 bits (`references/emutos/vdi/vdi_col.c:586-616,800-805,821-826`); the 8-bit constants are inferred, fVDI a witness (owner choice O2) |
| 5 memory MFDB | `fd_stand = 0`, `fd_nplanes = 32`, one native-endian 32-bit pixel per position, a row of `fd_wdwidth * 16` pixels; `vro_cpyfm`/`vrt_cpyfm` accept it, logic ops are bitwise on all 32 bits | NewTOS own design for the form; the cap `plane_ct <= 16` (`references/emutos/vdi/vdi_raster.c:962-966`) and the bitwise ops generalised |
| 5 **refused 16-plane memory form** | a memory MFDB of 16 planes (indeed of 9..31) is **refused**: a silent no-op, no error value, the destination, `INTOUT` and `PTSOUT` untouched. A program hardwired to 16-plane forms runs at the default setting or gets a patch | EmuTOS's own no-op for a plane count it does not support (`references/emutos/vdi/vdi_raster.c:1352-1361,1384-1385`) generalised; which counts are refused is NewTOS's choice (owner choice O5; 9..31 inferred in `_raster.md`, V65) |
| 6 `vr_trnfm`, standard form | 32 planes, plane-sequential, plane `p` holds bit `31 - p` of the pixel, in place through a scratch buffer, a failed allocation silent | EmuTOS rule generalised (`vr_trnfm16`, `references/emutos/vdi/vdi_raster.c:190-258`, 32 for 16) |
| 7 `v_get_pixel` | `INTOUT[0]` = high word, `INTOUT[1]` = low word of the 24-bit pixel (X masked); at 16 planes `INTOUT[0] = 0`, `INTOUT[1]` = the word, so both settings order the words alike | NewTOS own design, shape widened from EmuTOS's (`references/emutos/vdi/vdi_fill.c:1104-1110`; owner choice O3) |
| 8 `vq_scrninfo` / `EdDI` | the 273-word table of the EdDI item above (point 5 there); the `EdDI` cookie is the same marker | NewTOS own design: structure from the existing table, values from the NVDI statement and fVDI's row as witnesses (`docs/api/vdi/eddi-vq_scrninfo-32.md`); EmuTOS has no EdDI |
| 9 XBIOS and cookies | `VsetMode(-1)` = `0x001C`, `Getrez` = 2, `VgetSize` the 32-bpp screen bytes, `VgetMonitor` 2, `VgetRGB`, `_VDO`, `_MCH`: **the same at both settings**; see the note below | EmuTOS rule (the answers of the Falcon-truecolor profile, "XBIOS Falcon video" above, ADR-017 Revision 3), kept unchanged by owner choice O4 |

**The mode word and the plane count disagree at 32 planes.** `VsetMode(-1)` answers `0x001C` in both settings
(`tos-api/src/xbios/screen.rs:455@vsetmode`, `:442@FALCON_MODE_WORD`): bits 2-0 = 4, `VIDEL_TRUECOLOR`, "65536 colours"
(`references/emutos/include/biosdefs.h:146-158`). The Falcon word has no 32-bit value and no source defines another, so
with `vdiplanes=32` the word says 16-bit truecolor while the VDI has 32 planes (ADR-038 point 9). `Getrez` (2) and
`VgetSize` carry no depth either. **A program that needs the depth reads `vq_extnd(1)` `INTOUT[4]` (32) or
`vq_scrninfo` (`[2]` = 32, colours `[3]:[4]`, the bit tables), never the mode word**; a program that trusts the word
and writes 16-bit pixels into `Physbase` memory is wrong at either setting, because the memory is a 32-bpp store (row
"A program writes the screen memory" in `docs/DEVIATIONS.md`). Specs: `docs/api/xbios/58-vsetmode.md`,
`5b-vgetsize.md`, `04-getrez.md` ("At the 32-plane setting").

Observable differences at 32 planes beyond the table, each indexed by trigger in `docs/DEVIATIONS.md` ("VDI at
32 planes"): the mode word beside the plane count; a 16-plane memory form refused; `PRESENT.NAP` builds its memory
forms at the screen's depth (`sdk/apps/present/present.c:643,1148@fd_nplanes`, TASK/V69) and keeps 16-bit colour quality
at 32 planes. At 16 planes none of these exists. The gate for 32-plane behaviour is the host tests of V62-V68, not the oracle:
`tos-api/tests/vdi_v62_planes_setting.rs`, `vdi_v63_device_pixel.rs`, `vdi_v64_pens.rs`, `vdi_v65_memory_forms.rs`,
`vdi_v66_scrninfo32.rs`, `aes_v67_cicon32.rs`, `vt52_console_32.rs`, `vt52_console_32_default_palette.rs` and
`xbios_v68_planes_setting.rs` (shared helpers in `tos-api/tests/vdi_planes32_common/`); and on the running system the
two 32-plane tosdump tables `tosdump/cases/vdi-raster32.tsv` and `vdi-raster-screen32.tsv` with `vdi-a131-palette.tsv`, run
with `cargo xtask tosdump ... --bootargs vdiplanes=32` and checked case by case against these values by
`tosdump/host/contract32-check.py` -- a NewTOS-contract check, never an oracle comparison (TASK/V69;
`docs/TOS-REFERENCE-DUMPER.md`, "The 32-plane setting").

**XBIOS DMA sound 0x80-0x8D** — TASK/SND05, owner decisions TASK/SND01
(2026-11-12: Q-N2 option D, Q-N3, Q-N4a-c, Q-N5, Q-N6) and 2026-11-17 (the
five rules of the implementation step, "passt"). Spec
`docs/api/xbios/_dmasound-group.md` (§9, §11); code
`tos-api/src/xbios/sound.rs:472@dispatch`, backend
`kernel/src/drivers/bcm2711/pwm_audio.rs:203@init`. Index of the differences
by trigger: `docs/DEVIATIONS.md` ("XBIOS DMA sound").

* **Without a sound backend** (QEMU `raspi4b`, `aarch64-virt`, a Pi whose
  firmware reports no PWM clock) every call answers its function number and
  `_SND` is absent — EmuTOS on a machine without a DMA sound chip
  (`references/emutos/bios/dmasound.c:122-126`). Both oracle profiles have the
  chip, so the inquiry cases `tosdump/cases/bios-r1.tsv:230-235@Soundcmd`
  differ there: ACCEPTED (no sound hardware on that machine; measured
  `measurements/measurement-2026-11-12-xbios-full/RUNINFO.TXT`).
* **With a sound backend** (the Pi 4 jack, `_SND` = `0x14`, cookie row 49
  above) the group answers as EmuTOS' **Falcon branch**; the target column is
  the oracle's `falcontc` profile. The boot state is
  `falcon_dmasound_init`'s (spec §5), so the inquiries `bios-r1` 230-234 are
  expected equal to `falcontc` and differ from `tt` (STe branch, e.g.
  `Soundcmd(6,-1)` `3` against `0`): the `tt` differences are ACCEPTED,
  NewTOS claims the Falcon. Not measured yet: no tosdump run on a Pi with the
  backend.
* **`Locksnd`/`Unlocksnd`: EQUAL** (`1`/`SNDLOCKED`, `0`/`SNDNOTLOCK`). The
  lock is advisory as in EmuTOS: no other call reads it, and it is not
  released when the locking process terminates (EmuTOS has no such step
  either, spec §3/0x80, §9.7).
* **Recording** (spec §9.4): `Setbuffer(SR_RECORD, …)` and `Buffoper` with
  `SB_REC_ENA`/`SB_REC_RPT` answer `EBADRQ` (the Falcon: `0`); the record
  pointer of `Buffptr` reads `0`. `Settracks(·, rec)` and
  `Soundcmd(ADCINPUT, …)` store their value and answer as on the Falcon, no
  error (owner decision 2026-11-17).
* **DSP connector** (spec §9.5): `Dsptristate` and `Gpio` answer `EBADRQ`
  (the Falcon: `0`, resp. the port bits) — EmuTOS' answer without a Falcon.
* **Frame-end interrupt** (spec §9.1, option D): `Setinterrupt` stores the
  request and answers as on the Falcon (S1); nothing is ever raised. A
  request with a cause records the MFP vector the frame end would use
  (`Hook::Vector(0x4D)` for Timer A, `0x4F` for GPIP7) and warns once per
  process (ADR-031). Programs poll `Buffoper(-1)` (bit 0 drops at the end of
  a single-shot frame, S3) and `Buffptr` (S4, the `falcontc` model).
* **`Buffptr`** (spec §9.2, Q-N3): the native `SndBufPtr` — `play` and
  `record` as 64-bit values at offsets 0 and 8 of the 32-byte LP64 structure,
  `reserve1`/`reserve2` untouched; addresses are not cut to 24 bits. An
  unwritable `ptr` ends the caller through the crash path. `bios-r1` 235
  compares 16 bytes and differs in layout from the oracle's two `LONG`s:
  ACCEPTED.
* **`Soundcmd(9, …)` is a NewTOS extension** (spec §9.3.1, Q-N4a-c): the
  byte order of 16-bit samples. `Soundcmd(9, -1)` answers `0x05` (signed,
  big-endian; the default) or `0x09` (little-endian) on NewTOS and `0` on
  the oracle. `Soundcmd(9, 0x08)` stores and returns `0x09`: the signed bit
  is always set (owner decision 2026-11-17). Latched per frame at
  `Setbuffer`; reset to big-endian when the setting process terminates.
  Not announced by `_SND` (that would be `SND_EXT`).
* **Rates** (spec §9.6, Q-N6): no resampling; the PWM range is
  `round(clk_pwm / f)` from the measured PWM clock, so the rate is the
  nearest the PWM divider hits. The prescales invalid for the CODEC (6, 8,
  10, 12-15) play at `25 175 000 / (256 (p + 1))` Hz, `Devconnect` `clk` 2
  (32 MHz) counts on the same 25.175 MHz formula, `clk` 1 (external) stores
  the prescale and leaves the rate as it is (owner decision 2026-11-17).
* **Sample mode** (8/16 bit, mono/stereo) is latched per pass at the start of
  the pass (owner decision 2026-11-17); the byte order per frame at
  `Setbuffer` (Q-N4c).
* **`Sndstatus`** answers `0` (owner decision 2026-11-17): the PWM path has
  no CODEC status (clipping, clock error) to report. `Sndstatus(1)` zeroes
  the attenuation and leaves playback, the interrupt request and the mode
  registers, as EmuTOS does on the oracle (spec §3/0x8C, O4). The oracle
  answers `0` too (Hatari keeps `codec_status` at 0, spec §9.1.6).
* **Not applied to the output:** attenuation and gain (`Soundcmd` 0-3) are
  stored and read back; the connection matrix (`Devconnect` routing) is not
  modelled, DMA playback always reaches the jack; the track count and the
  monitor track are stored, the buffer is read as one `L R` track. Rows in
  `docs/DEVIATIONS.md`.

**XBIOS PSG calls 0x1C, 0x1D, 0x1E, 0x20, the bell and the key click** —
TASK/SND06, owner decisions 2026-11-27 (options A + E, O1-O8), ADR-012
amendment 2026-11-27. Spec `docs/api/xbios/_psg-group.md`; code
`tos-api/src/xbios/psg.rs:307@giaccess`. Measured against the oracle by the
permanent probe `tosdump/probes/psprobe.c`
(`measurements/measurement-2026-11-27-snd06/RUNINFO.TXT`). Index of the
differences by trigger: `docs/DEVIATIONS.md` ("XBIOS PSG calls").

* **Conforms (EQUAL to the Falcon-TC oracle, probe parts A-F):** a 16-byte
  register image — the boot values, a write returning the written byte, a
  later read returning the bits the chip keeps, the ignored high byte of
  `data` and bits 4..6 of `reg`; `Ongibit`/`Offgibit` on port A; the
  `Dosound` pointer, query and `NULL`; the 50 Hz interpreter with its delays,
  ramps, `sndtmp`, the register-7 mixer mask, dropped register numbers
  16..0x7F, the in-place read of the table; the bell's script, image and
  cut-off of a running script; `conterm` bits 2 and 0. `bios-r1` 128 and 132
  are EQUAL on both profiles, 129 on Falcon-TC.
* **Differs, sanctioned:** port A boots as `0x27` (TT: `0xA7`, `_MCH`; O6);
  `Dosound` with `0x80000000..0xFFFFFFFE` installs a pointer (O3); a script
  outside the pools or past a 1 024-byte step ends (O2); late 50 Hz steps are
  credited, 16 per interrupt at most (O7); `_SND` keeps `SND_PSG` clear (O5);
  the port bits drive nothing.
* **Not served:** no chip tone is rendered from a register or a script (a
  later decision, option B); `$FFFF8800` stays unmapped (programs that write
  the chip directly belong to the m68k emulator after 1.0); `bell_hook` and
  `kcl_hook` are not called (ADR-031).
* **NewTOS's own:** the bell and click tones (D4 above): waveform, pitch,
  length and level, summed into the jack's output with saturation also while
  DMA sound plays; silent without a sound backend.

## EmuTOS is the reference, not the template

CLAUDE.md Rule 1 says EmuTOS source *is* the spec. Through this charter that
means: EmuTOS defines **what a call must do** (the behaviour to match), not
**how NewTOS must build it**. We extract the *contract* from EmuTOS into
`docs/api/`; we then implement it cleanly. We do **not** port EmuTOS C, copy
its internal structures, or mirror its control flow where the result is
unobservable. ("Port `desk/`" wording in older plans means "reimplement the
`desk/` *behaviour*", not "translate the C".)

## System variables — compatible how

TOS exposes global variables at fixed low-memory addresses (`$420`, `$44E`,
`$4BA`, the cookie-jar pointer at `$5A0`, …). NewTOS keeps them
**compatible in value and semantics**; how they are *reached* depends on the
kind of caller:

- **Freshly-written native AArch64 source** reads them through the header
  accessors / BIOS calls (e.g. `Getbpb`, `Drvmap`, cookie-jar lookup,
  `Ssystem`). Same names, same values, same semantics.
- **1:1-compiled TOS ports** (ADR-019) contain the *classic* raw idiom
  (`*(LONG*)0x4F2`, the `$5A0` cookie-scan, `Setexc($5A0/4,-1)`). **B1
  (2026-07-24, commit `3d1c1fe`) populates the classic low-memory sysvars +
  OSHEADER + `$5A0` per-process at their real addresses in each app's EL0 VA**,
  so these raw accesses work — see `docs/analysis/bios-audit/b1-lowmem-feasibility.md`.
  Since MEM12 (2026-10-27) a raw **write** works as on TOS only inside
  `Super()`/`Supexec` (the super state, "Page 0 is read-only outside the
  super state" above); reads work always.
- **m68k binaries** (Phase 10 emulator) get the variables at their real
  addresses too: the emulator maps the low-memory region, so direct pokes work.

Which variables are served, which are absent by decision and which are not
provided yet is the per-variable table in `docs/api/bios/_sysvars-contract.md`.
A program reading a variable that is not provided sees 0. Where a served cell still differs from EmuTOS (owner decisions of
2026-11-20, TASK/BIOS20, spec `docs/api/bios/_sysvars-counters-contract.md`
sections 5-13; the triggers are rows of `docs/DEVIATIONS.md`):

- **Per process.** Every process has its own page 0, so a write to a cell
  (`_vblsem`, a `vblqueue` slot, `_v_bas_ad`) is seen by that process only, and
  the live counters `_hz_200`, `_frclock`, `_vbclock` are written into the
  running process's copy only: by the 200 Hz tick, by `Vsync` before it returns
  and whenever a process gets the CPU. A program that polls `_frclock` without
  `Vsync` sees a frame boundary up to 5 ms late. Both frame counters follow the
  60 Hz frame clock `Vsync` waits on, on every board (owner decision C1), and
  start at 0 at boot; EmuTOS counts the VBL of the video mode, measured on the
  oracle 60.0 Hz on tt and about 50.5 Hz on falcontc (probe C09b,
  `measurements/measurement-2026-11-20-bios20-test/RUNINFO.TXT`). `_vbclock` is
  `_frclock` minus the frames the process ran with its `_vblsem` at or below 0
  (a process that was away loses nothing), so it equals `_frclock` while
  `_vblsem` stays 1, where EmuTOS has an offset from its boot.
- **`_vblsem`** (`$452`) is a kernel input (`docs/api/_super-state.md` S10):
  at or below 0 in the running process `_vbclock` stops and the kernel's mouse
  draw (`vb_draw`) is skipped, as the EmuTOS VBL skips its body; NewTOS has no
  other VBL work to stop.
- **`_v_bas_ad`** (`$44E`) always holds the address `Logbase` answers, but the
  screen is mapped into a process only when it calls `Logbase` or `Physbase`:
  a dereference before that ends the program with a bus error. A write to the
  cell does not move the draw target (`Setscreen` does).
- **`_vblqueue`** (`$456`) points at eight slots that read 0, slot 0 included
  (EmuTOS: `vb_draw` after the VDI is up); a routine a program enters there is
  never called and warns once (ADR-031 amendment of 2026-11-20).
- **`_themd`** (`$48E`) holds the first memory descriptor as `Getmpb` fills it
  at load; read by a running program the oracle shows the same field classes
  on tt, on falcontc a length other than `memtop - membot` (probe C12,
  `measurements/measurement-2026-11-20-bios20-test/RUNINFO.TXT`); **`_dskbufp`** (`$4C6`) points at a
  3072-byte buffer of the process's own, which no NewTOS code uses;
  **`_hdv_init`**, **`_dump_vec`**, **`_aux_stat`**, **`_aux_vec`** hold the
  `ret` stub and **`_hdv_boot`** a stub that returns 4; none is called.
  **`_pun_ptr`** stays 0 (no AHDI table; TASK/BIOS18.md).

**Corrected 2026-07-24 (B1):** an earlier version of this section claimed
native code never uses raw low-memory addresses ("not via a raw `*(LONG*)0x4BA`")
and framed a strict two-world split (native → API only, m68k → low memory).
ADR-019 (1:1-compiled ports) + the TeraDesk `$4F2` boot crash refuted that:
native EL0 ports *do* hit the classic addresses, so NewTOS now provides them
per-process (B1). The kernel-struct-behind-BIOS-calls path (Phase-03 R3) remains
the source of truth and the idiom for freshly-written source.

## LONG results in `x0`: sign-extended

A TOS LONG result arrives in `x0` as a **sign-extended `i64`**
(`tos-api/src/trap.rs:6@TrapArgs`; the one normal write of `x0` is
`kernel/src/arch/aarch64/exceptions.rs:758@result`); pointers are full 64
bit and lie below 2 GiB. This is the m68k `D0` read as a signed LONG. Known
deviation, with its fix ticket (user 2026-10-28;
`docs/analysis/abi-assumptions-check-2026-10-28.md` §1): the pointer form of
`Getcookie()` zero-extends
in the SDK (TASK/SDK06.md). The `Pexec` child exit code is zero-extended on
purpose, as in EmuTOS (`references/emutos/bdos/proc.c:601`, `:616`). `Gettime`
sign-extends since TASK/XBIOS09.md (`tos-api/src/xbios/mod.rs:124@GETTIME`),
`Rsconf` since TASK/XBIOS06.md (`tos-api/src/xbios/system.rs:286@old`:
`0xFFFFFFFF_88018100` after power-up; its `-2` query is a `UBYTE`,
zero-extended).

## Native vs m68k struct variants

A struct's *fields and semantics* are contract; its *pointer width* follows
the ABI of the caller. NewTOS structs therefore exist in two faithful
layouts:

- **Native AArch64**: 64-bit pointers (e.g. `OBJECT` is 32 bytes with a
  64-bit `ob_spec`; `TEDINFO`/`ICONBLK`/`BITBLK` use 64-bit pointers). C
  source recompiled for NewTOS sees these via the NewTOS headers.
- **m68k**: the original 24/32-bit layout, seen by emulated binaries; the
  marshaling shim (Phase 10) translates between the two.

Both expose the **same fields with the same meaning**. The width difference
is an ABI detail the header set hides from source.

**The named exception: `AESGLOBAL` stays m68k-narrow on every ABI** — decision
of 2026-09-13 (`d8471c90`), recorded here 2026-10-26, moved from the STATUS log.
It keeps the layout of `references/emutos/aes/gemrslib.h:15-27`: 30 bytes /
15 WORDs, every `LONG` and pointer field **4 bytes**, also for an LP64 caller.
The reason is that this one structure is addressed two ways at once — by byte
offset *and* by WORD index (`AP_VERSION`..`AP_4RESV`,
`include/aesdefs.h:147-157`; every GEM program declares `short aes_global[]`).
Eight-byte pointers would move `ap_rsclen` off `global[9]` and `ap_planes` off
`global[10]`, keeping one half of the contract by breaking the other. `appl_init`
therefore writes `ap_private` as 4 bytes at byte 6 and leaves `ap_ptree`
(bytes 10..13) alone (`tos-api/src/aes/appl.rs`, module note "ABI note" and
`write`), and the SDK's gemlib overlay reads `_AESappglobal`/`_AESrscfile`/
`_AESrscmem` as 4-byte fields at offsets 6/10/14, with `_AESrscfile_set`/
`_AESrscmem_set` instead of assignable lvalues (`sdk/gemlib/overlay/gem.h`).
A 4-byte pointer suffices because every user address is below 2 GiB (VA = PA,
`docs/MEMORY.md` ADR-028). `OBJECT` has no index contract and keeps following
the caller's width. Test `tos-api/tests/aes_global_layout.rs` checks every byte
after `appl_init`; run `measurements/measurement-2026-09-13-aesglobal/`.

### A `LONG` inside `AESGLOBAL`, and `ap_planes` (TOOL79)

**A `LONG` or pointer field of `AESGLOBAL` is one 32-bit access in the
machine's own byte order**, not a pair of WORDs in a fixed order. EmuTOS
declares the fields as C `LONG`/pointer members
(`references/emutos/aes/gemrslib.h:19-26`), writes them by plain assignment
(`references/emutos/aes/gemsuper.c:96-98`) and names the WORD view of each as
`ULONG_AT(&global[n])` (`references/emutos/include/aesdefs.h:151-157`,
`references/emutos/include/portab.h:216`). So on the big-endian m68k
`global[n]` holds bits 16..31 and `global[n+1]` bits 0..15; on little-endian
AArch64 `global[n]` holds bits 0..15. The contract is the value read back as a
`LONG` at byte 2n. NewTOS conforms (`tos-api/src/aes/appl.rs:170@ap_private`;
gemlib's LP64 reader is a 32-bit access,
`sdk/gemlib/overlay/gem.h:92@_AESappglobal_p`). A program that reads
`global[3]` or `global[4]` alone as half of the `LONG` sees the other half than
on the m68k (inferred: follows from the byte order; no such program is named).

*Comparison:* the two WORDs are put back together by the word order in the
dump header and compared as one `LONG`. Example `ap_private`: oracle
`0x0000, 0x1143` and NewTOS `0x1143, 0x0000` are both `0x00001143`
(`docs/audits/2026-12-21-legacy02-part-b.md`, LEGACY02B-001): EQUAL.

**`ap_planes` (`global[10]`) is a device parameter, not a value to match.**
EmuTOS copies the plane count its own VDI reports for the screen:
`ap_planes = gl_nplanes` (`references/emutos/aes/gemsuper.c:97`),
`gl_nplanes = gsx_nplanes()` (`references/emutos/aes/gemgraf.c:395`), which is
`intout[4]` of `vq_extnd(1)` (`references/emutos/aes/gemgsxif.c:497-500`). What
must match is that rule (`ap_planes` = `vq_extnd(1)` `INTOUT[4]` of the same
machine), not the number: 4 on the oracle's TT profile, 16 or 32 on NewTOS
(ADR-038). A comparison therefore does not diff the two numbers. The
tosdump form of both rules: `docs/TOS-REFERENCE-DUMPER.md`, "The AESGLOBAL
cells".

## The audit rubric — how to cross-check a spec or plan

For every `docs/api/*.md` entry, phase plan, or piece of code, check:

1. **Contract captured?** Are the fixed items (IDs, ABI, codes, struct
   layout, observable behaviour, variable values) stated correctly and
   completely?
2. **No internals smuggled in as contract?** Does it present an EmuTOS
   *implementation detail* (internal struct, algorithm, buffer trick) as if
   a program depended on it? → mark it **free**, don't bind ourselves to it.
3. **Observable vs internal separated?** Is it clear which parts must match
   and which are NewTOS's choice?
4. **Port-drift?** Does the wording say "port/translate EmuTOS" where it
   should say "reimplement the behaviour / contract"?
5. **Both worlds?** Where relevant, does it hold for native *and* m68k
   callers without the API branching on caller type (ARCHITECTURE ABI rule)?

Findings feed back into the spec (`docs/api/`) and the phase plans; ADRs go
in [`MEMORY.md`](MEMORY.md).

## Sanctioned FreeMiNT/TOS4 extensions

NewTOS is a **superset** of strict TOS 1-3: where a later reference (TOS 4 /
FreeMiNT) lifted a restriction and real apps depend on it, NewTOS adopts the
superset behaviour — additively, never breaking a conforming TOS 1-3 program.
Each such divergence is recorded here with its reason and reference.

- **`Fattrib` (GEMDOS 0x43) on directories.** GET (`wrt == 0`) on a folder
  returns the folder's attribute byte with `FA_SUBDIR` (0x10) set, instead of
  TOS 1-3's `EFILNF`. Reason: cflib `path_exists` (used by QED's clipboard init
  and every FreeMiNT/cflib app) probes a directory with
  `Fattrib(path, 0, 0) >= 0 && (attr & FA_DIR)`. Matches FreeMiNT `sys_f_attrib`
  (`references/freemint/sys/dosdir.c:998-1002`). SET on a folder stays rejected
  (`EACCDN`) — stricter than FreeMiNT — so a directory entry is never mutated
  (the #38 corruption guard). Spec: `docs/api/gemdos/file/43-fattrib.md`.

  **Both spellings, with and without a trailing separator** (2026-09-12, Q07).
  cflib's `make_normalpath` appends a separator to every path before it probes
  (`sdk/cflib/cflib-21/fsnorm.c:85-92`), so the caller this extension exists for
  always asks `Fattrib("C:\CLIPBRD\", 0, 0)`. Until 2026-09-12 that spelling
  still answered `EFILNF` and the stated purpose of the deviation was not met.
  FreeMiNT answers it with the folder's attributes (`relpath2cookie` peels the
  empty component, `sys/filesys.c:986-1010`; `fatfs_lookup` resolves the empty
  name as `"."`, `sys/fatfs.c:5753-5764`). The lift is confined to `Fattrib`
  GET and to paths that name a **directory**: a trailing separator on a file
  keeps `EPTHNF` (FreeMiNT's ENOTDIR is the same `-34`), on a missing name keeps
  `EPTHNF`, and the bare drive root `"C:\"` keeps `EFILNF` — FreeMiNT would
  synthesize `FA_DIR` there, NewTOS deliberately does not, and that remains an
  open question rather than a decided one. `Fsfirst`, `Fopen` and `Dcreate` on a
  path ending in a separator are **unchanged** and stay EmuTOS-faithful
  (measured identical on EmuTOS 1.4 and Atari TOS 3.06).

## Deferred optimisations (Phase 2)

Optimisations and modern extensions are **not built until the contract is
clean and verified**, and are kept here so they never blur the contract.
This section is a holding area for ideas — nothing in it changes observable
behaviour for a conforming TOS program.

- _(to be filled in — the user's optimisation ideas go here, each tagged
  with which free-implementation area it touches and confirmed not to alter
  the contract.)_

## Open points

- Inferred: a program that reads one WORD of an `AESGLOBAL` `LONG` sees the other half than on the m68k (no such program named).
- Out of scope: whether other statements of this file assume the m68k and NewTOS WORD order of a native `LONG` store coincide was not swept.

