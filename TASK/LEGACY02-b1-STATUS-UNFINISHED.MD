# LEGACY02-b1 — receipt (unfinished: tester acceptance per ticket)

Role: developer
Agent: agent-a509bda893ad69daf

Part B, first half, of [LEGACY02](LEGACY02.md) ("Owner decision 2026-12-21"): 22 legacy AES
tickets, bookkeeping and translation only, no product code. Source of verdict, commit and evidence
per ticket: `docs/audits/2026-12-21-legacy02-part-b.md`. Rules: ADR-037 incl. addendum (c)
points 18-21 in `docs/MEMORY.md`; precedent A127 (commit `e9dbc5e97`).

The HANDOVER asked for a receipt named `LEGACY02-b1-STATUS-DONE.MD`; the developer may not write
a DONE receipt (role-guard), so this is the UNFINISHED one. The branch is `legacy02-b1`
(lowercase, per the developer brief), not `LEGACY02-b1`.

Files changed: `TASK/<ID>.md` of the 22 tickets only. Per file: title and body translated to
English; line 3, the `Migrated` line and the quoted old line 3 kept verbatim unless a row below
says IMPLEMENTED; for those a "Recorded 2026-12-21 (LEGACY02)" paragraph names the audit row's
verdict and evidence. Receipts (`TASK/<ID>-STATUS-*.MD`) untouched. Old hashes translated with
`tools/oldhash.sh` (`70caee2` → `d4f6b30e2`, `d93e115` → `0d16049e0`, `7c28493` → `09f6e8afe`).
NewTOS line numbers of the September 2026 working trees are written as "then line N of `path`"
(historical, not live cites); live claims carry `path:line@symbol` anchors at `main`; cites into
removed files (the kernel desktop, deleted temp tests) are plain text.

## Table

| Id | Audit verdict | Line 3 now | Commit on line 3 | Recording commit | `accept --commit` |
|---|---|---|---|---|---|
| A05 | DONE AT MAIN | IMPLEMENTED P2 | `58c15ee13` | `1b50204ea` | `1b50204ea` (work commit does not name A05) |
| A06 | OVERTAKEN | PARKED, unchanged | — | `1b50204ea` (translation) | lead: OBSOLETE |
| A07 | DONE AT MAIN | IMPLEMENTED P2 | `f5f6a2d08` | `1b50204ea` | `1b50204ea` |
| A08 | DONE AT MAIN | IMPLEMENTED P2 | `d4f63cd9d` | `1b50204ea` | `1b50204ea` |
| A09 | DONE AT MAIN | IMPLEMENTED P2 | `f5f6a2d08` | `1b50204ea` | `1b50204ea` |
| A10 | DONE AT MAIN | IMPLEMENTED P1 | `07ea3fd00` (audit said `4cbd74855`) | `1b50204ea` (translation), REC | REC (work commit does not name A10) |
| A11 | DONE AT MAIN | IMPLEMENTED P1 | `07ea3fd00` (audit said "no code asked") | `63e1fed55` (translation), REC | REC |
| A12 | DONE AT MAIN | IMPLEMENTED P1 | `07ea3fd00` (audit said "no code asked") | `63e1fed55` (translation), REC | REC |
| A13 | DONE AT MAIN | IMPLEMENTED P1 | `4cbd74855` | `63e1fed55` | `63e1fed55` |
| A14 | DONE AT MAIN | IMPLEMENTED P1 | `4cbd74855` | `63e1fed55` | `63e1fed55` |
| A15 | DONE AT MAIN | IMPLEMENTED P1 | `4cbd74855` | `63e1fed55` | `63e1fed55` |
| A16 | DONE AT MAIN | IMPLEMENTED P1 | `4cbd74855` | `63e1fed55` | `4cbd74855` or `63e1fed55` |
| A22 | DONE AT MAIN | IMPLEMENTED P1 | `4cbd74855` | `63e1fed55` | `4cbd74855` or `63e1fed55` |
| A23 | DONE AT MAIN | IMPLEMENTED P1 | `4cbd74855` | `63c60dbac` | `63c60dbac` |
| A24 | DONE AT MAIN | IMPLEMENTED P1 | `4cbd74855` | `63c60dbac` | `63c60dbac` |
| A26 | DONE AT MAIN | IMPLEMENTED P2 | `99e625dcc` | `63c60dbac` | `99e625dcc` or `63c60dbac` |
| A27 | DONE AT MAIN | IMPLEMENTED P2 | `53231ce64` | `63c60dbac` | `53231ce64` or `63c60dbac` |
| A28 | OVERTAKEN | PARKED, unchanged | — | `f9df2fe10` (translation) | lead: OBSOLETE |
| A29 | DONE AT MAIN | IMPLEMENTED P1 | `09f6e8afe` | `f9df2fe10` | `09f6e8afe` or `f9df2fe10` |
| A32 | DONE AT MAIN | IMPLEMENTED P1 | `4cbd74855` | `f9df2fe10` | `f9df2fe10` |
| A33 | DONE AT MAIN | IMPLEMENTED P2 | `4cbd74855` | `f9df2fe10` | `4cbd74855` or `f9df2fe10` |
| A34 | DONE AT MAIN | IMPLEMENTED P2 | `4cbd74855` | `f9df2fe10` | `4cbd74855` or `f9df2fe10` |

The recording commits are branch hashes; after `cargo xtask land` the squash commit on `main`
carries the ids of its subject, so the tester uses the landed hash in place of a recording commit.
"Work commit does not name the id": checked with `git log -1 --format=%B <commit>`; only
`4cbd74855` (A16 A22 A33 A34), `99e625dcc` (A26), `53231ce64` (A27), `09f6e8afe` (A29) name ids.

## A10, A11, A12: recorded on `07ea3fd00` (lead decision)

REC in the table is the commit that records these three ids on line 3 (its subject names
A10 A11 A12; hash in the DEV-STATUS block and `git log` of the branch).
First left PARKED under the stop rule: the audit's commit column names `4cbd74855` for A10 and
"no code asked" for A11/A12, which did not match the code. The lead then decided: the audit verdict
stands, only its commit column is wrong; record on `07ea3fd00` once confirmed. Confirmed at `main`:

- `git log -S` on `tos-api/src/aes/window.rs` finds `const MAX_WINDOWS: usize = 15` (A10),
  `w.curr = Grect::default();` in `wind_create` (A11) and `w.prev = r;` in `wind_open` (A12) first
  in `07ea3fd00` (2026-09-06, "fix(aes): window manager against the round-2 reference
  measurement"); its body names cases 154, 230 and 253, one per ticket. It is an ancestor of
  `edbc8ceda`, and the three lines are still at `main`
  (`tos-api/src/aes/window.rs:173@MAX_WINDOWS`, `tos-api/src/aes/window.rs:3414@curr`,
  `tos-api/src/aes/window.rs:3478@prev`).
- The audit run measures those cases equal (r2-wind 131/154/170, 230, 253).
- `4cbd74855` only uses `NUM_WIN`; it does not introduce it.

`07ea3fd00`'s message names no ticket id, so `accept` takes the recording commit (or the
landed squash commit).

## Checks run

- `cargo xtask status-check` (worktree, after the last commit): `770 checked, 0 rejected,
  7 reported, 0 legacy`; `656 of 656 Migrated lines match their owner-approved batch row`. The
  7 reports are pre-existing (MEM11, PROC08 and others), none of the 22 ids.
- `cargo xtask doc-check --base edbc8ceda` on the 22 files: `22 files, 610 path cites and 1 ADR
  cites checked, 0 failures`; 44 anchored line cites, 0 unanchored. Baseline at `edbc8ceda`:
  78 failures and 80 unanchored legacy cites in the same files.
- Every commit passed the pre-commit hook (status-check `--staged --new-only`, doc-check
  `--staged`) and commit-msg (ids in the subject) without bypass.
- Residual German: only the quoted old line 3 of each ticket (verbatim by rule).
- Build / clippy / host tests: not applicable, no code touched.

Worktree note: three gitignored `AES.BIN` files of `measurements/measurement-2026-09-09/` are
symlinked into the worktree from the main tree so doc-check resolves them; untracked, not
committed. Agent directory target-agents/agent-a509bda893ad69daf (gitignored) is 1.7 GB (worktree plus
cargo target).

## Tester handoff

Per IMPLEMENTED id: confirm the audit row's evidence at the landed `main` (the cited symbol, the
host test or the tosdiff case named in the Recorded paragraph, runs in
`measurements/measurement-2026-12-21-legacy02-b/RUNINFO.TXT`), then
`cargo xtask accept <ID> --commit <hash> --result PASS`. The developer receipt is the legacy one
plus the verified Migrated line (ADR-037 point 20, developer unknown). No screendump and no board
exercise belongs to this change; the real-Pi part of A32 is the owner's Pi session of 2026-12-21
(`measurements/measurement-2026-12-21-pitest02-pi/RUNINFO.TXT`).

## Proposed STATUS line

2026-12-21 — LEGACY02 part B first half: 20 legacy AES tickets recorded IMPLEMENTED on their work
commits (A05 A07-A16 A22-A24 A26 A27 A29 A32-A34; A10-A12 on `07ea3fd00`, the audit's commit
column corrected), A06/A28 translated for OBSOLETE; 22 bodies translated (branch `legacy02-b1`).

## Out-of-scope observations

- The audit's commit column is wrong for A10-A12 (`4cbd74855` / "no code asked" instead of
  `07ea3fd00`); the audit file itself is not corrected here.
- `TASK/A33.md` and `TASK/A34.md` linked receipts that were later renamed to `-STATUS-DONE.MD`;
  the translated text names both.
