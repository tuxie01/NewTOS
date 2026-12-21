# TOOL78 — receipt (developer, 2026-12-21): VDIBENCH 3.2 as a native NewTOS program

Role: developer
Agent: developer-a6bae13e6f8d0ba85

Branch `tool78` from `main` @ `12d189032`, in the harness worktree
`.claude/worktrees/agent-a6bae13e6f8d0ba85` (this run's isolation refuses git commands outside it, so
not `target-agents/.../wt`). Scratch: `target-agents/agent-a6bae13e6f8d0ba85` of the main tree.
Spec: n/a (test program); `TASK/TOOL78.md`, `docs/sdk/` port conventions, ADR-019. Sources read only:
the owner's Taifun2 tree, folder tf-bench/vdibench-3.2 (vdibench.c 3.2 and the 3.1-to-3.2 diff),
and the TT4X tree under TOS3.06, folders tools/tests/vdibench (3.1, Makefile) and tools/tests/common (outname.c/h);
nothing written there.

Evidence: `measurements/measurement-2026-12-21-tool78/RUNINFO.TXT`.

## What changed

No Rust file, no kernel/tos-api/tos-types change; no NewTOS gap was found.

- `sdk/apps/vdibench/upstream/` (new, tracked): `vdibench.c` 3.2, `outname.c`, `outname.h`, byte-equal to
  the owner's files. Checked: 3.1 + the owner's diff = the 3.2 file. They are tracked, not vendored
  untracked like QED/HypView, because there is no public download and the tester's worktree would not
  find them otherwise. `sdk/.gitignore` gets the matching exception.
- `sdk/apps/vdibench-sources.sha256` (new): provenance (owner's tree, TT4X commit `cd90795a` for
  outname) and the three sha256.
- `sdk/overlays/vdibench/0001..0006-*.patch` (new): unified diffs, each with a "why" header.
  - 0001: VDI trap as `svc #2`; the second contrl pointer and the MFDB word fields at the LP64 pointer width.
  - 0002: FNV-1a, xorshift32 and the seed in 32 bits; page-0 sysvars and cookie slots read as `uint32_t`.
  - 0003: no MFP, `_hz_200` only, new check reason 5 "kein MFP".
  - 0004: memory blit source sized for 32 planes.
  - 0005: `outname.c` AES binding through gemlib.
  - 0006: `VB_AUTORUN` unattended run (VDIBAUTO.NAP only).
  Each keeps the 68k code under `#else`, or writes indices that give the original numbers on the 68k.
- `sdk/apps/build-vdibench.sh` (new). It checks the sha256, applies the patches with `patch -F0` and
  refuses offset or fuzz. It builds `VDIBENCH.NAP` and `VDIBAUTO.NAP` with `-O2 -Wall -Wextra -lm`
  through newtos-cc. BUILD_INFO is `clang <ver> -O2 -Wall -Wextra, NewTOS AArch64`.
- `docs/sdk/18-vdibench.md` (new) and the matching row in `docs/sdk/README.md`. The page names the
  program, its patches and how to put it on the card (acceptance 3).
- `TASK/TOOL78.md` line 3 is set to IMPLEMENTED.
- `measurements/measurement-2026-12-21-tool78/` (new): method, serial, results (2 .VBR, 2 .LOG) and
  screendumps.

Ticket item "drop or mark CPU-clock cycle figures": 3.2 has none (only µs and ops/s), so nothing was
dropped. The `program:` line marks every NewTOS .VBR. The TT/NVDI info reads "no" by itself, and
`_CPU`/`_FPU` are absent on NewTOS (ADR-012). Case list and .VBR format are unchanged (48 tests,
"VDIBENCH results 2").

## Build, test output

- SDK libraries built fresh in the worktree (libc, gemlib, libm, compiler-rt: all OK).
- `sdk/apps/build-vdibench.sh` printed "applied 6 patches", with no compiler warning under
  `-Wall -Wextra`. Run twice, the sha256 was identical both times:
  VDIBENCH.NAP `96695b58…95d8`, VDIBAUTO.NAP `322a3939…0808`. Note: `libc.a` embeds its checkout path
  (`assert` in mintlib `realloc.c`), so two different checkouts differ in that one string.
- `cargo xtask build --board rpi4 --release`: OK. `cargo xtask build --board qemu-virt`: OK. Both show
  the existing `kernel` warning count, 93; no Rust source was touched, so the clippy delta is 0 by
  construction. Clippy was not re-run.
- `cargo xtask test` was not run: tos-api, tos-types and xtask are untouched.
- `cargo xtask doc-check docs/sdk/18-vdibench.md docs/sdk/README.md`: clean once the run directory
  exists.
- QEMU raspi4b, release kernel, `serial=on vdiplanes=16` and then `=32`:
  - both runs ended with `exited with rc=0` after about 305 s;
  - 48 of 48 tests ran, with no crash, panic or exception;
  - both .VBR files were written and read back with 48 tests equal;
  - the compare ran and the log ends `result: OK 0`.

## Tester handoff

- **Rebuild:** run the libraries, then `sdk/apps/build-vdibench.sh` twice. Expect "applied 6 patches",
  no warnings and the same sha256 on both builds. In this checkout path, expect the sha256 values
  above.
- **QEMU run:** `measurements/measurement-2026-12-21-tool78/method/run.sh <16|32> 1800`. The script
  has the worktree path fixed in `WT=`/`A=`; adapt them for your own worktree. Expected:
  - the shell line `exited with rc=0`, with no `[PANIC]`, `[EXC]` or `[crash] slot` line;
  - the `[vdi] VDI depth: <n> planes` line;
  - `VDIBENCH.VBR` and `VDIBAUTO.LOG` on the card, with the log ending `result: OK 0` and containing
    `read back: 48 tests equal`;
  - VBR header `screen: 640x480, <n> planes` and selftest `result=OK`;
  - the 48 test lines in the order of 3.2.

  The timings are QEMU wall-clock times and vary with host load. Only the structure is a criterion,
  not the values.
- **Cross-load (optional):** a TT `.VBR` of 3.1/3.2 loads as a baseline. Same format. Not run here:
  no TT file was at hand.
- **Real-Pi only:**
  - the interactive `VDIBENCH.NAP`: menu, file selector, alerts, scroll in the text windows;
  - meaningful timings at 16 and 32 planes;
  - the comparison with the owner's TT runs.

  This is the owner's run on TASK/PITEST02. Put `C:\VDIBENCH\VDIBENCH.NAP` (+ optionally
  `VDIBAUTO.NAP`) on the card with `cp -X`.

## Proposed docs/STATUS.md line

2026-12-21 — TOOL78: VDIBENCH 3.2 (owner's per-call VDI benchmark) ported natively to NewTOS. The
originals are tracked unchanged with sha256, plus 6 named patches: trap/pointer width, LP64 32-bit
values, `_hz_200` time base, 32-plane blit source, outname AES binding, and an unattended
VDIBAUTO.NAP. `sdk/apps/build-vdibench.sh` builds it byte-reproducibly; `docs/sdk/18-vdibench.md`
documents it. QEMU raspi4b ran 48/48 tests at 16 and 32 planes, and each .VBR read back equal
(`measurements/measurement-2026-12-21-tool78/`). The real-Pi run is the owner's (PITEST02).
Commit: <hash>.

## Open for the lead

- TASK/PITEST02.md has no VDIBENCH item yet. Acceptance 4 says the real-Pi run joins that sheet, and
  TASK/ beyond my own ticket is the lead's to edit.

## Out-of-scope observations

- The 3.2 `src_mem` buffer (8 planes) is too small for 16/32-plane devices. This is fixed for NewTOS
  in patch 0004, but it is also wrong on a TT with a graphics card above 8 planes (owner's tree,
  untouched).
- `/opt/cross-mint` has no mintlib headers on this host (`math.h` missing), so the 68k arm of the
  patched source was not compile-checked.
- `vq_extnd` at 32 planes had a 58.8 % spread under wall-clock QEMU (the first test of the run).
  `-icount` would give repeatable QEMU numbers if they are ever compared between builds.
