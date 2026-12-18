# BIOS25 — receipt (developer, 2026-12-18)

Role: developer
Agent: developer-a1ce0928b68296a99

Branch `bios25` from `main` 6bd1f3789, worktree `.claude/worktrees/agent-a1ce0928b68296a99` (the harness worktree of
this agent; scratch and the second cargo target dir in this agent's directory under the main tree's `target-agents`). Spec:
`docs/api/bios/_sysvars-contract.md` section 4 (rows `$440`, `$444`, `$44C`, `$4A6`, `$59E`, class "hardware");
`docs/DEVIATIONS.md` rows 90-93; the peek case of `docs/TOS-REFERENCE-DUMPER.md` section 6 ("System variables: the
peek case", BIOS21). Run: `measurements/measurement-2026-12-18-bios25/RUNINFO.TXT`.

## Changes

- `tosdump/cases/bios-sysvars-hw-r1.tsv` (new): 5 `peek` cases, all `EXACT`, each cell at its EmuTOS width
  (`references/emutos/include/tosvars.h:47,56,59,60`, `references/emutos/bios/processor.h:94`): case 25 `_seekrate`
  `$440:2`, 26 `_fverify` `$444:2`, 27 `_sshiftmod` `$44C:1`, 29 `_nflops` `$4A6:2`, 31 `_longframe` `$59E:2`. A
  separate table: `bios-sysvars-r1.tsv` and every existing reference unchanged.
- `tosdump/reference/EMUTOS-1a7484ab-BIOS-sysvars-hw{,-falcontc}.{BIN,LOG}` (new): oracle run 1 of each profile
  (run 2 byte-identical).
- Code comments re-pointed from `docs/api/bios/_boot-init.md` section 7/7a/7c (now only a pointer) to
  `docs/api/bios/_sysvars-contract.md` section 4: `tos-api/src/bdos/process/loader.rs` (`populate_sysvars` doc comment,
  the "Classic system variables" header, the `cmdload` note), `sdk/libc/tests/sysvars-layout.c` (header comment), and, because the
  acceptance says "no comment", also `sdk/libc/overlay/include/mint/sysvars.h` (4 cites) and
  `sdk/run-host-tests.sh` (1 cite). Comments only, line counts unchanged, so no anchored doc cite moved. The remaining
  `_boot-init.md` cites in `loader.rs` (`:951` the file as a whole, `:1201` section 4 OSHEADER, `:1221` section 5
  resvalid) do not name the table and stay.
- `docs/TOS-REFERENCE-DUMPER.md` (the third peek table, after the BIOS22 paragraph) and `tosdump/cases/COVERAGE-BIOS.md`
  (new section "Hardware-class system variables") name the table and its references.

## Measured values (the acceptance list)

| case | cell | name | width | tt oracle | falcontc oracle | NewTOS raspi4b |
|---|---|---|---|---|---|---|
| 25 | `$440` | `_seekrate` | W | 3 | 3 | 0 |
| 26 | `$444` | `_fverify` | W | `0xFF` | `0xFF` | 0 |
| 27 | `$44C` | `_sshiftmod` | B | 4 (`TT_MEDIUM`) | 3 (`FALCON_REZ`) | 0 |
| 29 | `$4A6` | `_nflops` | W | 2 | 2 | 0 |
| 31 | `$59E` | `_longframe` | W | 1 | 1 | 0 |

tosdiff on NewTOS: 5 of 5 differ against each reference; `bios-sysvars-r1` still 0 of 54 on both (regression bar).
tt vs falcontc: only case 27 differs (the machine's video mode).

## Per DEVIATIONS row (90-93): does the measurement agree?

- **Row 90 `_nflops`:** NewTOS column "0" agrees (0). EmuTOS column "the number of drives `flop_init` found ... on an
  oracle machine with drives that is not 0 (inferred, no oracle read exists ...)" agrees: 2 on both profiles (Hatari's
  two default floppy drives). Proposed text: EmuTOS column "the number of floppy drives `flop_init` found
  (`references/emutos/bios/floppy.c:319,386`); 2 on both oracle profiles (Hatari's two drives)"; evidence column
  "measured (`measurements/measurement-2026-12-18-bios25/RUNINFO.TXT`, `tosdump/cases/bios-sysvars-hw-r1.tsv` case 29)".
- **Row 91 `_seekrate`/`_fverify`:** NewTOS "0 and 0" agrees; EmuTOS "3 and `0xFF`" agrees on both profiles. Proposed:
  evidence "measured (same run, cases 25, 26)", other columns unchanged.
- **Row 92 `_sshiftmod`:** NewTOS "0 (= ST low)" agrees. EmuTOS "the copy of the Shifter mode register, or
  `FALCON_REZ` after `vsetmode`" agrees: tt 4 = `TT_MEDIUM` (`references/emutos/include/biosdefs.h:128`, set at
  `references/emutos/bios/screen.c:564`), falcontc 3 = `FALCON_REZ` (`biosdefs.h:127`, `references/emutos/bios/videl.c:655`).
  Proposed: append "; 4 on the tt profile, 3 on falcontc" to the EmuTOS column; evidence "measured (same run, case 27)".
- **Row 93 `_longframe`:** NewTOS "0" agrees. EmuTOS "1 on a 68010 or later ... the oracle machines run a 68030
  (inferred, no oracle read)" agrees: 1 on both. Proposed: replace "(inferred, no oracle read)" by "(1 on both oracle
  profiles)"; evidence "measured (same run, case 31)".

No value contradicts the contract class "hardware" of its row (NewTOS writes none of the five; it reads 0 on each).

## Build, clippy, tests (real output in `measurements/measurement-2026-12-18-bios25/runs/`)

- `cargo xtask build --board qemu-virt`: exit 0, 159 warning lines; `cargo xtask build --board rpi4`: exit 0, 159
  warning lines (baseline 159, `measurements/measurement-2026-11-20-bios21-test/RUNINFO.TXT` item 1-2). Delta 0.
- `cargo clippy -p tos-api --all-targets`: 118 warning lines (baseline 118, same RUNINFO item 3), none in `loader.rs`:
  new 0. Kernel not touched.
- `cargo xtask test` (full): exit 0, 2656 passed / 0 failed / 7 ignored.
- `make -C tosdump host-test`: exit 0, 0 FAIL; self-check of 56 references (the two new included).
- `sdk/libc/tests/sysvars-layout.sh`: "layout matches docs/api" (sysvars.h and ostruct).
- `cargo xtask doc-check docs/TOS-REFERENCE-DUMPER.md tosdump/cases/COVERAGE-BIOS.md`: only the two pre-existing
  `sdk/gemlib/...` cites (gitignored tree absent in a worktree; lines 367/427, not touched).

## Tester handoff

- Table `tosdump/cases/bios-sysvars-hw-r1.tsv` (CRC `1405B640`) on the oracle: `tools/hatari-oracle.sh tt|falcontc
  tosdump/build/DUMPBIOS.PRG <table> <out>`; expected the five values above, records equal to the frozen references
  from offset 32, `tosdiff --selfcheck` passes.
- On NewTOS: `cargo xtask tosdump bios tosdump/cases/bios-sysvars-hw-r1.tsv --out <dir> --reference
  tosdump/reference/EMUTOS-1a7484ab-BIOS-sysvars-hw.BIN --reference ...-BIOS-sysvars-hw-falcontc.BIN`; expected
  5 of 5 differ against each, NewTOS 0 in every cell, run "desktop up after DUMPBIOS.NAP, rc=0". Regression bar:
  `bios-sysvars-r1.tsv` 0 of 54 on both. Method scripts: `measurements/measurement-2026-12-18-bios25/method/`.
- `cargo xtask test`; frozen files under `tosdump/reference` and `tosdump/cases` byte-unchanged except the added ones
  and the ledger `COVERAGE-BIOS.md`.
- Real-Pi4-only: none (page-0 reads of cells no NewTOS code writes; QEMU raspi4b is enough).

## Proposed `docs/STATUS.md` line

| 2026-12-18 | **Five hardware-class system variables measured on the oracle and NewTOS** ([BIOS25](../TASK/BIOS25.md)): peek table `bios-sysvars-hw-r1.tsv` with tt/falcontc references; `_seekrate` 3, `_fverify` 0xFF, `_sshiftmod` 4/3, `_nflops` 2, `_longframe` 1 on EmuTOS, 0 on NewTOS, as DEVIATIONS rows 90-93 state; code comments cite `_sysvars-contract.md` instead of `_boot-init.md` §7 |

## Out-of-scope observations

- `docs/api/bios/_sysvars-contract.md` "Open points" still says `_nflops` on EmuTOS is inferred; the run measures 2
  on the oracle profiles (with drives), not the floppy-less case the note is about.
- `tosdiff` cuts a case header's comment at about 60 characters (seen in a draft run, case 27); harmless, worked around
  by a shorter comment.
- `cargo xtask build` with `CARGO_TARGET_DIR` set compiles but fails at the kernel8.img step (looks for the ELF under
  the worktree `target/`).
