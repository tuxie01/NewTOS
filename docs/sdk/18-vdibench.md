# 18 — VDIBENCH: per-call VDI timings

As of 2026-12-21, TASK/TOOL78. VDIBENCH 3.2 is the owner's own GEM
benchmark from the TT4X project: it times one VDI function (and a few AES
window and dialog calls) at a time with one set of attributes, in three 2 s
windows per test, and writes a result file (`.VBR`) that a later run loads as
its baseline and compares with, test by test. The same source runs on the TT
(68k build, TT4X tools/tests/vdibench) and, with six NewTOS patches, natively
on NewTOS, so a NewTOS run and a TT run compare per test where both have it.
Evidence of the first QEMU runs:
`measurements/measurement-2026-12-21-tool78/RUNINFO.TXT`.

## 1. Files

| Where | What |
|---|---|
| `sdk/apps/vdibench/upstream/` | the original files, tracked **unchanged**: `vdibench.c` (3.2), `outname.c`, `outname.h` (the result-file naming module of TT4X) |
| `sdk/apps/vdibench-sources.sha256` | where each original comes from, and its sha256 |
| `sdk/overlays/vdibench/*.patch` | the NewTOS patches, applied in name order; each one's header says why it exists |
| `sdk/apps/build-vdibench.sh` | checks the originals, applies the patches to a copy, builds both programs |
| the subfolder build of `sdk/apps/vdibench/`, made by the build | the output (not tracked): the patched copy in its subfolder src, `VDIBENCH.NAP`, `VDIBAUTO.NAP` |

The originals are tracked, unlike the vendored trees of QED or HypView,
because they have no public download (owner's own program).

## 2. Build

```sh
sdk/apps/build-vdibench.sh        # needs libc, gemlib, libm and the compiler runtime built (00-quickstart §2)
```

It stops when an original differs from `sdk/apps/vdibench-sources.sha256`, or
when a patch does not apply exactly (no fuzz, no offset). Flags as the TT4X
Makefile: `-O2 -Wall -Wextra`, gemlib and libm, through `sdk/bin/newtos-cc`;
the build is warning-free. `BUILD_INFO` is `clang <version> -O2 -Wall -Wextra,
NewTOS AArch64` — shown in the About box and written into the `program:` line
of every `.VBR`, which is how a NewTOS result file is told from a TT one.
Two builds from the same checkout give byte-identical programs. Between two
checkouts they can differ in one string: `libc.a` carries the path of the
checkout it was built in (an `assert` file name in mintlib's `realloc.c`).

Two programs come out of the one patched source:

| Program | What |
|---|---|
| `VDIBENCH.NAP` | the program as on the TT: menu (German, as the original), test run, save, load baseline, compare, system info |
| `VDIBAUTO.NAP` | the same with `-DVB_AUTORUN` (patch 0006): one run without any input — test, save under the preset name, load that file back as the baseline, check that every test reads back equal, compare, end. Alerts and both result tables go to `VDIBAUTO.LOG`; the exit code is the verdict |

## 3. The patches

| Patch | Why |
|---|---|
| `0001-gem-trap-pointer-width.patch` | The VDI trap is 68k assembler; on NewTOS it is `svc #2`, `x0` = 115, `x1` = the parameter block ([05](05-abi-pitfalls.md) A1). A pointer in `contrl[]` and in an MFDB takes the caller's pointer width: the second `vro_cpyfm` pointer is at `contrl[11]` on LP64, the MFDB WORD fields start at word 4 (kernel: `tos-api/src/vdi/mod.rs` `contrl_ptr`, `tos-api/src/vdi/raster.rs` `Mfdb::read`). |
| `0002-lp64-32-bit-values.patch` | `unsigned long` has 64 bits on LP64: FNV-1a and xorshift32 need 32-bit wrap-around, or the self-test hashes and the coordinates of every drawing test would differ from the TT build; page-0 system variables and cookie slots are 32-bit LONGs ([05](05-abi-pitfalls.md) B1, B2). |
| `0003-timebase-without-mfp.patch` | There is no MFP. The clock is `_hz_200` alone, the original's own fallback (5 ms unit; the 2 s windows and the pro-rata last block are unchanged). The check reason is the new 5, "kein MFP". |
| `0004-mem-blit-source-32-planes.patch` | The memory source of the `vro_cpyfm … mem` tests held 8 planes; NewTOS draws in 16 or 32, so it holds 32 now (same fill formula). |
| `0005-outname-aes-binding.patch` | `outname.c` has its own 68k AES binding for `appl_init`/`shel_read`/`appl_exit`; on NewTOS they go through gemlib. VDIBENCH does not take that path, but it must compile. |
| `0006-autorun.patch` | The unattended run of `VDIBAUTO.NAP` (QEMU `raspi4b` has no input). Only under `#ifdef VB_AUTORUN`. Exit codes: 0 OK, 2 no results, 3 no file name, 4 read back incomplete, 5 values differ. |

Every patch keeps the 68k code under `#else` (or writes the index as an
expression that gives the original number on the 68k), so the patched source
still describes the TT build.

## 4. What a NewTOS `.VBR` says differently

The format (`VDIBENCH results 2`) and the test list (48 tests) are those of
3.2; a TT `.VBR` loads as a baseline on NewTOS and the other way round.
Header lines that read differently on NewTOS:

| Line | On NewTOS | Why |
|---|---|---|
| `program:` | `… clang <version> -O2 -Wall -Wextra, NewTOS AArch64` | `BUILD_INFO` (§2) |
| `timebase:` | `_hz_200 (1/200 s) (check 5, 0)` | no MFP timer C (patch 0003); the TT has 26 µs steps, NewTOS 5 ms — over a 2 s window the pro-rata block makes that 0.25 % at most |
| `cpu:`, `fpu:` | `none 0`, `none $00000000 (?)` | NewTOS publishes no `_CPU`/`_FPU` cookie (`tos-api/src/cookie.rs` `seed_defaults`, ADR-012) |
| `mch:` | `_MCH $FFFFFFFF` | `_MCH` = `MCH_NOHARD` |
| `tt4x:`, `nvdi:` | `no` | no TT4X or NVDI cookie |
| `selftest:` | other hash values than the TT | the hashes depend on the resolution and on what the VDI answers |

VDIBENCH 3.2 prints no CPU cycle figures, so the port has none to drop.

## 5. On the card

Copy `VDIBENCH.NAP` (and, for an unattended run, `VDIBAUTO.NAP`) into a
folder of its own, for example `C:\VDIBENCH\`: the result file goes into the
folder of the program (`VDIBENCH.VBR`, then `VDIBEN01.VBR` .. `VDIBEN99.VBR`;
nothing is overwritten), or into the root of the boot drive when that folder
cannot be written. Start it with a double-click. To compare with a TT run,
copy the TT's `.VBR` beside it and use *Datei → Baseline laden…*, then
*Extras → Vergleich mit Baseline*.

On a real card copied in the Finder or with `cp`, remove the AppleDouble
files (`cp -X`, or `dot_clean -m` on the volume; [06](06-image-and-testing.md)).
In QEMU, put it on a card with `tools/mkcard.sh` and start `VDIBAUTO.NAP`
with a `#Z 01 C:\VDIBAUTO.NAP@` line in `NEWDESK.INF`; the end marker in the
serial log is the shell's `sh_ldapp: 'C:\VDIBAUTO.NAP' exited with rc=<n>`
(`measurements/measurement-2026-12-21-tool78/method/run.sh` does exactly that, with `vdiplanes=16`
and `vdiplanes=32`).

The real-Pi run is the owner's; it is on the Pi test sheet of
TASK/PITEST02.md.
