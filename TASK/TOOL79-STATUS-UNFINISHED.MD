# TOOL79 — receipt (developer, 2026-12-23): the AESGLOBAL cells in tosdiff

Role: developer
Agent: developer-a8b66a9ada2b73b57

Branch `tool79`, fast-forwarded to `main` @ `3f4dcea02`, worktree
`target-agents/agent-a0e1e2bb17a6ad77b/wt` (6.1 GB with its build output). Only the comparison changed: nothing NewTOS
writes, no record byte, no format version, no committed reference, no Rust file.

Spec satisfied: `docs/TOS-REFERENCE-DUMPER.md` section 3, "The AESGLOBAL cells"; `docs/COMPATIBILITY.md`, "A `LONG`
inside `AESGLOBAL`, and `ap_planes`" (both `32d8c7a97`).

## What changed

- `tosdump/core/record.h`: field class `TD_FIELD_DEVICE`; `addr_cell` = `TD_ADDR_CELL_LONG` is now also allowed on a
  value field.
- `tosdump/core/record.c`: `td_aes_fields` splits `global[]` into the spec's rows: WORDs 0..2 and 9, `LONG` values
  3..8 and 13..14, device 10, address 11..12. New `td_long_cell_count` (0 for format 2) and `td_device_ok`.
- `tosdump/host/tosdiff.c`: `cmd_compare` compares a `LONG` value cell with each side's own word order
  (`global[3..4]`); new `device_check_side` and `device_check_summary`, also in `--selfcheck`. A device violation is
  its own verdict with exit 1. A format 2 dump is still compared WORD by WORD.
- `tosdump/tests/test_record.c`, `tosdump/tests/test_tosdiff.sh`: descriptor rows, cell values, and the negative tests.
- `docs/TOS-REFERENCE-DUMPER.md`, `docs/api/aes/application.md`: "not built" notes removed, field classes completed.
- Moved line anchors only: `docs/TOS-REFERENCE-DUMPER.md`, `docs/analysis/ptr-ram-rule-2026-10-28.md`, `TASK/TOOL11.md`.
  They were renumbered by a throwaway script, because `doc-check --fix-anchors` does not exist (TOOL49 is not built).

## The seven tables

Existing NewTOS dumps of the LEGACY02 part B run (`c1e3c6e8b`, format 3), not a new run. Their sha256 are in
`measurements/measurement-2026-12-21-legacy02-b/RUNINFO.TXT` lines 75-82; the first 16 hex digits were checked for all
eight. Each was compared with its reference `tosdump/reference/EMUTOS-1a7484ab-AES*.BIN`.

| Table | Before | Now | Exit |
|---|---|---|---|
| r1 | 95 of 95 | 0 of 95 | 0 |
| r1, `vdiplanes=32` | 95 of 95 | 0 of 95 | 0 |
| r2-wind | 78 of 78 | 0 of 78 | 0 |
| r2b-rlist | 15 of 15 | 4 of 15 | 1 |
| r3 | 39 of 39 | 7 of 39 | 1 |
| m05 | 5 of 5 | 0 of 5 | 0 |
| m06 | 19 of 19 | 1 of 19 | 1 |
| m07 | 20 of 20 | 0 of 20 | 0 |

Device lines: oracle 4; NewTOS 16, and 32 in the `vdiplanes=32` run.

Every cell that still differs (oracle value, then NewTOS value):

| Table | Case | Cells |
|---|---|---|
| r2b-rlist | 127, 133, 144 | `int_out[1]` 0x001F, 0; `int_out[2]` 0x003F, 0 |
| r2b-rlist | 204 | `int_out[2]` 0x0013, 0 |
| r3 | 261 | `int_out[1]` 0x001F, 0; `int_out[2]` 0x003F, 0 |
| r3 | 280, 481, 494, 574, 588 | `int_out[1]` 0x001F, 0; `int_out[2]` 0x00F2, 0 |
| r3 | 400 | `int_out[1]` 0x001F, 0; `int_out[2]` 0x0118, 0 |
| m06 | 119 | `int_out[0]` 0, 1 |

The r2b-rlist and r3 cells are the unwritten words at the end of a rectangle list, the accepted deviation of A27.
m06 case 119 (`objc_sysvar`, `ACTBUTCOL` colour 20) is listed as out of scope in
`docs/audits/2026-12-21-legacy02-part-b.md`. All of them differed before this change too.

## No other verdict changes

The comparator before (`3f4dcea02`) and after the change ran over 485 distinct dumps: every committed one, every `.BIN`
under `measurements/` in the main tree, and the LEGACY02 dumps. Each was validated and compared with the pinned or first
dump of its table, format and area; 8 dumps match no current case table and were not run.

- 477 `--validate` calls (format 2 and 3): same output and exit.
- 371 comparisons in the VDI, raster and call areas: same output and exit.
- 110 AES comparisons (61 format 2, 49 format 3): exit 1 became 0 in 5, all format 3. The remaining cells are the old
  ones without `global[10]` (and `global[3]`, `global[4]` in format 3). No device violation in any dump.

## Build and tests

- `make -C tosdump/host test`: exit 0, all sections ok; self-check ok on the 56 pinned references (`-Wall -Wextra
  -Werror`, no warning).
- Negative tests, each exit 1 with the cell named: the wrong word order in the header, one record's two WORDs swapped,
  `ap_private` changed in the low and in the high half, the neighbours `global[2]`, `[5]`, `[7]`, `[9]`, `[13]`, a plane
  count of 3, a plane count that changes within the dump.
- Mutation check, each restored afterwards: no `LONG` or WORD ever differs, 67 failures; side B read in side A's word
  order, 17; constancy check dropped, 5.
- `cargo xtask test` (full): 225 result lines, 2658 passed, 0 failed, 7 ignored.
- `cargo xtask build --board qemu-virt` and `--board rpi4`: OK, 93 `kernel` and 64 `tos-api` warnings.
- Clippy not run: no Rust file changed, so there is no delta.
- `record.c` also compiles without a warning for both dumper targets (AArch64 clang, `m68k-atari-mint-gcc`). The full
  dumpers were not linked, because their build needs the SDK libc output, which the worktree does not have.

## Tester handoff

1. `make -C tosdump/host test`: exit 0.
2. The seven tables with `cargo xtask tosdump aes tosdump/cases/<table>.tsv --out <run dir> --reference
   tosdump/reference/<reference>.BIN` (the pairs are in
   `measurements/measurement-2026-12-21-legacy02-b/method/aes-runs.sh`), QEMU raspi4b. Expected: the tables above.
   The oracle values of the A27 cells are fixed by the committed references.
3. `--bootargs vdiplanes=32` on r1: 0 of 95, NewTOS device line 32.
4. Nothing here needs a real Pi 4.

## Proposed `docs/STATUS.md` line

**An AES table can now compare EQUAL ([TOOL79](../TASK/TOOL79.md)).** tosdiff compares the `LONG` fields of the AESGLOBAL
as one value by each dump's word order, and checks `ap_planes` on each side alone as a device parameter. On the LEGACY02
dumps r1, r2-wind, m05 and m07 report 0 differences; r2b-rlist (4 cases) and r3 (7) keep only A27's unwritten words, m06
keeps case 119.

## Out-of-scope observations

- `CLAUDE.md` names `cargo xtask doc-check --fix-anchors`, which `xtask` does not have yet (TOOL49).
- `docs/analysis/machine-identity-adr-proposal-2026-10-28.md` has 11 stale anchors into kernel, SDK and desktop code.
