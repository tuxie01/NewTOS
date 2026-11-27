# BIOS22 — receipt (developer): the `bcon*_vec` tables served per process

Role: developer
Agent: developer-bios22 (Opus, agent a0ddd1d14851f7f0e)

Date 2026-11-27. Branch `bios22` from `main` @ `7179fd207`, in the harness worktree
`.claude/worktrees/agent-a0ddd1d14851f7f0e` (the isolation of this run refuses git operations outside it, so
`git worktree add` to `target-agents/agent-a0ddd1d14851f7f0e/wt` was not possible; the worktree's `target/` is a
symlink into `target-agents/agent-a0ddd1d14851f7f0e/wt-target`, and every log, smoke run and the clippy baseline
lie in this agent's directory under target-agents, gitignored). Spec `docs/api/bios/_bcon-vec-contract.md`
sections 9-14 (decided), ADR-031 amendment 2026-11-27 (`docs/MEMORY.md`), the three owner-decision sections of
`TASK/BIOS22.md`. EmuTOS read: `references/emutos/bios/bios.c:905-1010,1143-1162`, `bios/chardev.c:25-110`,
`bios/serport.c:995-1002`, `bdos/console.c:140-582`, `bdos/bdosmain.c:596-645`, `vdi/vdi_esc.c` (the `bios_conws`
callers), `vdi/vdi_input.c:199-220`, `vdi/vdi_mouse.c:195-211`.

## What changed

Code:

- `tos-api/src/bios/bconvec.rs` (new), the whole mechanism:
  - the tables (`Table`, addresses `$51E/$53E/$55E/$57E`), the 20 routines (`Routine`, stub ids 0-19), their
    boot contents (`DEFAULTS` = `bios/chardev.c:30-45` with slot 1 = the AUX entry, Q6), `write_cells` (the
    loader's 32 cells, LE LONGs at 2 mod 4), `write_stubs` (20 stubs of 7 words in 32-byte steps at
    `STUB_PAGE_VA + 0xA0`, `BCONVEC_STUB_AREA_VA`; encodings checked with clang + llvm-objdump);
  - `s_newtos_bconvec`, the stubs' entry `Ssystem(2024, id, handle, what)`: the routine's native behaviour on its
    device entry (`chardev::slot_entry`), no cell read (9.8); a `bconin` routine restarts the stub's `svc` for a
    queued `kbdvec` byte like the trap's `Bconin` (open point 8: sound, the stub's `svc` is an ordinary trap);
  - `patched` (S10: 32-bit compare with the default stub, never a dereference; handles 0..5 only, so cells 6/7
    are never read, R5);
  - class T: `trap` / `trap_or` (the BIOS dispatcher's four arms) post `Request::Trap` for a patched cell of the
    running EL0 process;
  - class G (R1 A): `Ctx` with `bconstat`/`bconin`/`bconin_give_way`/`bconout`/`bcostat` as `async fn`s; `run`
    runs a console call natively to its end on the kernel stack when the process has no patched cell (the
    native path), otherwise as a heap state machine (`Pin<Box<dyn Future>>`) that stops at a patched cell
    (`Request::Console`) or at a read that must give way to the `kbdvec` hook (`Request::GiveWay`, so routines
    already called are not called again by a restart), kept per process and upcall depth; `resume` re-enters
    it; `release_slot` drops it at process exit;
  - class K: `note_native` and the helpers `note_form_bell`, `note_vt52_writer`, `note_key_poll` (9.7).
- `tos-api/src/gemdos/console.rs`: the BDOS console layer (`constat`, `conbrk`, `conout`, `tabout`, `getch`,
  `getch_restartable`, `cgets`, `backsp`, `newline`, `io_cookdout`, `rawio_body`, `DeviceLineIo`) as `async fn`s
  over `Ctx`, in the EmuTOS call order; every GEMDOS console/device entry (`cconin` .. `cauxos`, `cconrs`,
  `cconws`, `crawio`, `device_read`, `device_write`) through `bconvec::run`. `Bconout` gets the whole WORD for a
  routine (`references/emutos/bdos/console.c:263-273`); natively its low byte as before. `edit_line`/`LineEditIo` (the kernel selftest's
  API) are unchanged, through a ready adapter. `rawio` (VDI `v_curtext`) is class K (`run_native`).
- `tos-api/src/bios/mod.rs`: `pub mod bconvec;` and the four character arms through `bconvec::trap_or`
  (line-neutral).
- `tos-api/src/bios/chardev.rs`: `slot_entry` `pub(crate)` (line-neutral).
- `tos-api/src/bdos/process.rs`: `Disposition::BconReturn { prev_super }` and `Disposition::ConsoleResume
  { prev_super }` with their tags; `free_slot` calls `bconvec::release_slot`.
- `tos-api/src/bdos/process/loader.rs`: `populate_sysvars` writes the cells (one line), `ensure_stub_page` the
  stubs; tests in a new module at the end of the file.
- `tos-api/src/bdos/process/hooks.rs`: `Kind::PassedNatively(Table, NativeCaller)`, `NativeCaller`,
  `note_passed_natively`, four warning keys after `IKBD_KEY` (`BCON_KEY0`), the warning text — all after the
  last cited line of the file (see the note on anchors below).
- `tos-api/src/gemdos/ssystem.rs`: mode 2024 dispatched to `bconvec::s_newtos_bconvec` (R3: one mode, the id
  as argument).
- `tos-api/src/aes/form.rs`, `tos-api/src/vdi/escape.rs` (`puts`, `vs_curaddress`), `tos-api/src/vdi/input.rs`
  (`read_key_word`, `try_read_key_word`): one class K call each.
- `kernel/src/arch/aarch64/exceptions.rs`: the trap tail checks `bcon_request` before the completion tail
  (`if !bcon_request(frame) && complete_call_tail(..)`, line-neutral); `deliver_pending_kbdvec` takes
  `console_resume`; `handle_psigreturn` hands `BconReturn`/`ConsoleResume` to `bcon_psigreturn`; new at the end
  of the file: `kbdvec_disposition`, `bcon_request`, `deliver_bcon_request` (the slot upcall: super state on,
  `x0`/`x1`, mask bit 0, nesting bound `MAX_UPCALL_NEST`), `bcon_psigreturn` (T: low 32 bits sign-extended;
  G: `bconvec::resume`, then the ordinary `complete_call_tail` or the next upcall).
- `kernel/src/dbg_biostrace.rs` (`bios-arg-trace`): a BIOS call that becomes a slot upcall is recorded with
  `-> upcall` instead of its placeholder result.

Tests: `tos-api/tests/bios22_bcon_vec.rs` (new, 18 cases: B01 classes, stub words, `Ssystem(2024)`, B02, class T
status cells and the `Bcostat` swap, B08, B04/B05/TAB, B06, B07, `Cprnout`, unpatched cells of a served call,
EL1 callers, exit drops a suspended call, a nested call at its own depth, class K warning once per table and
process, the dispositions); unit tests in `bconvec.rs`, `loader.rs` (`bios22_tests`), `hooks.rs`
(`bios22_tests`); `gemdos_ssystem_sysinfo.rs` and `gemdos_ssystem_cpuinfo.rs` pin the first free mode at 2025.

Probe and tables: `tosdump/probes/bvprobe.c` (contract section 12, B01-B14, one source, per-side prologue),
`tosdump/build-bvprobe-newtos.sh`, `tosdump/probes/run-bvprobe.sh`, `make` targets `bvprobe-m68k`/`bvprobe-newtos`
(`tosdump/Makefile`), the `BVPROBE.PRG` entry of `tools/hatari-oracle.sh` (line-neutral);
`tosdump/cases/bios-bconvec-r1.tsv` (new, 32 `peek` cases, `PTR_RAM`), noted in `tosdump/cases/COVERAGE-BIOS.md`.

Docs: `docs/api/_super-state.md` S10 and S11 (contract 10.2, verbatim), `docs/DEVIATIONS.md` both rows of
contract section 11 (section "XBIOS, keyboard, system variables"), `docs/api/gemdos/154-ssystem.md` (mode 2024,
the first free number now 2025), `docs/analysis/deps/mapping.tsv` (rows `bconstat`/`bconin`/`bconout`/`bcostat`
-> `bconvec.rs trap`, `chardev_init` and `init_bconmap` -> `bconvec.rs write_cells`). Anchor-only line-number
updates in 17 docs (see below).

## Spec sections satisfied

9.1 (cells, 20 stubs, equality classes), 9.2 (T and G served, K warned, `Midiws` and kernel diagnostics native),
9.3 (super state, `x0`/`x1`, low 32 bits sign-extended, new `Disposition`), 9.4 (per process), 9.5 (no mask,
bound 8 then `Pterm(-998)`, chaining reaches the native path), 9.6 (handles 6+ read no cell, `Bconmap` writes no
cell), 9.7 (four keys per process, no warning for served or for cells 6/7), 9.8 (the stub's native routine),
10.2 (S10/S11 entered), 11 (both rows), 12 (the probe), 13 R1 A / R2 (a) / R3-R5 defaults, 14 (rows).

## Build, clippy, tests (real output)

- `cargo xtask build --board qemu-virt`: OK; `--board rpi4`: OK; `--board rpi4 --features bios-arg-trace`: OK.
  Build warnings `tos-api` 64, `kernel` 93 on both boards = the baseline of `7179fd207`; none in a touched file.
- Clippy: `cargo clippy -p kernel --features board-qemu-virt|board-rpi4`: `tos-api` (lib) 73, `kernel` (lib) 121;
  `cargo clippy -p tos-api --tests`: lib 73, lib test 78, per-test counts equal. Baseline (the same commands on
  the `7179fd207` sources in this worktree): identical. **New: 0.**
- `cargo xtask test` (full tier): rc 0, **2649 passed / 0 failed / 7 ignored**.
- `cargo xtask doc-check --staged`: 0 broken by this commit (4 legacy ignored). `cargo xtask deps
  --check-mapping --staged`: 0 problems.

Smoke runs (developer, not acceptance; outputs in this agent's directory under target-agents, gitignored):

- Oracle tt, `tosdump/probes/run-bvprobe.sh emutos tt`: B01 `eq=0 1 2 3 0 0 0 0 | 8 9 10 11 0 0 0 0 | 16 17 18 19 20 0 0 0 | 24 25 26 27 28 29 30 30`,
  B02 `calls=1 result=7 (5,0x41)`, B04 `(2,0x61) (2,0x62) (2,0x63)`, B05 `(2,0x164)`, B06a 3 calls result 3,
  B06b 1 call result 0, B07 5/5 and -1/-1, B08 0 calls, B09 `A..D`, B10 `super1=0`, B11 `80000001 neg=1`,
  B12 `calls=1 (5,0x42)`, B13 0 calls, B14 `calls=6` ESC H ESC f ESC E.
- NewTOS, QEMU raspi4b, rpi4 debug kernel with `bios-arg-trace`, `run-bvprobe.sh newtos`: **every line equal to
  the oracle's except B12 `calls=0` and B14 `calls=0`** (the two documented differences), B09b
  `child rc=64538` (`Pterm(-998)` as a UWORD); BOOT-SERIAL has exactly one `[hook] warning: slot 0 ... patched
  bconout_vec = 0x1a090f8; the VDI VT52 escape writer passes it natively ...` and the `[biostrace]` lines
  `13:0x03 Bconout w:0x0005 w:0x0041 -> upcall`; `BVPROBE.NAP' exited with rc=0`, desktop up.
- Oracle tt, `tools/hatari-oracle.sh tt DUMPBIOS.PRG tosdump/cases/bios-bconvec-r1.tsv`: all 32 cases ran.

## Tester handoff

- **Probe** (acceptance B02, B04, B01; B12/B14 documented differences): `tosdump/probes/run-bvprobe.sh emutos tt
  <out>`, `... emutos falcontc <out>` (falcontc not run by me), `... newtos <out> <kernel8.img>` with
  `cargo xtask build --board rpi4 --features bios-arg-trace`. Expected: NewTOS = oracle on B01-B11 and B13;
  B12 oracle `calls=1 (5,0x42)`, NewTOS `calls=0`; B14 oracle 6 calls, NewTOS `calls=0` and **one**
  `[hook] warning` line for `bconout_vec` (VDI VT52 escape writer); B09b NewTOS `child rc=64538`, oracle `n/a`.
  B01's line is the equality-class signature; slot 1 differs per oracle profile by value only.
- **Tables, no newly differing case**: `bios-r1.tsv`, `bios-core-r1.tsv`, `xbios-chardev-r1.tsv`,
  `xbios-system-r1.tsv`; `bios-sysvars-r1.tsv` unchanged (frozen references). **New** `bios-bconvec-r1.tsv`:
  32 `PTR_RAM` cases; its oracle references (tt, falcontc) are not in the tree yet — the run produces them
  (`EMUTOS-1a7484ab-BIOS-bconvec*`, name proposed).
- **APITEST**, a boot of both boards (the qemu-virt kernel was built, not booted by me).
- **Host tests**: `tos-api/tests/bios22_bcon_vec.rs`; the native path of every console call is the same code
  (`run` polls the state machine once on the stack), covered by the existing console, typeahead, FS11 and
  KEYS02 tests.
- **Real Pi 4 only**: nothing hardware-specific; the upcall path is the board-independent trap code. The usual
  owner round.
- **Not exercised by any case**: a `Bconin` routine that chains to its stub while a `kbdvec` hook has bytes
  queued (open point 8 of the contract), and a served GEMDOS read that gives way (`Request::GiveWay`); both need a
  `kbdvec` hook and a patched `bconin`/`bconstat` cell at once.

## Proposed `docs/STATUS.md` line

`2026-11-27 — BIOS22: the bcon*_vec tables ($51E-$59D) are served per process: 20 stubs in the cells, the BIOS
trap and the GEMDOS console/device calls call a patched cell as an EL0 upcall in super state (the GEMDOS calls as
resumable state machines), AES/VDI callers stay native with one warning per table (BIOS24). Probe bvprobe;
DEVIATIONS rows for per-process tables and the class K callers. (<commit>)`

## Notes for the lead

- **Anchors without TOOL49.** The commit moves cited lines in 34 cites of 17 docs (`TASK/BIOS04.md`,
  `TASK/BIOS20-STATUS-UNFINISHED.MD`, `TASK/SPEC07.md`, `TASK/V34.md`, the contract, `_sysvars-contract.md`,
  `_sysvars-counters-contract.md`, `0e-iorec.md`, `11-random.md`, `22-kbdvbase.md`, `_dmasound-group.md`,
  `_psg-group.md`, `docs/audits/2026-11-06-v18-t2-vdi-text.md`); their line numbers were rewritten by a script
  that maps each old line through the `HEAD` -> index diff of the cited file (anchor-only edits, no other text).
  DONE receipts cite `exceptions.rs`, `chardev.rs`, `bios/mod.rs`, `loader.rs`, `hooks.rs` and `ssystem.rs` with
  no slack left (e.g. `TASK/BIOS07-STATUS-DONE.MD:37` `exceptions.rs:1396@JUST_RTS`, already 5 off), and no role
  may edit them, so the edits in those files are line-neutral before the cited lines and the new code sits at
  the files' ends. TOOL49 (`--fix-anchors`, OPEN) would make this mechanical.
- **Warning keys (9.7 / R4).** Four keys, one per table, as decided; they are keyed by `bconvec::Table`
  (`Kind::PassedNatively`) instead of new `Hook` variants: adding variants to `Hook` moves `SwvVec` in
  `PAGE0_HOOKS` (cited by `TASK/BIOS17-STATUS-DONE.MD:13`, `hooks.rs:284@SwvVec`, already 5 off). Observable
  text and once-per-table-and-process unchanged.
- **mapping.tsv.** `protect_v`/`protect_ww` are layer `ext` (`util/miscasm.S`) with no `def` row in `edges.tsv`,
  so they cannot have rows; their part is in the rows of the four callers (`bconvec.rs trap`).

## Rework 2026-11-27: the references of `bios-bconvec-r1.tsv` frozen

On the lead's handover after the tester's PASS (`8fe888eea`): the two oracle dumps the tester produced are now
in `tosdump/reference/`, bytes unchanged (copied from the run's references directory in the main tree):
`EMUTOS-1a7484ab-BIOS-bconvec.BIN` (tt) sha256 `7ee85e569c38f6629c751537f4b30b9d783c4df80a5ba8163b3b9b0e241becf0`,
`EMUTOS-1a7484ab-BIOS-bconvec-falcontc.BIN` sha256 `a70ab34ae333f91e86b3be7909b4fd1bc5fe1ec1b2c04128bfdbe3fd4f0254f5`
(both 10272 bytes, as the run's `RUNINFO.TXT` line 62 records), and their dumper logs as
`EMUTOS-1a7484ab-BIOS-bconvec.LOG` / `-falcontc.LOG` (the run's `bconvec-tt.LOG` / `bconvec-falcontc.LOG`, sha256
`457fa80ab27f7974251d61e51fc5e93340621af63b2635f5ad49194b7419667b` each; `BIOS.TSV: 32 cases, CRC C691FAF3`, the
CRC of the committed table). Listed in `docs/TOS-REFERENCE-DUMPER.md` (the peek section and the DUMPBIOS row) and
in `tosdump/cases/COVERAGE-BIOS.md`. The table itself is unchanged (its CRC binds the dumps).

## Out-of-scope observations

- `docs/api/bios/_bcon-vec-contract.md` sections 10 and 11 still say the amendments and rows are "not entered".
- The GEMDOS tracer (`gemdos-trace`) and `svc-seq-trace` record a suspended class G call with its placeholder 0.
- `Crawio`'s CON write now goes through the CON entry (`Console::bconout`) instead of `console_write_byte`
  directly: identical while the CON entry is the built-in one (contract out-of-scope 11).
- Pre-existing build warnings (64/93) and clippy warnings (73/121/78) untouched.
