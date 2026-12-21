# LEGACY03 — three small follow-ups of the LEGACY02 sweep

Status: OPEN (2026-12-21) | Priority: P4

Type: developer (test check and comment), the lead or a researcher for the two documents, then tester. Source:
LEGACY02 findings LEGACY02A-001, LEGACY02B-002 and LEGACY02B-003 (docs/audits/2026-12-21-legacy02-part-a.md,
docs/audits/2026-12-21-legacy02-part-b.md). Owner decision 2026-12-21: end of the queue.

## Work

1. **LEGACY02A-001, the `ins_devices` self-test.** Check (1) of `programs/desktop/src/ins.rs:1115@selftest`
   ("ins_devices on a complete desktop reports no change") assumes the card's desktop icons match the drive map. On
   the standard card `NEWDESK.INF` carries disk icons C to F while QEMU's map holds only C:, so the check fails on
   every run although the product follows EmuTOS's `remove_drive` path (`desk/deskins.c:290-333`). Make the check
   self-contained: establish its precondition first (one `ins_devices()` call), or assert against
   `dos_sdrv(dos_gdrv())`.
2. **LEGACY02B-002, a stale comment.** The comment above `tos-api/src/aes/shell.rs:167@gl_changerez` says the shell
   loop ignores the field; `tos-api/src/aes/shell.rs:679@sh_main_continue` ends the loop on it and A106 restarts the
   AES on it. Correct the comment.
3. **LEGACY02B-003, two documents describe A76's fixed defect.** `docs/COMPATIBILITY.md` ("Resource-block ownership
   (A76)") still calls the `Kind::Rsc` refusal in `usermem::free` a defect, and the `docs/DEVIATIONS.md` row
   "`Mfree(ap_rscmem)` on the block `rsrc_load` returned" still lists it. At main `Mfree` frees the block like any
   other and tells the AES (`tos-api/src/gemdos/memory.rs:188@note_user_free`, `4513486c7`; in-crate `mfree_tests`).
   Correct COMPATIBILITY and remove the DEVIATIONS row.

## Acceptance

- The `selftest-desk` run on the standard `tools/mkcard.sh` card reports PASS for all four desktop self-tests.
- Host tests `aes_shel_write_reschng` and `aes_a106_restart` pass; doc-check clean on both documents.
