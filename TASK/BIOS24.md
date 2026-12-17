# BIOS24 — The AES and VDI character callers (class K) call a patched `bcon*_vec` slot

Status: PARKED (2026-12-17) | Priority: P3 | Reason: owner 2026-12-17: no ported program patches a bcon*_vec slot (spec gate cfd2bb63a); class K stays on the warning and the DEVIATIONS row | Reopen: a program patches a bcon*_vec slot and misbehaves on AES or VDI console output, or the owner schedules it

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

## Spec gate returned GAPS (2026-12-17)

Researcher `034ab71d9`, landed `cfd2bb63a`: `docs/api/bios/_bcon-vec-contract.md` section 9.2.1 (the four class K
sites K1-K4 at the pin with call order), section 13 R2 (resumable form per site), Open points 3 and 7.

- No ported program needs this: no source in `sdk/`, `programs/`, `tools/` or the card's text sources patches a
  `bcon*_vec` slot; only BIOS22's own probe does. Binary-only programs not covered.
- K2-K4 (VDI VT52 writer, `v_curtext`, key polls) fit the BIOS22 mechanism and are measurable (B14; scripted
  `bconstat`/`bconin` in sample mode).
- K1 (AES form-dialog bell) does not fit: `form_do` runs on the frozen AES fiber; it needs a second stall kind like
  `G_USERDEF` and a design for a bell routine that calls the AES while the fiber is frozen (STOP 1). Measuring it on the
  oracle needs a click into `form_do` on Hatari, which tosdump cannot inject today (STOP 2).

Waiting for the owner: serve all four, serve K2-K4 only (K1 stays on the warning), or park the ticket.

## Status history

- 2026-12-17: set to PARKED by `cargo xtask set-status` (was "Status: OPEN (2026-11-27) | Priority: P3")

## Parked (owner, 2026-12-17)

Parked on the recommendation above: no ported program needs class K; the warning and the `docs/DEVIATIONS.md` row
stay. The spec work of `cfd2bb63a` is the starting point when it reopens.
