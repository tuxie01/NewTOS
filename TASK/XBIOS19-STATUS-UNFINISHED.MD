# XBIOS19 — receipt (developer, 2026-12-17)

Role: developer
Agent: developer-a70f5eae681858d5b

Branch `xbios19` from `main` 870b7d273, worktree `.claude/worktrees/agent-a70f5eae681858d5b` (the harness
pinned the worker to this worktree; scratch, runs and the baseline worktree are under
the agent scratch dir target-agents/agent-a70f5eae681858d5b (main repo, gitignored)). Spec: `docs/api/xbios/18-bioskeys.md` ("To build", now "Built";
"Placement options" option A; "Verification criteria / XBIOS19"; "Open points") and `docs/api/xbios/10-keytbl.md`,
with the decisions of `TASK/XBIOS19.md` (Q1 option A, Q2 pointer identity, Q3 `bkprobe.c` P1-P7, Q4 build it).
EmuTOS: `bios/ikbd.c:120-140` (`current_keytbl`, `keytbl`, `bioskeys`), `bios/country.c:60-106,195-202`.

## Order kept: probe first, oracle values checked before product code

`tosdump/probes/bkprobe.c` was written and run on the pinned oracle (tt, falcontc) before the fix. The oracle agrees
with every expected value of the spec, including the three inferred ones (P3, P4, P6), so the STOP did not trigger:

```
P1 Keytbl(-1,-1,-1) ret=000040ae hi=00000000
P1 Bioskeys() ret=00e06e8c hi=00000000
P1 c_nonnull=1 b_nonnull=1 b_ne_c=1
P2 b2_eq_b=1 after_keytbl_eq_b=1 keytbl_eq_c=1
P3 b ptrs_nonnull=111111 dead_null=1 features=0000
P4 c'_eq_c=1 fields_eq_b=111111 dead_eq=1 features_eq=1
P5 b crc norm=32c7513b shft=c73c5dda caps=47f5e93a
P5 b alt len=0,0,0 crc=00000000,00000000,00000000
P5 c'_bytes_eq_b=1
P6 Keytbl(my) eq_c=1 b_norm_eq_n0=1 b_shft_eq_s0=1 b_caps_eq_c0=1 b_bytes_unchanged=1
P6 c_norm_is_my=1 c_shft_is_my=1 c_caps_is_my=1 c_alt_eq_b=111 b_ne_c=1
P7 b2_eq_b=1 c'_eq_c=1 fields_eq_b=111111 not_my=1 c'_bytes_eq_b=1
```

tt and falcontc logs are byte-identical (sha256 `68709c44…c7cf` both).

The page-0 tail `[0x9A0, 0xBD8)` was re-checked (grep of `page0_kva`, `current_page0_kva`, `page0_bytes` and of
page-0 constants in `tos-api/` and `kernel/`): no product code writes there; `populate_sysvars` zeroes the page at load.
The only names in that range are in the unwired selftest `kernel/src/selftest_sleepwake_switch.rs` (`ADDROUT_VA`
`0x9B0`, `A_HANDLER_MARK_VA` `0x9C0`), whose AESPB VAs `0x800`-`0x9C0` already overlap the existing `Keytbl` area
`[0x768, 0x9A0)` and predate MEM12 (page 0 EL0 read-only); not a use, so the second STOP did not trigger either.
Reported below as an out-of-scope observation.

## Files and functions changed

- `tos-api/src/xbios/keytbl.rs`: two areas. `write_default` lays the power-up struct and its six tables into the
  default area (pointers always at its own tables, `dead` 0, `features` 0, `OVERRIDE` ignored); `write_header`
  writes a `struct keytbl` from six pointers; `publish` writes the default area first, then only the header of the
  current struct, whose non-overridden fields point at the default area's tables (Q2 pointer identity), and returns
  both addresses; `keytbl` returns the current one, `bioskeys` the default one. A second kernel static
  `KERNEL_DEFAULT_AREA` for the no-process path. Module doc rewritten for the two areas.
- `tos-api/src/bdos/process/loader.rs`: `DEFAULT_KEYTBL_AREA_VA = 0x9A0` with two asserts (behind the current area,
  inside `RESERVED_LOW_END`), placed at the end of the file so no anchored cite into the file moves (precedent
  BIOS20); `KEYTBL_AREA_VA` doc and the page-0 summary comment updated in place, same line count.
- `tos-api/src/host.rs`: `Host::default_key_tables` (the power-up layout, default `None`) **replaces**
  `Host::key_tables` (the active layout): with pointer identity nothing reads a copy of the active layout any more
  (spec item 5 says the current area keeps only the header); keeping it would have left a dead trait method.
- `kernel/src/keymap.rs`: `default_tables` (reads `DEFAULT`) replaces `snapshot` (read `ACTIVE`), same line count.
  `kernel/src/host_env.rs`: the host method follows.
- `tos-api/tests/xbios02_bioskeys.rs`: the mock implements `default_key_tables`; the three `Bioskeys == Keytbl`
  asserts are now `== b` with `b != p` (the spec change of this ticket, not a weakening), plus P1-P4 and P6
  relations on the kernel-static path.
- Probe: `tosdump/probes/bkprobe.c`, `tosdump/probes/run-bkprobe.sh` (model: `run-hkprobe.sh`),
  `tosdump/build-bkprobe-newtos.sh` (model: `build-ksprobe-newtos.sh`), `tosdump/Makefile` (`bkprobe-m68k`,
  `bkprobe-newtos`), `tools/hatari-oracle.sh` (BKPROBE.PRG accepted as a no-disk probe, any profile; comment line
  extended in place).
- Docs: `docs/api/xbios/18-bioskeys.md` (return value as built, "To build" -> "Built", measured values, decisions
  recorded under "Open points"), `docs/api/xbios/10-keytbl.md` ("Get." and the open point), `docs/COMPATIBILITY.md`
  (page 0 holds two `Keytbl` areas), `docs/analysis/deps/mapping.tsv` (rows below).
- Anchor-only line fixes (no other change) for cites into `keytbl.rs` that this rewrite moved:
  `TASK/XBIOS02.md:16,56`, `docs/api/xbios/_psg-group.md:125`, `docs/audits/2026-10-28-xbios-chardev.md:106`.
  Done by hand (this tree has no `doc-check --fix-anchors`); German text in those files is left untranslated under
  the anchor-only rule.
- `mapping.tsv`: `get_current_country_input` and `get_default_country` -> `design:source:docs/COMPATIBILITY.md`
  ("no counterpart by design: NewTOS has no OS-header country and no NVRAM; the boot selection replaces the country
  chain"); new row `get_keytbl` -> `kernel/src/keymap.rs` `default_tables`; `bioskeys` row note updated. Whether
  that reason needs an ADR instead of `source:` is the lead's call (the spec named it).

## Build, clippy, tests

- `cargo xtask build --board rpi4` and `--board qemu-virt`: OK, the kernel recompiled for each board; rustc
  warnings 159 = 159 on base `870b7d273` (built in a detached worktree in the scratch dir).
- `cargo xtask build --board rpi4 --release --features bios-arg-trace`: OK.
- clippy (`cargo clippy -p kernel --no-default-features --features board-<b>`, `cargo clippy -p tos-api
  --all-targets`): base 194 / 194 / 93, branch 194 / 194 / 93, new 0 (diff of the normalised warning lists).
- `cargo xtask test` (full): see "Test result" at the end.
- `cargo xtask doc-check --staged`: 0 failures, 0 broken by this commit. `cargo xtask deps --check-mapping
  --staged`: 0 problems. `cargo xtask deps bioskeys --down`: complete, 0 unmapped (4 mapped, 2 design).

## Developer runs (scratch, not acceptance evidence)

`tosdump/probes/run-bkprobe.sh` with `BKPROBE_SCRATCH=target-agents/agent-a70f5eae681858d5b/scratch`; out dirs in
the runs dir of that scratch dir. Probe binaries: BKPROBE.PRG `0a79a36a…d43d3a2`, BKPROBE.NAP
`ebdb0305…4c5f1`.

| side | kernel / ROM | log sha256 | result |
|---|---|---|---|
| emutos tt | pinned oracle | `68709c44…c7cf` | as above |
| emutos falcontc | pinned oracle | `68709c44…c7cf` | identical to tt |
| newtos, fix | rpi4 release + bios-arg-trace `e44ce8b6…eff9` | `666f536a…1e63` | equal to both oracle logs without the two `ret=` lines (`0x768`, `0x9A0`) |
| newtos, base `870b7d273` | rpi4 release `ac38332f…6d65` | `d75253bb…224d` | differs: P1 `b_ne_c=0`, P6 `b_*_eq_*0=0 b_bytes_unchanged=0 b_ne_c=0` (the probe sees the old defect) |

Card manifests: `optional_missing none`, `host_clang Apple clang version 21.0.0 (clang-2100.5.3.3)`. The
bios-arg-trace serial of the fixed run shows the probe's ten `Keytbl`/`Bioskeys` calls with their arguments
(`Keytbl` -> `0x768`, `Bioskeys` -> `0x9A0`, the three probe tables at `0x1a250c0`/`…140`/`…1c0`).

## Tester handoff

- Probe: `make -C tosdump bkprobe-m68k bkprobe-newtos`; `tosdump/probes/run-bkprobe.sh emutos tt <out>`,
  `… emutos falcontc <out>`, `… newtos <out> <kernel8.img>` with a kernel from
  `cargo xtask build --board rpi4 --release --features bios-arg-trace`. Compare: `grep -v 'ret='` of the three
  BKPROBE.LOG must be equal (CR line ends on both sides). Expected `ret=` on NewTOS: `Keytbl` `0x768`,
  `Bioskeys` `0x9A0`.
- Tables: `xbios-chardev-r1.tsv` (`Keytbl`) and `bios-sysvars-r1.tsv` (page-0 window `[0x380, 0x800)`, below the
  new area) with `cargo xtask tosdump`: no new difference expected (not run by the developer).
- Host: `cargo xtask test`, in particular `tos-api/tests/xbios02_bioskeys.rs`.
- Both boards build; the change has no board-specific code. Real Pi 4: nothing specific (software tables); the
  translation after `Bioskeys` is unchanged code (`Host::reset_key_tables`).

## Proposed docs/STATUS.md line

2026-12-17 XBIOS19: `Bioskeys` returns a separate, read-only (user state) default `struct keytbl` in page 0 at
`0x9A0`; `Keytbl`'s struct points at its tables until a program installs one, as EmuTOS after
`current_keytbl = *get_keytbl()`; permanent probe `tosdump/probes/bkprobe.c` (P1-P7) equal to the oracle tt and
falcontc. Commit <hash>.

## Out-of-scope observations

- `kernel/src/selftest_sleepwake_switch.rs` (unwired) uses page-0 VAs `0x800`-`0x9C0` for AESPB arrays: stale since
  MEM12 (page 0 EL0 read-only) and overlapping both `Keytbl` areas; it would fail if wired.
- `cargo xtask build` ignores `CARGO_TARGET_DIR` for the programs step (`programs/build.sh` links from
  `<repo>/target/programs/...`), so a worker cannot move the kernel target dir under target-agents.
- The 0x238-byte current area now uses only its 0x40-byte header; `[0x7A8, 0x9A0)` is reserved but unused.

## Test result

`cargo xtask test` (full, final tree, exit 0): 2656 passed, 0 failed, 7 ignored (sum of the `test result` lines);
no `SKIPPED` line.
