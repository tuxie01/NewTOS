# TOOL78 — VDIBench 3.2 as a native NewTOS program: per-call VDI timings on QEMU and the Pi

Status: IMPLEMENTED (2026-12-21) | Priority: P2 | Commit: self | Missing: tester acceptance of the QEMU run and the rebuild; the real-Pi run of the owner (TASK/PITEST02.md)

Type: developer (port through the SDK), then tester. Spec: n/a, test program. Owner request 2026-12-21.

## Facts

- VDIBench is the owner's own GEM benchmark from the TOSX/TT4X project. It times one VDI function at a time with
  one set of attributes (2 s time windows, spread). It writes a result file (`.VBR`) and compares it with a
  baseline, so two runs can be diffed per call.
- Sources, read only (outside this repository):
  - `/Volumes/Daten/Development/Taifun2/tf-bench/vdibench-3.2/vdibench.c` (version 3.2, 2026-11-15) with
    `vdibench-3.1-to-3.2.diff`. This is the version to port.
  - `/Volumes/Daten/Development/TOS3.06/tt4x/tools/tests/vdibench/` (version 3.1 with its `Makefile`, git-tracked in
    that repo, tickets VDI00/VDI00b/VDI00c there).
  - `/Volumes/Daten/Development/Taifun2/tf-bench/vdibench-3.2-quick/` (short variant).
- Today the speed evidence on NewTOS is txbench (QEMU icount, text only) and Fbench on the Pi. TASK/V41.md leaves
  the speed of skewed text to the Pi. A per-call table would settle such questions per VDI path.

## Work

1. Bring the 3.2 source in as the other ports do: the original unchanged with a sha256 record, NewTOS changes as
   named patch files, a build script beside the other app builds (`sdk/apps/`, `docs/sdk/`). Native AArch64 through
   the SDK (LP64, ADR-019); no m68k build.
2. Port only what NewTOS needs: the timer source (the 200 Hz counter or the NewTOS equivalent the SDK offers),
   CPU-clock cycle figures (meaningless on the Pi: drop or mark them), TT/NVDI-specific system info. The case list
   and the `.VBR` format stay as in 3.2, so results compare with the owner's TT runs where a case exists on both.
3. Run it once in QEMU at 16 and at 32 planes; record the `.VBR` files in a run directory.

## Acceptance

- The program builds from the recorded original plus patch files, byte-reproducibly from the same checkout.
- In QEMU raspi4b it runs every case at 16 and at 32 planes without a crash and writes a `.VBR` that its own
  baseline compare reads back.
- `docs/sdk/` names the program, its patches and how to put it on the card.
- The real-Pi run is the owner's; it joins the next Pi test sheet (TASK/PITEST02.md).
