# A127 — receipt (unfinished: tester acceptance of D1 on `bae52dbd7`)

Role: developer
Agent: agent-acd4e73144b5f7c91

Developer, 2026-12-21. Worktree branch `a127`, base `cbbe332b2` (= `main` at start); not merged.
Bookkeeping only, per the lead's HANDOVER after the owner decision of 2026-12-21 (ticket
[A127](A127.md), "Owner decision 2026-12-21"). **This commit adds no code.** The code of the fix is
`bae52dbd7` of 2026-11-04, "fix(aes): menu tracker takes button edges as events like mn_do (A127 D1)";
it is on `main` and in release 0.7.2.

## Done

- `TASK/A127.md` line 3: `OPEN (2026-11-11) | Priority: P1` →
  `IMPLEMENTED (2026-12-21) | Priority: P1 | Commit: bae52dbd7 | Missing: tester acceptance`
  (ADR-037 addendum 2026-11-11, point 11: `Commit` may name a hash; point 13: `IMPLEMENTED` carries
  `Commit` and `Missing`). Retroactive: `bae52dbd7` predates the ADR-037 status line, so it could not
  set line 3 itself; this commit records it so that `cargo xtask accept A127 --commit bae52dbd7` can run
  (it refuses on `OPEN`).
- `TASK/A127.md` body translated from German to English (CLAUDE.md: German text in a touched file is
  translated in the same commit). Content, cites, anchors and hashes unchanged; Ragnar's quote is
  given as a marked translation (original in GitHub #3); the quoted pre-migration line 3 stays
  verbatim (ADR-037 addendum (b)).
- Spec satisfied by `bae52dbd7`: `docs/api/aes/menu.md` "Mouse ownership over the track", point 9
  (button reaches the track as an event; EmuTOS `references/emutos/aes/gemmnlib.c:356`,
  `references/emutos/aes/geminput.c:463-483`).

## Checks

- `cargo xtask status-check --staged --new-only` (both files staged):
  `status-check --staged: 1 checked, 0 rejected, 0 reported, 0 legacy (in tools/xtask/ticket-baseline.tsv)`;
  `status-check --staged: 656 of 656 Migrated lines match their owner-approved batch row (TOOL58)`.
  `cargo xtask status-check --new-only`: the same, `1 checked, 0 rejected, 0 reported, 0 legacy`.
- `cargo xtask doc-check TASK/A127.md TASK/A127-STATUS-UNFINISHED.MD`: `2 files, 40 path cites and 3 ADR
  cites checked, 0 failures, 0 skipped`; 7 anchored line cites.
- No build, no clippy, no tests: no code changed (HANDOVER `retest`). Builds of `bae52dbd7` itself:
  its own commit and receipt history (Tester PASS `61d7cb033`).

## Tester handoff

- Acceptance object: `bae52dbd7` (names `A127` in its subject, on the current history).
- Evidence already on record (owner decision 2026-12-21): Tester PASS `61d7cb033`; oracle measurement
  `measurements/measurement-2026-11-04-a127-oracle/RUNINFO.TXT` (click delay = EmuTOS' double-click
  window); owner's Pi 2026-11-05 (`measurements/measurement-2026-11-05-a127-d1-card/RUNINFO.TXT`,
  `docs/HW-TEST-LOG.md`): "passt funktioniert".
- Host tests that exercise D1: `tos-api/tests/aes_a127_menu_button_events.rs` (4 cases) and
  `tos-api/tests/aes_a73_event_neighbours.rs` (`m1_armed_before_press_track_is_not_delivered_with_mn_selected`).
- Expected: `cargo xtask accept A127 --commit bae52dbd7 --result PASS` after the lead lands this branch.
- Real-Pi-only: the trigger on Ragnar's Pi (never reproduced); D2/D3 are `docs/DEVIATIONS.md` rows, not
  part of this acceptance.

## Proposed STATUS line

`2026-12-21` A127: line 3 recorded as IMPLEMENTED on the D1 fix `bae52dbd7` (no code), ready for the
tester's accept; D2/D3 in `docs/DEVIATIONS.md` (owner decision 2026-12-21).

## Out-of-scope observations

- none
