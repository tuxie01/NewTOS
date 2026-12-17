# `Bioskeys` (XBIOS 0x18)

> Phase 00 spec (full-contract template). Source: EmuTOS @ `1a7484ab`.
> Verified against `bios/ikbd.c:136` (`bioskeys`).

> **Contract vs. reference** — see [`docs/COMPATIBILITY.md`](../../COMPATIBILITY.md).
> Contract: trap ID/ABI, `void` return, the "reset to power-up country
> defaults" behaviour. Reference: `current_keytbl` and the country tables.

## EmuTOS source

**Primary location:** `bios/ikbd.c:136` — `void bioskeys(void)`, slot 0x18
of `xbios_vecs[]` (`bios/xbios.c:1314`).

**Installed handler / vector:** (none) — direct table entry.

**Helpers called:**
- `bios/country.c:195-202` — `get_keytbl()` — return `keytables[j]`, the
  default `struct keytbl` of the keyboard the low byte of `cookie_akp`
  names (`get_kbd_index` → `get_current_country_input` →
  `get_country_record`, `bios/country.c:75-106`; an unknown code falls back
  to the OS-header default country, `:60-73`). `cookie_akp` is written once,
  at boot, by `detect_akp` (`bios/country.c:140-163`: OS-header country,
  overridden by the NVRAM keyboard byte); the cookie jar only receives a copy
  (`bios/machine.c:742`), so the table `get_keytbl` returns is fixed after
  boot — the **power-up** table.

**Headers / type definitions used:**
- `bios/ikbd.h:57-86` — `struct keytbl`.

**System variables / globals read:** `cookie_akp` (through `get_keytbl`) and
the compiled country keyboard tables (`keytables[]`).

**System variables / globals written:**
- `current_keytbl` — reset to `*get_keytbl()` (`bios/ikbd.c:138-139`).

**Build configuration affecting this function:**
- The compiled country tables and the OS-header country; with
  `CONF_WITH_NVRAM` the NVRAM keyboard byte (which tables `get_keytbl`
  returns).

---

## Source extraction summary

`Bioskeys` restores the keyboard translation tables to their power-up state.
It fetches the country-default `struct keytbl` from `get_keytbl()` and copies
it wholesale into `current_keytbl`, undoing any `Keytbl` (0x10) overrides —
including the alt/dead/features fields that `Keytbl` cannot set. There are no
arguments and no return value.

This is the inverse of `Keytbl`: `Keytbl` swaps individual tables in;
`Bioskeys` puts the whole default set back.

---

## Trap interface

- **Trap number:** 14 (XBIOS)
- **Function ID:** 0x18
- **Stack frame on entry (m68k):**
  ```
   0: function_id (word) = 0x0018
  ```
  No parameters (`Bioskeys()` = `xbios_v_v(24)`, `include/xbiosbind.h:42`).
- **Total parameter bytes:** 2.
- **Native (AArch64) ABI:** ID `0x18` in `x8`; no argument registers;
  declared **`void`**; for the value left in `x0` see "Return value".

  | m68k stack | AArch64 reg | Name | Type / size |
  |------------|-------------|------|-------------|
  | (none)     | —           | —    | —           |

---

## Inputs

None.

---

## Outputs

### Return value

- **Declared:** `void` (`bios/ikbd.c:136`, `bios/ikbd.h:116`).
- **What `d0` holds on the oracle:** the pointer `get_keytbl()` returned —
  the address of the country-default `struct keytbl` in ROM. The pinned
  build (`m68k-atari-mint-objdump -dr
  references/emutos-oracle/1a7484ab/obj/ikbd.o`, `_bioskeys`) is
  `jsr _get_keytbl; moveal %d0,%a0`, eight moves through `%a0`, `rts` —
  `d0` is not touched after the call. Measured on EmuTOS TT and Falcon:
  `0x00E06E8C` (audit probe K07/K11,
  `measurements/measurement-2026-10-28-xbios-chardev-audit/runs/PROBE-EMUTOS-tt/XCPROBE.LOG`).
  A program cannot rely on it (the function is `void`); a tosdump case
  compares it at most as a pointer (`IGNORE` or a pointer class).
- **Properties of that pointer (read from the source; the measured ones are
  marked).**
  1. It is the address of a `const struct keytbl` inside the ROM image
     (`keytables[]`, `bios/ctables.h:57-74`; the structs are `static const`,
     e.g. `bios/keyb_de.h:96-105`), **not** of `current_keytbl`, which is a
     `static` in BSS (`bios/ikbd.c:120`). Measured: `Keytbl(-1,-1,-1)` =
     `0x000040AE`, `Bioskeys()` = `0x00E06E8C` on tt and falcontc (K01, K07,
     K11 of the audit logs
     `measurements/measurement-2026-10-28-xbios-chardev-audit/runs/PROBE-EMUTOS-tt/XCPROBE.LOG:74,83,89`
     and `measurements/measurement-2026-10-28-xbios-chardev-audit/runs/PROBE-EMUTOS-falcontc/XCPROBE.LOG:73,82,88`).
  2. It is **stable**: the struct is a ROM constant picked by `cookie_akp`,
     which `detect_akp` writes once at boot (`bios/country.c:140-163`), so
     every `Bioskeys()` returns the same address (measured: K07 = K11 =
     `0x00E06E8C`).
  3. It is **never changed by `Keytbl`**: `keytbl()` writes only
     `current_keytbl` (`bios/ikbd.c:124-133`); the default struct is `const`
     (inferred from the source, not measured: the audit probe re-read only
     `current_keytbl`).
  4. Right after `Bioskeys()` (and at power-up: `kbd_init` ends with
     `bioskeys()`, `bios/ikbd.c:1106`) `current_keytbl` is a member-by-member
     **copy** of it (`bios/ikbd.c:139`), so its three primary pointers, the
     three alt pointers, `dead` and `features` are **equal as pointer values**
     to the fields of the default struct. Measured for `norm`/`shft`/`caps`
     against the pointers read before any change: `K08 same_ptr=1
     unshift_is_n0=1 shift_is_s0=1 caps_is_c0=1`
     (`measurements/measurement-2026-10-28-xbios-chardev-audit/runs/PROBE-EMUTOS-tt/XCPROBE.LOG:84`).

### Side effects on global state

- `current_keytbl = *get_keytbl()` — all eight fields reset
  (`bios/ikbd.c:138-139`).

### Side effects on hardware

None (software table swap; the ISR picks up the new tables on the next key).

---

## Error conditions

| Condition | Source location | Returned value |
|-----------|-----------------|----------------|
| (no error return) | — | — |

---

## Verification criteria

- **Undoes `Keytbl`:** after `Keytbl(mytbl, -1, -1)` then `Bioskeys()`,
  `Keytbl(-1,-1,-1)->norm` equals the country default again (not `mytbl`);
  the same for `shft`/`caps`. Measured on the oracle (audit probe K04–K10,
  `measurements/measurement-2026-10-28-xbios-chardev-audit/runs/PROBE-EMUTOS-tt/XCPROBE.LOG`):
  `unshift_is_n0=1 shift_is_s0=1 caps_is_c0=1 unshift_is_my=0`, and the
  struct address `Keytbl` returns is unchanged (`same_ptr=1`).
- **Translation follows:** a key typed after `Bioskeys()` is translated with
  the default table again (oracle: `a` after `Keytbl(my_n)` = `0x001E004B`,
  after `Bioskeys()` = `0x001E0061`; input probe X02/X03,
  `measurements/measurement-2026-10-28-xbios-chardev-audit/runs/KEYS-EMUTOS-tt/XKPROBE.LOG`).
- **Undoes a NULL table:** after `Keytbl(NULL, -1, -1)` then `Bioskeys()`,
  `norm` is a valid table pointer again (XCKTNL,
  `measurements/measurement-2026-10-28-xbios-chardev-audit/runs/XCKTNL-EMUTOS-tt/XCKTNL.LOG`).
- **Resets all fields:** `alt*`/`dead`/`features` are restored to the country
  defaults, not just `norm`/`shft`/`caps`.

---

## Edge cases discovered in source

1. **Whole-struct reset.** `Bioskeys` overwrites all eight `struct keytbl`
   fields, so it also restores `altnorm/altshft/altcaps/dead/features` that
   `Keytbl` never touches (`bios/ikbd.c:138-139`).
2. **Country-dependent result.** The default tables come from the country
   chosen at boot (`get_keytbl` via `cookie_akp`), so the "power-up state"
   differs between a US and a German machine. Writing a different `_AKP`
   value into the cookie jar does not change it (the jar holds a copy,
   `bios/machine.c:742`).
3. **`d0` is a pointer.** Although `void`, the oracle leaves the address of
   the default `struct keytbl` in `d0` (see "Return value").

---

## Dependencies

### Requires (must be initialized / functional)

- The compiled country keyboard tables; `current_keytbl` storage.

### Used by

- Programs that installed a custom layout and want to restore the default on
  exit; the desktop.

---

## Related data structures

- `docs/api/xbios/_state.md §2` — `current_keytbl`.
- `docs/api/xbios/10-keytbl.md` — the per-table setter.

---

## Cross-references

### Atari Compendium

- Not present in `references/`. Cross-check deferred. (Documents "restore
  power-up keyboard tables".)

### Atari Profibuch

- Not present in `references/`. Cross-check deferred.

---

## Configuration / version notes

- The default tables depend on the compiled country / keyboard layout.

---

## NewTOS implementation notes

(Empty during Phase 00.)

**Wired since XBIOS02 (2026-10-29).** `tos-api/src/xbios/mod.rs:107@BIOSKEYS`
routes id `0x18` to `tos-api/src/xbios/keytbl.rs:269@bioskeys`:

1. The pointers `Keytbl` remembered for `norm`/`shft`/`caps` are dropped
   (`OVERRIDE`, `tos-api/src/xbios/keytbl.rs:103@OVERRIDE`), so the struct
   reports the area's own copies of the default tables again — EmuTOS'
   `current_keytbl = *get_keytbl()` overwrites the caller's pointers the same
   way.
2. The translator puts its power-up layout back
   (`Host::reset_key_tables`, `tos-api/src/host.rs:283@reset_key_tables`; on
   the kernel host `kernel/src/keymap.rs:264@restore_default`): all three
   primary tables and the AltGr arrays, so the keys typed afterwards are
   translated with the defaults, not only the reported struct. The source
   `Ssystem(S_NEWTOS_KEYBOARD)` reports goes back to the boot selection.
3. The default struct and the current struct are rewritten into the
   caller's address space as `Keytbl` does
   (`tos-api/src/xbios/keytbl.rs:291@publish`).

**Return value (XBIOS19, built 2026-12-17).** The address of NewTOS' default
struct, the default area at `0x9A0` of the caller's page 0
(`tos-api/src/bdos/process/loader.rs:2345@DEFAULT_KEYTBL_AREA_VA`); a kernel
static with no process running; 0 on a board without a keyboard translator,
as `Keytbl`. As on the oracle (`d0` = the ROM struct `0x00E06E8C`) it differs
from `Keytbl(-1,-1,-1)`, is stable, is not changed by `Keytbl`, and right
after `Bioskeys()` every table pointer of `Keytbl(-1,-1,-1)` equals the same
pointer of the default struct. Measured equal to the oracle (tt, falcontc) by
the permanent probe `tosdump/probes/bkprobe.c`, cases P1-P7, address values
excluded. Remaining differences: the address (page 0 instead of ROM; per
process, like `Keytbl`'s), and the default struct is writable in super state
(Q1 below).

### Built (XBIOS19, spec gate 2026-12-17, built 2026-12-17)

> The design of the spec gate, as built. Contract/internal split: the
> **contract** is the pointer relations of "Verification criteria / XBIOS19"
> below; the page-0 offset, the lazy write and the extra `Host` method are
> internals.

1. **A second image, the default `struct keytbl` with its six tables**, in the
   caller's address space (`tos-api/src/xbios/keytbl.rs:197@write_default`),
   laid out as the module doc of `tos-api/src/xbios/keytbl.rs` shows
   (`tos-api/src/xbios/keytbl.rs:90@OFF_ALTCAPS`: header `0x00..0x40`,
   `norm` `+0x40`, `shft` `+0xC0`, `caps` `+0x140`, `altnorm` `+0x1C0`,
   `altshft` `+0x1E8`, `altcaps` `+0x210`; size `KEYTBL_AREA_SIZE` `0x238`,
   `tos-api/src/bdos/process/loader.rs:1035@KEYTBL_AREA_SIZE`). It holds the
   **power-up layout** (`kernel/src/keymap.rs:210@DEFAULT`) and **ignores**
   `OVERRIDE`: its pointers always point at its own tables, `dead = 0`,
   `features = 0`. It does not change when a program installs tables.
2. **`Bioskeys` returns its address** (user VA while an EL0 process runs, a
   second `KernelArea` static, `KERNEL_DEFAULT_AREA`, otherwise;
   `tos-api/src/xbios/keytbl.rs:291@publish`). The reset work (drop
   `OVERRIDE`, `Host::reset_key_tables`) is unchanged. The return is `0` on a
   board without a translator, as `Keytbl`.
3. **The power-up tables as data:** `Host::default_key_tables`
   (`tos-api/src/host.rs:265@default_key_tables`; on the kernel host
   `kernel/src/keymap.rs:276@default_tables`) returns `DEFAULT` in the
   `KeyTables` shape; default `None`. It **replaces** `Host::key_tables` (the
   active layout), which the spec gate kept: with item 5 no struct points at a
   copy of the active layout any more, so nothing read it.
4. **Read-only.** Page 0 is EL0 read-only outside the super state
   (`tos-api/src/bdos/process/mmu.rs:769@set_page0_writable`,
   `docs/api/_super-state.md`); a user-state write ends the program, as for
   every system variable. Residual difference to ROM: in super state a
   program can write the image (question Q1); the next `Keytbl` or
   `Bioskeys` rewrites it.
5. **Pointer identity after `Bioskeys`** (question Q2). On the oracle
   `current_keytbl.norm == default->norm` right after `Bioskeys` (property 4
   above). `publish` writes the default image first, then the current struct,
   from `Keytbl` as well as from `Bioskeys`; every field of the current struct
   that is not an `OVERRIDE` points at the **default image's** table
   (`tos-api/src/xbios/keytbl.rs:163@write_header`). The current area keeps
   only the struct; the rest of `[0x768, 0x9A0)` stays reserved. That is
   right only if no layout differs from `DEFAULT` without an override:
   re-checked by a grep of `ACTIVE` in `kernel/src/keymap.rs` — written by
   `install_power_up` (`kernel/src/keymap.rs:248@install_power_up`, which
   writes `DEFAULT` too), `restore_default` (copies `DEFAULT`) and
   `set_table` (reached only through `Keytbl`, which records the override).
6. **Page-0 placement** (question Q1, option A):
   `DEFAULT_KEYTBL_AREA_VA = 0x9A0` (directly behind the current area
   `0x768 + 0x238`), size `0x238`, end `0xBD8`, with the asserts
   `>= KEYTBL_AREA_VA + KEYTBL_AREA_SIZE` and `<= RESERVED_LOW_END`
   (`tos-api/src/bdos/process/loader.rs:2345@DEFAULT_KEYTBL_AREA_VA`). The
   tail was re-checked for other users (grep of `page0_kva`,
   `current_page0_kva`, `page0_bytes` and of page-0 constants in
   `tos-api/` and `kernel/`): the product writes nothing there; only the
   unwired selftest `kernel/src/selftest_sleepwake_switch.rs` names VAs
   `0x800`-`0x9C0`, which predate MEM12 and already overlap the current area.

### Placement options (cost)

> Decided: option A (owner, 2026-12-17; TASK/XBIOS19.md "Decisions"), built.
> The facts below are as of the spec gate: since XBIOS19 the default area
> occupies `[0x9A0, 0xBD8)`.

Facts: page 0 is `[0, 0x1000)` per process. It holds the system area up to
`SYSVAR_AREA_END` = `0x670`
(`tos-api/src/bdos/process/loader.rs:976@SYSVAR_AREA_END`) and the current
`Keytbl` area `[0x768, 0x9A0)`
(`tos-api/src/bdos/process/loader.rs:1032@KEYTBL_AREA_VA`). Nothing is
placed in `[0x9A0, 0x1000)` (grep of `KEYTBL_AREA`, `page0_kva`,
`page0_bytes`, `current_page0_kva` in `tos-api/` and `kernel/`, 2026-12-17:
the other users write sysvar cells below `0x700` or `v_bas_ad`; not every
cell offset was individually read, so the developer re-checks with a grep of
the constants). Programs link at `0x1000` or above
(`tos-api/src/bdos/process/loader.rs:220@RESERVED_LOW_END`).

| Option | What changes | Cost / risk | Read-only for the program |
|---|---|---|---|
| **A. second area in page 0 at `0x9A0`** (recommended) | one constant and assert in `loader.rs`; `keytbl.rs` writes it; per process; no load-time work (written lazily, like the current area) | smallest: no MMU, no `RESERVED_LOW_END` change, no SDK/linker change. `0x9A0..0xBD8` lies behind the `[0x380,0x800)` window of the sysvar peek cases (`docs/TOS-REFERENCE-DUMPER.md`, "System variables: the peek case"), so `bios-sysvars-r1.tsv` is unaffected. The pointer differs per process, as `Keytbl`'s already does (`docs/COMPATIBILITY.md`, "page 0 per process") | user state yes (a write ends the program); super state **no** (page 0 is EL0 read-write then) |
| B. raise `RESERVED_LOW_END` | `0x1000 -> 0x2000` | high: moves the first link address (`sdk/newtos.ld`; `p_tbase = p_lowtpa + 0x1000` is observable, `docs/COMPATIBILITY.md`), every TPA computation and loader test, for 0x238 bytes that already fit in the free tail of page 0. Not recommended | as A |
| C. a shared read-only data page (like the IOREC page) | a new page VA beside `0x7D000..0x7F000` (`tos-api/src/bdos/process/mmu.rs:264@IOREC_PAGE_VA`); `SPECIAL_PAGES_VA`, `in_private_page` and `init_slot_tables` extended; one static page | medium: touches the MEM12 mapping code (the page-table risk `docs/analysis/bios-parked-review-2026-11-20.md` names), but gives one global address for all processes, like the ROM address, and stays read-only in super state | yes, always |

A kernel static returned as a kernel VA is not usable from EL0
(`tos-api/src/xbios/keytbl.rs` module doc: a kernel address is not
dereferenceable from EL0); only the no-process path uses it.

### Verification criteria / XBIOS19 (what the permanent probe must show)

A permanent probe, same C source on both sides, in `tosdump/probes/` like
`ksprobe.c`: a call table cannot say it (`Bioskeys` is `void`, `PTR_RAM`
checks only the address class, one case cannot compare two returns;
`docs/TOS-REFERENCE-DUMPER.md`, "Structures behind a pointer"). It compares
**relations and bytes, never address values** (`0x00E06E8C` vs a page-0 VA).
Read the struct as the audit probe does, `_KEYTAB` with native pointer width
(`measurements/measurement-2026-10-28-xbios-chardev-audit/method/xcprobe.c:329-341`,
read only).

| # | Case | Expected (oracle source) |
|---|---|---|
| P1 | `c = Keytbl(-1,-1,-1)`, `b = Bioskeys()` | `b != c` (measured: `0x00E06E8C` vs `0x000040AE`, K01/K07) |
| P2 | `b2 = Bioskeys()` again, also after a `Keytbl` call | `b2 == b` (measured: K07 = K11) |
| P3 | `b` is a valid struct: all six table pointers readable, `dead == NULL`, `features == 0` | measured for `c` after `Bioskeys` (K09: `ptrs_tosbyte=111111 f7=0 w_after_f7=0`, tt and falcontc); `b` is what `ikbd.c:139` copied into `c`, so equal (inferred) |
| P4 | right after `Bioskeys()`: `c' = Keytbl(-1,-1,-1)`; `c'->norm == b->norm`, likewise `shft`, `caps`, `altnorm`, `altshft`, `altcaps` | derived from the struct copy `bios/ikbd.c:139`; measured only against the pre-change pointers (K08), so the probe adds the direct comparison and the oracle run records it |
| P5 | bytes behind `b`: `norm`/`shft`/`caps` 128 bytes each, the alt arrays up to their zero terminator, as CRCs; equal to those behind `c'` | the probe records its own oracle values. The old run measured `norm=32c7513b shft=c73c5dda caps=47f5e93a`, alt `len=0,0,0` (US layout, tt and falcontc; `measurements/measurement-2026-10-28-xbios-chardev-audit/runs/PROBE-EMUTOS-tt/XCPROBE.LOG:86-87`): history, not a pin of this probe |
| P6 | **after `Keytbl` changed the current tables:** read `b->norm/shft/caps` (n0, s0, c0) before; `Keytbl(my_n,my_s,my_c)`; then `b->norm == n0`, `b->shft == s0`, `b->caps == c0`, CRCs of P5 unchanged, while `c->norm == my_n`, `c->shft == my_s`, `c->caps == my_c` | `bios/ikbd.c:120-133` (`keytbl()` writes only `current_keytbl`); inferred, first oracle run measures it |
| P7 | `Bioskeys()` after P6: `c'->norm == b->norm`, `c'->norm != my_n` | measured (K08: `unshift_is_my=0`) |

No write case: a write into the oracle's ROM struct is not a defined result
(profile behaviour not measured), so the probe does not write (question Q1).
On NewTOS the same probe prints the same relation lines; the probe prints
booleans (`b!=c`, `b2==b`, `norm_eq_b`, ...) and the CRCs, not the pointers,
so the two-side compare is a text compare of the logs ignoring the `ret=`
address lines.

**Measured (XBIOS19, 2026-12-17, developer run of `tosdump/probes/bkprobe.c`
with `tosdump/probes/run-bkprobe.sh`).** On the oracle tt and falcontc every
expected value above holds, including the three inferred ones: P3
`ptrs_nonnull=111111 dead_null=1 features=0000`, P4 `fields_eq_b=111111
dead_eq=1 features_eq=1`, P6 `b_norm_eq_n0=1 b_shft_eq_s0=1 b_caps_eq_c0=1
b_bytes_unchanged=1`; P5 `norm=32c7513b shft=c73c5dda caps=47f5e93a`, alt
`len=0,0,0` (US layout). The returns: `Keytbl` `0x000040AE`, `Bioskeys`
`0x00E06E8C`. NewTOS (QEMU raspi4b, the XBIOS19 kernel) prints the same lines
apart from the `ret=` lines (`0x768`, `0x9A0`). The tester's run is the
acceptance evidence.

## Pi / BCM2711 binding

> Re-points the *hardware reference* (`get_keytbl` returning the compiled
> country tables the ACIA ISR then reads) at the NewTOS profile. The
> **contract is unchanged** — "reset all keytable fields to the power-up
> country default". Peripheral + driver: see `docs/HARDWARE-PROFILE.md` §2,
> §3.3.

- **The "country default" on the Pi = the boot selection.** NewTOS has no
  ROM country and no NVRAM. The power-up layout is what the boot chose
  (`kernel/src/keymap.rs:367@init_from_disk`): `C:\KEYBOARD.KBD`, else a
  `#K us`/`#K de` line in `C:\NEWDESK.INF`, else the compiled-in US layout
  (`kernel/src/keymap.rs:210@DEFAULT`; `docs/COMPATIBILITY.md`, "The boot
  keyboard layout comes from …"). The boot selection writes the active
  layout and this power-up copy together
  (`kernel/src/keymap.rs:248@install_power_up`); nothing else writes the
  copy, so — as on EmuTOS, where `cookie_akp` is set once by `detect_akp` —
  what `Bioskeys` restores is fixed after boot. `_AKP` stays `0` (US)
  whichever layout is active (`docs/COMPATIBILITY.md`, same entry; TASK
  COOK02) and is not read by `Bioskeys`.
- **`dead` and `features`.** NewTOS' layouts have no dead-key tables and no
  `DUAL_KEYBOARD`; the struct reports `dead = NULL`, `features = 0`, as
  EmuTOS' US and German tables do (`10-keytbl.md`).
- **[XBIOS07] correction (history):** before XBIOS02 the trap had no
  dispatcher arm and returned the function number `0x18` (not `EINVFN` as
  earlier text said); after `Bioskeys()` NewTOS kept the program's tables
  (audit XBIOS-CHARDEV-002,
  `measurements/measurement-2026-10-28-xbios-chardev-audit/RUNINFO.TXT`,
  probe K04–K10). Fixed by XBIOS02; measured equal in
  `measurements/measurement-2026-10-29-xbios02/RUNINFO.TXT`.
- **Datasheet.** No peripheral register (software table swap).

---

## Open points

**Decisions (2026-12-17, TASK/XBIOS19.md "Decisions"), built:** Q1 option A
(owner: "weitergeht" on the lead's default); Q2 yes, pointer identity; Q3 one
permanent probe `tosdump/probes/bkprobe.c` with `run-bkprobe.sh`, P1-P7, no
key strokes; Q4 build it. The STOP below is resolved: the first oracle run
agrees with every expected value (see "Measured" above). The two
`mapping.tsv` rows are written (`design:source:docs/COMPATIBILITY.md`). The
questions as the spec gate put them:

- **Q1 (owner): read-only strength.** Option A is read-only in user state,
  read-write in super state; the oracle's struct is ROM. Recommendation: A.
  The super-state hole is the same as for every system variable and for the
  current `Keytbl` area, and no program writes a ROM keytbl. Take C only for
  a global address and absolute read-only, at the price of MEM12 mapping work.
- **Q2 (owner): pointer identity after `Bioskeys`.** Recommendation: yes
  (item 5): `Keytbl(-1,-1,-1)->norm == Bioskeys()->norm`, as the oracle copies
  the struct. Without it only the bytes behind the pointers are equal and
  probe case P4 differs on NewTOS.
- **Q3 (owner): probe name and scope.** Recommendation: one new permanent
  probe, e.g. `bkprobe.c` plus a run script under `tosdump/probes/`, cases P1-P7, no
  key strokes (so no injector); the K07-K11 lines of the old probe stay
  history.
- **Q4: `d0` of a `void` function as contract.** `bioskeys` is `void`
  (`bios/ikbd.c:136`); the value is an artefact of the pinned build. The
  objdump evidence quoted above (`jsr _get_keytbl; moveal %d0,%a0`) was not
  re-run in this session (`m68k-atari-mint-objdump` is absent on this host);
  the measurement K07/K11 stands. Recommendation: build it, EmuTOS is the
  yardstick (TASK/BIOS23.md).
- **STOP (needs a measurement):** P3, P4 and P6 have not been run on the
  oracle; the first oracle run of the new probe fixes the values. P6 ("the
  default struct is unchanged by `Keytbl`") is inferred from the `const`
  declaration and `bios/ikbd.c:124-133`.
- **Inferred:** item 5's claim that nothing but `Keytbl` moves the active
  layout away from `DEFAULT` (read from the callers of `install_power_up` and
  `set_table`); the developer re-checks it before dropping the current area's
  table copies. The free tail `[0x9A0, 0x1000)` of page 0 (see Placement).
- **Out of scope, seen:** `docs/analysis/deps/mapping.tsv` has no row for
  `get_current_country_input` and `get_default_country`
  (`bios/country.c:75-90`); suggested reason (`no counterpart by design`):
  NewTOS has neither an OS-header country nor NVRAM, the boot selection
  replaces them (rows `detect_akp` and `get_kbd_index`,
  `docs/analysis/deps/mapping.tsv:428,434`); whether that reason needs an ADR
  is the lead's call.
- **Correction note:** nothing in the old spec was wrong; "Return value" of
  "NewTOS implementation notes" now says "today" and the target moved to "To
  build".
