# XBIOS06 — receipt (developer): `Rsconf` on the TT/MFP profile, sign-extended, baud/flow in `Iorec(0)`

Role: developer
Agent: developer-xbios06 (Opus, agent a399af6af08e0d1cc)

Date 2026-11-27. Branch `xbios06` from `main` @ `b1835e75e`, in the harness worktree
`.claude/worktrees/agent-a399af6af08e0d1cc` (this run's isolation refuses git operations outside it, so
`git worktree add` to `target-agents/agent-a399af6af08e0d1cc/wt` was not possible; the worktree's `target/` is a
symlink into `target-agents/agent-a399af6af08e0d1cc/target`, and every log and the clippy baseline lie in this
agent's directory under target-agents, gitignored). Spec `docs/api/xbios/0f-rsconf.md` ("NewTOS implementation
notes": the decision block, the acceptance table, "Open points"), `docs/api/structures/iorec.md` (LP64 offsets
48/49). EmuTOS read: `references/emutos/bios/serport.c:84-89` (`iorec_init`), `:213-249` (`rsconf_mfp`),
`:775-864` (`rsconf_scc`, for the Falcon entry only), `:1066` (`init_serport`'s `Rsconf`). Measured basis:
`measurements/measurement-2026-10-30-xbios06-rsprobe/RUNINFO.TXT` (tt column).

## What changed

Code:

- `tos-api/src/xbios/system.rs`, the `Rsconf` block (line-neutral against `main`: `RS_TSR` stays at 239,
  `rsconf` at 252, so no cite into the file shifts):
  - `RS_BAUD`/`RS_FLOW` removed: baud rate and flow control live in device 0's record, as on EmuTOS.
  - `RS_UCR`/`RS_RSR`/`RS_TSR` are `AtomicU8` (were `AtomicU16` masked to a byte); power-up `0x88/0x01/0x81`,
    the TT's MFP after `init_serport`'s `Rsconf(B9600, 0, 0x88, 1, 1, 0)`. `TSR_BUFFER_EMPTY` = `0x80`.
  - `rsconf` runs `rsconf_on` inside `iorec::with_aux_line` (IRQs masked) on the three statics and the record.
  - `rsconf_on` (new, the host-testable core): `-2` returns the record's `baudrate` byte (`UBYTE`,
    zero-extended); old value `(ucr << 24) | (rsr << 16) | (tsr << 8)` read before any write; `speed` 0..=15 →
    record `baudrate`, `ctrl` 0..=3 → record `flowctrl`; `ucr`/`rsr >= 0` stored as low byte; `tsr >= 0`
    stored as `(tsr & 0xFF) | 0x80`; return `i64::from(old as i32)` (sign-extended).
  - Comments rewritten (no "zero-extended" left; TT/MFP profile, Falcon ACCEPTED, the TSR rule's source).
  - New test module `rsconf_tests` (5 tests) replaying the rsprobe tt column: P00, S19-S21r, P01-P11b,
    P12-P15, P16-P18/Z01, plus "only the low byte of tsr" and "`-2` of a 0xFF byte is 255".
- `tos-api/src/xbios/iorec.rs`: new section after `iorec` (before the tests, so no cited line shifts):
  `AuxLine` (`baudrate`, `set_baudrate`, `set_flowctrl` at `OFF_BAUDRATE`/`OFF_FLOWCTRL` of the record),
  `aux_line(&Page)`, `pub(super) fn with_aux_line` (through `with_page`, like `with_bconmap_area`). Test
  `rsconf_reaches_only_baudrate_and_flowctrl_of_device_0` (offsets 48/49 written, every other page byte
  unchanged, a program's write seen by the next read).

Docs:

- `docs/COMPATIBILITY.md`: new entry "`Rsconf` answers as the TT's MFP port" after the `Bconmap` entry (the
  decision, the TSR rule marked as a fit to Hatari's MFP, the record writes, a case table: `bios-r1` 105 /
  `xbios-chardev-r1` 31 TT EQUAL, Falcon ACCEPTED; probe S19-S21r and P12-P15 TT EQUAL, Falcon ACCEPTED).
  "LONG results in `x0`": `Rsconf` removed from the zero-extending deviations, listed beside `Gettime` as
  sign-extending since XBIOS06 (`tos-api/src/xbios/system.rs:286@old`).
- `docs/api/xbios/0f-rsconf.md`: the "NewTOS today" statements now describe the code after the fix (Native ABI
  bullet, "Side effects" NewTOS bullet, "XBIOS06 status" paragraph split into before/after, R1, decision point
  1's COMPATIBILITY remark, "Open points" to-do marked done). No contract text changed.
- `docs/analysis/deps/mapping.tsv`: rows `init_serport` (note), `rsconf1` (note), `rsconf_mfp` (was
  `design:hardware:mfp68901` with `-`, now `mapped` to `tos-api/src/xbios/system.rs` `rsconf_on`).
- `TASK/XBIOS06.md` line 3: `IMPLEMENTED`.

## Spec sections satisfied

`docs/api/xbios/0f-rsconf.md`, decision parts 1-4: (1) TT/MFP profile, Falcon difference ACCEPTED with the
COMPATIBILITY entry; (2) sign extension of the packed `ULONG`, the `-2` query zero-extended; (3) TSR image `0x81`,
read-back `(tsr & 0xFF) | 0x80`, `rsr`/`ucr` read = written (low byte); (4) only `baudrate`/`flowctrl` written
into `Iorec(0)`, `Rsconf(-2)` read from the record each call (no cached copy). `scr` neither stored nor returned
(`references/emutos/bios/serport.c:229`). The PL011 is not programmed (unchanged; spec R2/R5 out of scope).

## Build, clippy, tests (real output)

- `cargo xtask build --board rpi4`: OK; `cargo xtask build --board qemu-virt`: OK (each built fresh after the
  other); `cargo xtask build --board rpi4 --release --features bios-arg-trace`: OK. No warning in a touched file.
- Clippy: `cargo clippy -p tos-api --all-targets`: 118 warning lines, none in `xbios/system.rs` or
  `xbios/iorec.rs`. Baseline (the same command with `main`'s two files copied back into this worktree, then
  restored): 118. **New: 0.**
- `cargo xtask test` (full tier): rc 0, **2655 passed / 0 failed / 7 ignored** (225 test binaries; the 6 new
  tests included). `cargo test -p tos-api --lib rsconf`: 6 passed.
- `cargo xtask doc-check --staged`: 0 failures in the 2 staged docs, 0 cites broken by this commit in the 2187
  docs citing the changed files (9 legacy ignored). `cargo xtask deps --check-mapping --staged`: 0 problems.
  `cargo xtask status-check --new-only`: 0 rejected.

Smoke run (developer, not acceptance; outputs in this agent's directory under target-agents, gitignored):
`tosdump/probes/run-rsprobe.sh newtos <out> <kernel8.img>` on the release `bios-arg-trace` rpi4 kernel (sha256
`29686b67fc916a61ddc5de88a5e7dc39e32fc02ede2717aab3a15610594976bd`), QEMU raspi4b: rc 0, "Z99 reached; Z02
final equals initial=1". Its RSPROBE.LOG (sha256 `d122a6c281bde83d4d9b5f3596c436b1a956106a09a3011902a3fcb37c3b903d`)
`diff`ed against `measurements/measurement-2026-10-30-xbios06-rsprobe/runs/RSPROBE-EMUTOS-tt-2/RSPROBE.LOG`:
**the only differing line is L00** (`sizeof(long)=8 sizeof(_IOREC)=24 base=48` vs the m68k `4/14/28`, both
`ok=1`, the ABI layout line); every P, S and Z line is byte-equal to the oracle tt. BOOT-SERIAL holds 78
`[biostrace]` Rsconf lines of U0, e.g. `Rsconf w:0xffff x6 -> 0xffffffff88018100`.

## Tester handoff

- **Probe** (acceptance of parts 3 and 4, and the upper half): `tosdump/probes/run-rsprobe.sh newtos <out>
  <kernel8.img>` with `cargo xtask build --board rpi4 --release --features bios-arg-trace` (as the 2026-10-30
  run), and `... emutos tt <out>`, `... emutos falcontc <out>` (or reuse the 2026-10-30 oracle logs: the pin is
  unchanged). Expected: NewTOS RSPROBE.LOG equal to the tt column on every line P00-P18, S19-S21r, Z01, Z02 (ret,
  `hi`, `g`, `q`, record `ib if iu idm iw`); in particular P00 `88018100` hi `ffffffff`, S19 g `88018000`, S21 g
  `8801ff00`, P13 g `28018100` hi `00000000`, P16 q `7`, P18 `0` (no restore needed). Against falcontc every
  ret/`g` line differs in RSR/TSR and P12-P15 in `iu idm iw` (ACCEPTED). The `bios-arg-trace` lines of
  RSPROBE (U0) as checked by `measurements/measurement-2026-10-30-xbios06-rsprobe/method/trace-check.py` (79 calls, results now sign-extended).
- **Tables, no newly differing case**: `bios-r1.tsv` (105 now `0xFFFFFFFF_88018100` = oracle tt),
  `bios-core-r1.tsv`, `xbios-chardev-r1.tsv` (31 now = oracle tt), `xbios-system-r1.tsv`. Falcon references:
  105/31 stay DIFF (ACCEPTED, COMPATIBILITY entry).
- **Host tests**: `tos-api/src/xbios/system.rs` `rsconf_tests` (5), `tos-api/src/xbios/iorec.rs`
  `rsconf_reaches_only_baudrate_and_flowctrl_of_device_0`.
- **Boards**: the change is board-independent `tos-api` code; qemu-virt and rpi4 built, neither booted by me.
- **Real Pi 4 only**: nothing hardware-specific (the PL011 is not touched).

## Proposed `docs/STATUS.md` line

`2026-11-27 — XBIOS06: Rsconf answers as the TT's MFP port: the packed ULONG sign-extended (0xFFFFFFFF_88018100),
TSR image 0x81 with read-back (tsr & 0xFF) | 0x80, baud/flow written into the Iorec(0) record and Rsconf(-2)
answered from it; the Falcon (SCC B) bytes ACCEPTED in COMPATIBILITY. Probe rsprobe until TOOL27. (<commit>)`

## Out-of-scope observations

- `docs/api/xbios/0e-iorec.md:534-540` (German, XBIOS01 note) still says NewTOS keeps baud/flow in its own cells
  and the record stays at `baudrate 1`/`flowctrl 0`; superseded by this fix, left untouched (translating the
  mostly German file is beyond this ticket).
- `docs/analysis/deps/mapping.tsv` row `rsconfB` stays `unmapped` ("Falcon target profile Rsconf: no
  counterpart"); with the ACCEPTED Falcon difference it could become `design:source:docs/COMPATIBILITY.md`.
- `docs/audits/2026-10-28-xbios-chardev.md:217` cites `system.rs:239@RS_TSR` as the `0x01` shadow (dated audit;
  the cite still resolves, the value is now `0x81`).
