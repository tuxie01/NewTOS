# CPANEL05 — Control Panel step 3: pages Processor, Display, Input and console; System Info is replaced

Status: IMPLEMENTED (2026-12-22) | Priority: P2 | Commit: self | Missing: tester run (all six pages at 640x480 and 1920x1080, 16 and 32 planes; every setting changed and saved)

Type: developer, then tester. After TASK/CPANEL04.md. Source: the approved design `docs/analysis/control-panel-design-2026-12-22.md` of TASK/CPANEL01.md.

## Work

1. Design section 10, step CP3: the three pages with the approved wording. The Display page keeps the room for the
   resolution choice of TASK/CPANEL02.md.
2. `CPANEL.NAC` replaces `SYSACC.NAC` in `tools/make-sd-image.sh` (owner 2026-12-22); references to System Info in the
   live docs follow.
3. Topic buttons are 128 pixels wide instead of 136 (lead 2026-12-22): with six topics the last one would overlap the
   help box, found by the raster host test of TASK/CPANEL04.md. The raster table of the design changes with it.

## Acceptance

- Every setting System Info offers can be read, changed and saved in the Control Panel.
- QEMU raspi4b: all six pages as screendumps at 640x480 and at 1920x1080, at 16 and at 32 planes.
