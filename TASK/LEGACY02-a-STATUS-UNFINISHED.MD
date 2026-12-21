# LEGACY02 — receipt (part A bookkeeping, 28 tickets; unfinished: tester acceptance of the 23)

Role: developer
Agent: agent-a16328b92b2589b6a

Developer, 2026-12-21. Worktree branch `legacy02-a` at
`target-agents/agent-a16328b92b2589b6a/wt`, base `edbc8ceda` (= `main` at start); not merged.
Bookkeeping and translation only, per the lead's HANDOVER after the owner decision of 2026-12-21
([LEGACY02](LEGACY02.md), "Owner decision 2026-12-21"). **No product code changed.** Spec: the audit
`docs/audits/2026-12-21-legacy02-part-a.md` (verdict, commit and evidence per ticket) and ADR-037 with its
addendum (c), points 18-21, in `docs/MEMORY.md`.

Files changed: `TASK/<ID>.md` of the 28 tickets of part A, nothing else (this receipt aside). Receipts
(`TASK/<ID>-STATUS-*.MD`) are untouched.

## What was done

- **23 DONE AT MAIN** — line 3 `PARKED (2026-11-11) | … legacy, evidence unverified …` →
  `IMPLEMENTED (2026-12-21) | Priority: <kept> | Commit: <the audit's commit column> | Missing: none`
  (precedent A127, `e9dbc5e97`). Where the audit names two commits, line 3 carries the first (the one that
  introduced the work); the second is named in the ticket's new section "Recorded 2026-12-21 (LEGACY02)", which
  also names the audit row's evidence.
- **5 OVERTAKEN** (DESK22, DESK28, DESK35, DESK37, DESK56) — translated only, line 3 byte-identical, no
  "Recorded" section (the lead sets `OBSOLETE` with the targets DESK43, PROC04, DESK62).
- **All 28** — German body translated to English. Lines 5-8 (the `Migrated …` line, the blank line,
  "Line 3 before the migration:" and the quoted old line 3) are byte-identical to `edbc8ceda` in all 28
  files (checked by hash per file). Fenced code blocks kept; only their German comments translated.
- **Cites kept valid.** The tickets cited the kernel's old `desk` module under `kernel/src`, moved by
  `90b044441`; on a touched line such a cite fails doc-check. They are rewritten as Rust module paths
  (`desk::main`, "the kernel's former `desk` module") plus, where the file still exists, the current path in
  `programs/desktop/src/`. Historical line cites into NewTOS code (which would need an anchor that no longer
  holds) now name their commit ("lines 806-809 of `tos-api/src/bdos/process/loader.rs` at `0ffb333ae`"); every
  such line was checked with `git show <commit>:<path>`. TeraDesk cites now carry the `sdk/apps/teradesk/`
  prefix (DESK41, V16); ambiguous EmuTOS bare names got their directory (`bios/bios.c:827`); run-relative paths
  got their run directory (DESK22, DESK36, DESK42).
- **Old hashes** (before 2026-10-19) mapped with `tools/oldhash.sh` and written as `<new>` (old hash `<old>`):
  `84587a5`→`3844cecf3`, `8e855d2`→`987d74b0c`, `8d271cb`→`6a5fd1794`, `786cd80a`→`8d608438c`,
  `a8d4b42`→`468dc45cb`, `12fddc1`→`00e7cc8dd`, `25396fa`→`f2f55e2e1`, `194b057`→`ebb7c9803`. Not mapped:
  `3671808d…` (DESK10) is a SHA-256, not a commit; `2597951a` (DESK41, a kernel id of the 2026-09-30 Pi round)
  is not in `docs/commit-map.txt` and is kept with a note saying so.

## Stop condition check

Every audit row's symbol was confirmed at `main` (`edbc8ceda`): `cargo xtask doc-check
docs/audits/2026-12-21-legacy02-part-a.md` = 0 failures, 41 anchored line cites (each `path:line@symbol` holds
within ±5 lines), and every commit of the commit column exists and is an ancestor of `main`
(`git merge-base --is-ancestor`). No ticket had to be left; none listed.

## Table

| Ticket | Verdict (audit) | Line 3 commit | Recording commit |
|---|---|---|---|
| DESK01 | DONE AT MAIN | `0ffb333ae` | `70965d622` |
| DESK02 | DONE AT MAIN | `0ffb333ae` | `70965d622` |
| DESK03 | DONE AT MAIN | `5516ca781` | `70965d622` |
| DESK04 | DONE AT MAIN | `5516ca781` | `70965d622` |
| DESK05 | DONE AT MAIN | `09c940b2f` | `70965d622` |
| DESK06 | DONE AT MAIN | `398c45cc2` | `70965d622` |
| DESK10 | DONE AT MAIN | `6a5fd1794` | `70965d622` |
| DESK11 | DONE AT MAIN | `0ffb333ae` | `93811698f` |
| DESK12 | DONE AT MAIN | `8a32d0302` | `93811698f` |
| DESK21 | DONE AT MAIN | `561b99326` | `93811698f` |
| DESK22 | OVERTAKEN (DESK43 U3) | line 3 untouched | `93811698f` (translation) |
| DESK28 | OVERTAKEN (PROC04) | line 3 untouched | `93811698f` (translation) |
| DESK30 | DONE AT MAIN | `081ef4be5` | `93811698f` |
| DESK32 | DONE AT MAIN | `aa76e41f3` | `93811698f` |
| DESK34 | DONE AT MAIN | `c0906fe4f` | `fd86f1c90` |
| DESK35 | OVERTAKEN (DESK43 U3) | line 3 untouched | `fd86f1c90` (translation) |
| DESK36 | DONE AT MAIN | `081ef4be5` | `fd86f1c90` |
| DESK37 | OVERTAKEN (DESK43 U3) | line 3 untouched | `fd86f1c90` (translation) |
| DESK38 | DONE AT MAIN | `aa76e41f3` | `fd86f1c90` |
| DESK41 | DONE AT MAIN | `337f3553c` | `fd86f1c90` |
| DESK42 | DONE AT MAIN | `f7c61f863` | `fd86f1c90` |
| DESK44 | DONE AT MAIN | `4d16ace00` | `388c08bca` |
| DESK45 | DONE AT MAIN | `09eaca142` | `388c08bca` |
| DESK50 | DONE AT MAIN | `c438fbd51` | `388c08bca` |
| DESK56 | OVERTAKEN (DESK62) | line 3 untouched | `388c08bca` (translation) |
| V03 | DONE AT MAIN | `83d3003e2` | `388c08bca` |
| V12 | DONE AT MAIN | `83d3003e2` | `388c08bca` |
| V16 | DONE AT MAIN | `4cbd74855` | `388c08bca` |

Every recording commit's subject names each of its ticket ids (word boundary), so `commit-msg` checked them and
`accept` finds them on the history.

## Checks (real output)

- Pre-commit and commit-msg hooks on each of the four commits:
  `doc-check --staged: 7 files, … 0 failures, 0 legacy failures ignored`;
  `status-check --staged: 7 checked, 0 rejected, 0 reported`; `status-check (commit-msg): … 0 rejected`.
- `cargo xtask status-check --new-only`: `0 checked, 0 rejected, 0 reported`; `656 of 656 Migrated lines match
  their owner-approved batch row (TOOL58)`. Full `cargo xtask status-check`: `770 checked, 0 rejected,
  7 reported` — six `fix-commit-not-closed` (ARCH03, COOK02, FS14, MEM05, MEM11, PROC08; none of the 28,
  present at `edbc8ceda`) and one **new** `readme-stale`: `TASK/README.md` lists V03 and V12 with status
  `PARKED` (lines 89 and 98), line 3 is now `IMPLEMENTED`. A reporting code, not rejecting; `TASK/README.md` is
  outside this HANDOVER's target, so it is left for the lead (`cargo xtask report --readme`). The legacy `<ID>-STATUS-DONE.MD` of the 23 raises no
  `done-receipt-not-done` under `IMPLEMENTED` (ADR-037 point 18: migrated `to PARKED`, receipt older than the
  migration).
- `cargo xtask doc-check` on the 28 files: before (at `edbc8ceda`) **68 failures**; after **0 failures**,
  477 path cites, 35 anchored line cites, 0 unanchored line cites into NewTOS code; with `--base edbc8ceda`
  the same.
- Builds (no code changed, run to confirm the branch builds): `cargo xtask build --board qemu-virt` rc 0,
  `cargo xtask build --board rpi4` rc 0; warnings tos-api 64 / kernel 93 on both, delta 0. Clippy not run:
  no Rust file touched, delta 0 by construction. Host tests not run: no `tos-api`, `tos-types` or
  `tools/xtask` change.

## Tester handoff

No selftest, case table or screendump exercises this change: it is ticket bookkeeping. For each of the 23 DONE
AT MAIN, accept against the audit row's evidence:
`cargo xtask accept <ID> --commit <line 3 commit> --result PASS|FAIL --agent <tester>`, the commit from the
table above. Expected: the audit's evidence (code anchor at `main`, host test, tosdiff run or committed run
directory) still holds. Each ticket keeps its legacy `<ID>-STATUS-DONE.MD`, so a PASS writes
`<ID>-STATUS-DONE-2.MD` (ADR-037 point 19); no receipt of the 23 records `Role: developer`, so `accept` records
`Developer: legacy, developer unknown` (point 20). Real-Pi-only items are the audit's section 7 list
(drive count C-F, Alt+double-click, real-mouse drag highlight, TeraDesk double-click on `.NAP`/`.NCP`/`.NTP`,
1920x1080 looks); the owner's session of 2026-12-21 covers Q6, Q8, Q9. The five OVERTAKEN wait for the lead's
`set-status … OBSOLETE`.

## Proposed `docs/STATUS.md` line

2026-12-21 — LEGACY02 part A recorded: 23 legacy-parked desktop/VDI tickets IMPLEMENTED on the commits the audit
names (DESK01-DESK50, V03, V12, V16), 5 OVERTAKEN translated for OBSOLETE (DESK22, DESK28, DESK35, DESK37,
DESK56); all 28 translated to English, 68 stale cites fixed (`70965d622`, `93811698f`, `fd86f1c90`,
`388c08bca`; branch `legacy02-a`).

## Out-of-scope observations

- The HANDOVER named this receipt `LEGACY02-a-STATUS-DONE` (a DONE receipt); the developer brief forbids a DONE receipt,
  so it is `-STATUS-UNFINISHED.MD` (prefix `LEGACY02-a` maps to ticket LEGACY02; status-check accepts it).
- `CARGO_TARGET_DIR=<dir> cargo xtask build --board …` fails at the program link: `programs/build.sh` looks for
  `libhello_gem.a` under `<worktree>/target/programs/…`, not under the overridden target dir; the build passes
  with the default target dir.
- Cites into `sdk/apps/teradesk/` (DESK41, V16) resolve only where the gitignored TeraDesk tree is present; on a
  `NEWTOS_CI=1` machine doc-check would fail them (before this change they failed everywhere).
- `TASK/README.md` status column is stale for V03 and V12 after this change (see Checks); regenerating it is the
  lead's (`cargo xtask report --readme`), and the file still carries German rows.
- "Missing: none" follows the HANDOVER; the A127 precedent wrote "Missing: tester acceptance".
- Scratch: worktree `target-agents/agent-a16328b92b2589b6a/wt` (2.1 GB with its build), cargo dirs `target`,
  `target-qemu`, `target-rpi4` beside it (about 95 MB each); no gitignored output is cited.
