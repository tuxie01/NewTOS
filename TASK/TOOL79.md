# TOOL79 — AES tables can never compare equal: `ap_private` word order and `ap_planes`

Status: IMPLEMENTED (2026-12-23) | Priority: P2 | Commit: self | Missing: the tester run of the seven AES tables against the pinned oracle

Type: researcher (comparison rule and the COMPATIBILITY wording), then developer for the descriptor, then tester.
Source: LEGACY02 part B, finding LEGACY02B-001 (docs/audits/2026-12-21-legacy02-part-b.md). Owner decision
2026-12-21: P2, because without it no AES acceptance can be read from a tosdiff verdict.

## Facts

- All seven AES tables, 271 cases, differ in every case against the pinned oracle (measured at c1e3c6e8b in the
  LEGACY02 part B run). Every cell the AES tickets ask about is equal; the difference is always the same two places
  in the AESGLOBAL record.
- `global[3..4]` (`ap_private`): `appl_init` writes it as one native 32-bit store at byte 6
  (`tos-api/src/aes/appl.rs:157@write`). On the m68k that gives `0, 0x1143`, on AArch64 `0x1143, 0`. The record
  descriptor in `tosdump/core/record.c` compares the two words as value cells, word by word. The dump header
  (format 3, bytes 20-23) already records the word order.
- `global[10]` (`ap_planes`): the device's plane count, 4 on the oracle's TT profile, 16 or 32 on NewTOS. No NewTOS
  profile has 4 planes.
- `docs/COMPATIBILITY.md` fixes "LONG over two WORDs, low word first" for `int_in`/`int_out`/`ptsin`/`ptsout`, and
  the AESGLOBAL exception states the layout and the 4-byte fields, but not the word order of a LONG within it.

## Work

1. Researcher: decide from EmuTOS (`aes/gemaplib.c`, `include/aesdefs.h` and the GLOBAL layout) and
   `docs/COMPATIBILITY.md` how a LONG inside AESGLOBAL is compared on a LP64 target, and whether `ap_planes` is a
   device parameter (as the plane count in the VDI tables) or a value to match. Write the rule into
   `docs/COMPATIBILITY.md` and the comparison-rule documentation of tosdump.
2. Developer: the record descriptor reassembles `global[3..4]` as one LONG by the header's word order and classes
   `global[10]` per the rule. No change to what NewTOS writes unless the rule says the value itself is wrong.
3. Tester: rerun all seven AES tables against the pinned oracle.

## Acceptance

- The seven AES tables compare with the cells that remain different named one by one; a table with no other
  difference reports EQUAL.
- `docs/COMPATIBILITY.md` states the AESGLOBAL LONG rule with its EmuTOS cite.
