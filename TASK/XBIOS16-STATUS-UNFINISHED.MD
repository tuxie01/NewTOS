# XBIOS16 — receipt (developer, steps 1 and 2): `Jdisint`/`Jenabint`/`Initmous` answer as the oracle

Role: developer
Agent: developer-xbios16 (Opus, agent a40d3ecd3919bb1b3)

Date 2026-11-27. Branch `xbios16` from `main` @ `b577e0cbe`, in the harness worktree
`.claude/worktrees/agent-a40d3ecd3919bb1b3` (this run's isolation refuses git operations outside it, so
`git worktree add` to `target-agents/agent-a40d3ecd3919bb1b3/wt` was not possible; the worktree's `target/` is a
symlink into `target-agents/agent-a40d3ecd3919bb1b3/target`, the run scratch is
`target-agents/agent-a40d3ecd3919bb1b3/scratch`). Step 1 (commit `8b6cc1a32`): ticket section "Reopened", order
item 1 (probe and measurement, no product code). Step 2 (this commit, on top of the researcher's spec commit
`d1ed4d731`, branch fast-forwarded to it): order item 3 for `Jdisint` and `Jenabint` only; `Initmous` stays as it is
until the owner decides (lead's handover). Line 3 of `TASK/XBIOS16.md` is now `IMPLEMENTED`, `Missing` names
`Initmous` and the tester run. Step 2b (2026-12-17, the next commit): `Initmous` per the owner decisions of
2026-12-17 (`TASK/XBIOS16.md`, "Owner decisions 2026-12-17"); `main` @ `131b78da1` merged into the branch first
(merge commit `a718726d3`) for the ticket file with the decisions. Step 2c (2026-12-17, the next commit): owner
decisions 3 and 4 of the second round (`newvec` written; the reset shown by a probe case); `main` @ `ff5681b03`
merged first (merge commit `900dc76eb`).

Spec read: `docs/api/xbios/0d-mfpint.md` (section "Open"), `docs/analysis/bios-parked-review-2026-11-20.md`
(sections XBIOS16 and XBIOS20). EmuTOS read: `references/emutos/bios/mfp.c:39-72` (`disable_mfp_interrupt`,
`enable_mfp_interrupt`), `:114-130` (`mfpint`, `jdisint`, `jenabint`), `references/emutos/bios/mouse.c:40-122`
(`Initmous`), `references/emutos/vdi/vdi_mouse.c:567-572`, `:605`, `:634` (the VDI's own `Initmous` calls, used as
the restore), `references/emutos/bios/chardev.c:82` (`prt_stat = just_rts`).

## Step 2c: `Initmous` writes `newvec`; hkprobe marker case (owner decisions 3 and 4)

- `tos-api/src/xbios/kbdvecs.rs`: `initmous` writes a non-`NULL` `newvec` into the caller's `mousevec` for types
  1, 2, 4 (`bios/mouse.c:116-117`), `just_rts` for the others as before; `reset_mousevec` became
  `set_mousevec(value)`. Value only, nothing calls it (ADR-031 unchanged; `note_installer` still warns once).
  `initmous` stays on line 535, `INITMOUS_SENT_D0` on 520 (the spec cites them).
- `tosdump/probes/hkprobe.c`: after I05r, I06 `Initmous(1, NULL, marker)`, I07 `Initmous(0, NULL, NULL)`, I08
  `Initmous(1, NULL, marker)`, I09 `Initmous(3, NULL, NULL)`, I09r restore `Initmous(1, vdi, saved)`; the marker is
  an empty probe function (counter only, not printed; on EmuTOS called from `_int_acia` with d0-d3/a0-a3 saved,
  `references/emutos/bios/aciavecs.S:249-260`). The new lines label `mousevec` marker, then `just_rts` (the `$506`
  cell), then `saved`; I09r uses the old labels. Every earlier line and its output unchanged.
- Host test `initmous_answers_the_oracle_d0_and_resets_mousevec_on_disable_and_error`: the I06-I09 sequence, type 2
  and 4 writing `newvec`, `newvec == NULL` keeping the slot.
- `docs/api/xbios/00-initmous.md`: "Not served" bullet (the slot is written, value only), Open points: decisions 3
  and 4 recorded, the I06-I09r table marked **expected** (developer smoke; the tester's run replaces it).
  `docs/COMPATIBILITY.md` (one sentence), `mapping.tsv` row `Initmous` note.

Build / clippy / tests: `--board qemu-virt` OK, `--board rpi4` OK, `--board rpi4 --release --features
bios-arg-trace` OK (sha256 `e6f783b0eee73b66f02903b6e93cc5566020fe544a65a0522881ba62089b5adf`, agent scratch);
warnings 64/93 unchanged; clippy 118 = baseline, new 0; `cargo xtask test` 2656 passed, 0 failed, 7 ignored;
`deps --check-mapping` all resolve; doc-check `--staged` 0 failures.

Developer smoke (agent scratch `target-agents/agent-a40d3ecd3919bb1b3/scratch/c-{tt,fc,nt}`, not committed; probe
HKPROBE.PRG `f6523a78e9be6072f1c5ab79b37801806a94155f81edc6c6b14afb77f7a0efc8`, HKPROBE.NAP
`2853fb2504d87f299904fbdca62e5dbe6293579a8bebd6836625612a096b4544`, from `hkprobe.c` sha256
`29e5900460dda07247ed646a68e8a3725871f6c55d2d94e44ef30456d657f1b7`): I06-I09r identical on tt,
falcontc and NewTOS (`marker`, `just_rts` d0 2, `marker`, `just_rts`, `saved` d0 2). Against the last logs (oracle:
`measurements/measurement-2026-11-27-xbios16-probe/runs/HKPROBE-EMUTOS-{tt,falcontc}-2/HKPROBE.LOG`; NewTOS: the
step-2b smoke) only the five new lines were added. Across sides every line is equal except the by-design ones (M01,
J register lines, I01, the `mousevec` labels of I04/I05, H02). The trace shows the four new `Initmous` calls with
the marker pointer and the d0 above; no new `[hook]` line (the `mousevec` warning came at I02 already).

Tester handoff: `measurements/measurement-2026-11-27-xbios16-probe/method/trace-check.py` of the old run expects
17 calls and will now report a COUNT mismatch (22 trap-14 calls: five more `Initmous`); a new run needs its own
check. Expected values: the table in `00-initmous.md` Open points.

## Step 2b: `Initmous` (owner decisions 2026-12-17)

Spec: `docs/api/xbios/00-initmous.md` ("Return value", Open points); EmuTOS `references/emutos/bios/mouse.c:40-122`.

- `tos-api/src/xbios/kbdvecs.rs` (new section at the end of the file, no line above moves): `INITMOUS_SENT_D0` = 2,
  `pub fn initmous` (type as WORD: type 0, or 1/2/4 with `param != NULL` → 2, else 0; type 0 and any type but 1, 2, 4
  → `reset_mousevec`), `fn reset_mousevec` (writes `RET_STUB_VA`, the slot's default, into the running process's
  `mousevec` through the private page's kernel alias, as `read_slot` reads it; no process → nothing, the kernel
  table's slot is that value already). No IKBD byte, no USB effect; `newvec` is not written (see Open).
- `tos-api/src/xbios/mod.rs@dispatch`: arm `INITMOUS => kbdvecs::initmous(args)` (was the catch-all);
  `note_installer` unchanged (the ADR-031 warning). Comments updated; the BLITMODE comment became one line so that
  `Every other id` stays on line 153 (`TASK/XBIOS10.md` and an audit cite `:148@other`).
- Host tests: `tos-api/tests/xbios_kbdvecs.rs`, new test
  `initmous_answers_the_oracle_d0_and_resets_mousevec_on_disable_and_error` (I02-I05r d0, the slot after I04/I05,
  types 2/4 with and without `param`, a negative type, type 0 with `param` and `newvec`, no process);
  `tos-api/tests/bios15_os_hooks.rs` `initmous_mfpint_xbtimer_warn_in_the_call_and_answer_as_emutos`: the two
  `Initmous` assertions that expected the old function number 0 now expect 2 (bytes sent); warnings unchanged.
- `docs/analysis/deps/mapping.tsv` row `Initmous` → `tos-api/src/xbios/kbdvecs.rs` `initmous`.
- Docs: `00-initmous.md` ("Return value" NewTOS line, "Not served" bullet, the `[BIOS15]` bullet anchor
  `:193@note_installer`, Open points: the two decisions recorded, the `newvec` point added),
  `docs/COMPATIBILITY.md` (OS-hooks paragraph: `Initmous` no longer "answers its function number").
- `TASK/XBIOS16.md` line 3.

Build / clippy / tests: `cargo xtask build --board qemu-virt` OK, `--board rpi4` OK, `--board rpi4 --release
--features bios-arg-trace` OK (sha256 `d74bd0e538740d5515990450107bae993ace3d09cf28bb04efd93f21b94f80e7`, agent
scratch, gitignored); compiler warnings 64/93 unchanged. `cargo clippy -p tos-api --lib --tests`: 118, as before
(baseline of step 2), new = 0. `cargo xtask test`: 2656 passed, 0 failed, 7 ignored. `cargo xtask deps
--check-mapping`: 2006 rows, all resolve. doc-check `--staged`: 0 failures.

Developer smoke (agent scratch, not committed): `tosdump/probes/run-hkprobe.sh newtos` with the kernel above:
I02-I05r d0 `2, 0, 2, 2, 0, 0`, equal to the oracle tt and falcontc lines with the `mousevec=` field removed;
M02-M07 and J02-J05 equal to the oracle; trace check RESULT OK, 17 calls; five `[hook]` warnings as before.

Tester handoff: as step 2 (`measurements/measurement-2026-11-27-xbios16-probe/method/run-all.sh`, the three tables);
expected Part I d0 equal to the oracle. **Not equal as text:** the `mousevec=` field of I04 and I05 reads `saved` on
NewTOS and `prt_stat` on the oracle. On NewTOS the slot's start value is the `just_rts` stub itself (I01
`prt_stat=1`; on EmuTOS it is the VDI's `mouse_int`, `prt_stat=0`), so after I04/I05 the NewTOS slot is `just_rts`
(= the `$506` cell) and also equal to `saved`, and the probe's label takes `saved` first. The probe cannot show the
reset on NewTOS; the host test does. The handover's acceptance "I02-I05r equal ... (d0 and mousevec after the call)"
cannot be met as worded for the `mousevec` field of I04/I05.

Proposed `docs/STATUS.md` line: 2026-12-17 — XBIOS16: `Initmous` answers EmuTOS' `d0` (2 after an IKBD byte,
else 0) and resets the caller's `mousevec` to `just_rts` on type 0 and errors (owner decisions 2026-12-17);
`Jdisint`/`Jenabint` from the MFP mask image; hkprobe Parts J/I d0 equal to the oracle (commit `<hash>`).

Out of scope (at step 2b): `newvec` was not written into `mousevec` on the success path; decided by the owner and
done in step 2c.

## Step 2: what changed

Spec: `docs/api/xbios/1a-jdisint.md`, `docs/api/xbios/1b-jenabint.md` ("Return value", "NewTOS implementation"),
`docs/api/xbios/0d-mfpint.md`, at `d1ed4d731`.

- `tos-api/src/xbios/mfp.rs`: new `disable(num)` (clears bit `num & 0x0F` of the `IMR` image, answers
  `!(1u16 << (num & 7))` zero-extended), `pub fn jdisint` and `pub fn jenabint` (`num` = `x0` as WORD, `& 0x0F`;
  `jenabint` calls the existing `enable`). Placed after `xbtimer`, module doc rewritten in the same line count, so
  `IMR_AT_RUN` (44), `mfpint` (69), `xbtimer` (79) keep their lines. No `[hook]` warning (nothing installed; spec).
  Test `answers_as_the_oracle_measured` (one test owns the global image) gains the Part J sequence J02-J06 with the
  image checked after each call, plus `num & 0x0F` (0xFFF5, 0x15), bit 6, `Mfpint` after `Jdisint`, 8 and 15.
- `tos-api/src/xbios/mod.rs@dispatch`: arms `JDISINT => mfp::jdisint`, `JENABINT => mfp::jenabint`; constants
  `JDISINT = 0x1A`, `JENABINT = 0x1B` after `XBTIMER`; the catch-all comment no longer lists them. To keep the
  anchors other docs cite (`:148@other`, `:165@MFPINT`, `:190@note_installer`), the three-line Setprt comment became
  one line and the two MFP comments one.
- `docs/analysis/deps/mapping.tsv`: `jdisint`, `jenabint` mapped to `tos-api/src/xbios/mfp.rs` `jdisint`/`jenabint`;
  `disable_mfp_interrupt`, `enable_mfp_interrupt` stay `design:hardware:mfp68901`, note corrected (no longer "fall
  to the default arm"). `cargo xtask deps --check-mapping`: 2006 rows, all resolve.
- Docs: `1a-jdisint.md`, `1b-jenabint.md` ("NewTOS implementation": was / implemented, with anchors),
  `0d-mfpint.md` ("Open"), `_dispatcher.md` (MFP note).
- `TASK/XBIOS16.md` line 3.

### Step 2: build / clippy / tests

- `cargo xtask build --board qemu-virt`: OK; `--board rpi4`: OK; `--board rpi4 --release --features
  bios-arg-trace`: OK (sha256 `da792198efecce8ba84b3d290c64420d5a9e85b1f5923507d7d18336d5a04dbd`, gitignored,
  agent scratch). Compiler warnings 64 (`tos-api`) / 93 (`kernel`), unchanged.
- `cargo clippy -p tos-api --lib --tests`: 118 warnings before (the two files at `HEAD`, restored from a copy
  afterwards) and after: new = 0; none in `xbios/mfp.rs` or `xbios/mod.rs`.
- `cargo xtask test` (full): 2655 passed, 0 failed, 7 ignored.
- `cargo xtask doc-check --staged`: 0 failures, 0 cites broken; `cargo xtask status-check --new-only`: 0 rejected.

### Step 2: developer smoke (not the tester's run)

`tosdump/probes/run-hkprobe.sh newtos` with the bios-arg-trace kernel above (log in the agent scratch, not
committed): M02-M07 and J02-J05 byte-equal to the oracle tt and falcontc logs of
`measurements/measurement-2026-11-27-xbios16-probe/runs/`; against the step-1 NewTOS log only the four J lines
changed (`0000ffdf`, `00000060`, `0000ffef`, `00000014`); `measurements/measurement-2026-11-27-xbios16-probe/method/trace-check.py` RESULT OK, 17 calls; five
`[hook]` warnings, the same as before (none for the switches).

### Step 2: tester handoff

- `HKPROBE_SCRATCH=<scratch> measurements/measurement-2026-11-27-xbios16-probe/method/run-all.sh <kernel8.img with
  --features bios-arg-trace>` into a new run dir (NewTOS side at least twice), then compare: J02 `0000ffdf`,
  J03 `00000060`, J04 `0000ffef`, J05 `00000014` on NewTOS, equal to the oracle lines; M01-M07 unchanged;
  Part I unchanged on NewTOS (all `00000000`; oracle 2/0 is the pending `Initmous` decision).
- Tables: `xbios-system-r1.tsv`, `xbios-chardev-r1.tsv`, `bios-r1.tsv` via `cargo xtask tosdump`: no new
  difference expected (the dumper refuses 0x1A/0x1B, `tosdump/core/cases.c`; nothing else changed).
- Real-Pi4-only: nothing (no hardware path).

### Step 2: proposed `docs/STATUS.md` line

2026-11-27 — XBIOS16: `Jdisint`/`Jenabint` answer EmuTOS' `d0` from the MFP mask image (`~(1 << (n & 7))`, the
IMR after the call), measured equal to the oracle tt/falcontc by `hkprobe` Part J; `Initmous` d0 waits for the owner
(commit `<hash>`).

## Step 1: what changed

- `tosdump/probes/hkprobe.c`: two new parts, run between Part M and Part P; code and case list follow `part_m`,
  so no line above it moves (three docs cite lines 93 and 132; a first version that grew the header broke them
  and its runs were discarded).
  - Part J: `Jdisint(5)`, `Jenabint(5)` (timer C, IMRB), `Jdisint(12)`, `Jenabint(12)` (RS-232 receive, IMRA),
    the two interrupts Part M already reprograms; IERA/IMRA/IERB/IMRB read in a `Supexec` callback before and
    after each call (EmuTOS only; NewTOS prints `n/a (no MFP)`); J06 = registers equal to before.
  - Part I: `Initmous(1, vdi, saved)`, `(1, NULL, saved)`, `(0, NULL, NULL)` + restore, `(3, NULL, NULL)` +
    restore; `Kbdvbase()->mousevec` read in a `Supexec` callback after each call and named saved / prt_stat /
    other. `vdi` = the VDI's parameter block `{0, 0, 1, 1}`.
  - Header line, Parts M, P, H unchanged (their log lines are byte-identical to the BIOS15 logs).
- `measurements/measurement-2026-11-27-xbios16-probe/` (new run directory): `RUNINFO.TXT`, the method scripts
  (`run-all.sh`, `compare.sh`, `trace-check.py`), the two probe binaries, six runs with repro, Part M comparison,
  side-by-side table and trace check, `manifest.sha256`.
- No product code, no crate touched.

## Step 1: measured values (`measurements/measurement-2026-11-27-xbios16-probe/RUNINFO.TXT`)

tt = falcontc on every line; each side run twice, `HKPROBE.LOG` byte-identical; `hi` = 0 everywhere.

| Case | Call | EmuTOS `d0` | NewTOS `x0` |
|---|---|---|---|
| J02 | `Jdisint(5)` (IMRB) | `0x0000FFDF` | `0x0000001A` |
| J03 | `Jenabint(5)` | `0x00000060` | `0x0000001B` |
| J04 | `Jdisint(12)` (IMRA) | `0x0000FFEF` | `0x0000001A` |
| J05 | `Jenabint(12)` | `0x00000014` | `0x0000001B` |
| I02 | `Initmous(1, vdi, saved)` | `0x00000002` | `0x00000000` |
| I03 | `Initmous(1, NULL, saved)` | `0x00000000` | `0x00000000` |
| I04 | `Initmous(0, NULL, NULL)` | `0x00000002` | `0x00000000` |
| I04r | `Initmous(1, vdi, saved)` (restore) | `0x00000002` | `0x00000000` |
| I05 | `Initmous(3, NULL, NULL)` | `0x00000000` | `0x00000000` |
| I05r | `Initmous(1, NULL, saved)` (restore) | `0x00000000` | `0x00000000` |

EmuTOS registers: before `iera=14 imra=14 ierb=60 imrb=60`; after `Jdisint(5)` `ierb=imrb=40`; after
`Jdisint(12)` `iera=imra=04`; each `Jenabint` restores; J06 `restored=1`. EmuTOS `mousevec` after I04 and I05 =
`just_rts` (the `$506` cell), back to saved after each restore; NewTOS leaves the slot.

Derived, not established (for the researcher): `Jdisint` leaves the WORD `~(1 << (n & 7))`, upper word 0;
`Jenabint` the IMR byte after the call, as `Mfpint`; `Initmous` 2 on the paths that write IKBD bytes, 0 on the
others; whether the 0 is the untouched function number and where the 2 comes from needs the disassembly.

## Step 1: build / clippy / tests

- `cargo xtask build --board rpi4 --release --features bios-arg-trace` (the run's kernel): OK.
- `cargo xtask build --board rpi4`: OK; `cargo xtask build --board qemu-virt`: OK. Warnings 64 (`tos-api`) and
  93 (`kernel`), the baseline at `b577e0cbe`: no crate is touched, delta 0.
- clippy: not run, no Rust file touched (new = 0).
- `make -C tosdump hkprobe-m68k` (`-Wall -Wextra -Werror`): OK; `make -C tosdump hkprobe-newtos`: OK, 0
  undefined symbols.
- Host tests: not run (`tos-api`, `tos-types`, `tools/xtask` untouched).

## Step 1: tester handoff

- Re-run: `HKPROBE_SCRATCH=<scratch> measurements/measurement-2026-11-27-xbios16-probe/method/run-all.sh
  <kernel8.img built with --features bios-arg-trace>` into a fresh copy of the run's runs directory, then
  `measurements/measurement-2026-11-27-xbios16-probe/method/compare.sh`. Expected: the table above on each side,
  the Part M comparison (`measurements/measurement-2026-11-27-xbios16-probe/runs/partm.txt`) all `identical`,
  `trace-check-{1,2}.txt` `RESULT OK, 17 calls checked, 0 bad`, `HKPROBE.LOG` run 1 = run 2 per side. NewTOS
  `BOOT-SERIAL.txt` differs between runs only after line 645 (the H02 busy-loop poll count, host timing).
- Retest set of the ticket (`xbios-system-r1.tsv`, `xbios-chardev-r1.tsv`, `bios-r1.tsv`) is for step 3; nothing
  of the product changed here.
- Real-Pi4-only: nothing.

## Step 1: proposed `docs/STATUS.md` line

2026-11-27 — XBIOS16 step 1: `hkprobe` Parts J and I measure `Jdisint`/`Jenabint` (IMRA 12, IMRB 5) and
`Initmous` on the pinned oracle (tt = falcontc: `Jdisint` `0xFFDF`/`0xFFEF`, `Jenabint` the IMR `0x60`/`0x14`,
`Initmous` 2 with IKBD bytes, else 0) and NewTOS (function number; `Initmous` 0); spec step next
(`measurements/measurement-2026-11-27-xbios16-probe/RUNINFO.TXT`, commit `<hash>`).

## Out-of-scope observations

- `cargo xtask build` with `CARGO_TARGET_DIR` set fails in `programs/build.sh` (it looks for the archive under the
  worktree's `target/`); worked around with a symlinked `target/`, not changed.
- NewTOS `note_installer` warns "installed mousevec" also when `Initmous` re-installs the default ret stub the slot
  already holds (`tos-api/src/xbios/mod.rs:193@note_installer`).
