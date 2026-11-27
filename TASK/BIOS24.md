# BIOS24 — The AES and VDI character callers (class K) call a patched `bcon*_vec` slot

Status: OPEN (2026-11-27) | Priority: P3

Type: researcher (spec gate), developer, tester. Owner decision 2026-11-27, follow-up of TASK/BIOS22.md (option
R2 (b) of `docs/api/bios/_bcon-vec-contract.md` section 13).

## Facts

- TASK/BIOS22.md serves the `bcon*_vec` tables for the BIOS trap (class T) and the GEMDOS console and device calls
  (class G). The owner chose R2 (a) for v1: the class K callers are not served, a patched slot they pass natively is
  warned once per table and process (ADR-031 amendment 2026-11-27, item 4), and `docs/DEVIATIONS.md` gets the
  conditional second row of the contract's section 11.
- Class K callers (contract section 9.2): the AES form-dialog bell, the VDI VT52 escape writer and `v_curtext`, the
  VDI key polls. On EmuTOS they reach the routine for every byte or poll. Each sits inside a loop of kernel code;
  serving it needs the resumable mechanism of R1 A, one state machine per site.

## Work

1. Researcher: confirm the class K sites and their EmuTOS call order against the pinned source; state per site
   what a resumable form needs. Revisit whether a ported program needs this; if none does, report that to the owner
   before the developer starts.
2. Developer: serve the sites with the BIOS22 mechanism; remove the class K warning and the DEVIATIONS row.

## Acceptance

- Case B14 of the BIOS22 probe (`v_exit_cur` with a patched `bconout_vec[2]`) shows the routine called for the six
  bytes on NewTOS as on the pinned oracle, and the warning line is gone.
- The form-dialog bell and a VDI key poll reach a patched slot, measured the same way on both sides.
- Existing tables and frozen references unchanged; `cargo xtask test` green.
