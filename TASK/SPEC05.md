# SPEC05 — Decide the four `DEVIATIONS.md` rows with no live ticket

Status: OPEN (2026-11-11) | Priority: P3

Type: decision (no code). From the inventory snapshot docs/analysis/inventory-2026-11-11.md, gap G14 (T12).

## Facts

- Rows whose status says "no ticket": `docs/DEVIATIONS.md:25` (AES drawing bypasses the VDI trap; V35 DONE), `:33` (`vex_butv/motv/timv` before a `v_opnwk`; V53 DONE), `:34` (pointer frozen during one long system call; V55 DONE), `:57` (`Fcreate` with a name longer than 8.3 refused where EmuTOS truncates; PORT12).
- Row 53 (`Fclose` write-back failure) names "user decision open" under HW08 (DONE).

## Work

1. Owner decides per row: sanction in `docs/COMPATIBILITY.md` (named, dated) or open a fix ticket.

## Acceptance

- Each row has a sanction entry or a live ticket in its Status column.

## Added from SPEC06 (lead, 2026-12-17)

The SPEC06 index (`docs/DEVIATIONS.md`, branch of 2026-12-17) found three more rows with neither a dated sanction nor
a live ticket; they join this ticket's decision:

- `aux_stat`/`aux_vec` read 0 on NewTOS; EmuTOS sets `just_rts` (`references/emutos/bios/chardev.c:78-79`).
  `docs/COMPATIBILITY.md` says "still 0" in the `prt_stat`/`prt_vec` paragraph with no date or owner.
- The latent 64-bit width mismatch of the AES trap selector (a note of TASK/A53.md only).
- The `#K` line conflict of the keyboard-layout paragraph ("reported, not sanctioned").

The row line numbers of the Facts section above changed with SPEC06; the rows are named by trigger in the decision.
