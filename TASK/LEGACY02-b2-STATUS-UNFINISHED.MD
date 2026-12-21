# LEGACY02-b2 — receipt (unfinished: tester acceptance per ticket)

Role: developer
Agent: agent-a3b18b2c13d62486a

Part B, second half, of [LEGACY02](LEGACY02.md) ("Owner decision 2026-12-21"): 22 legacy AES
tickets (A36 to A109), all DONE AT MAIN in the audit; bookkeeping and translation only, no product
code. Source of verdict, commit and evidence per ticket: `docs/audits/2026-12-21-legacy02-part-b.md`.
Rules: ADR-037 incl. addendum (c) points 18-21 in `docs/MEMORY.md`; precedent: the landed batches
`846ba999b` (part A) and `fa8d0b14a` (part B1). Branch `legacy02-b2`, based on `fa8d0b14a`.

Files changed: `TASK/<ID>.md` of the 22 tickets only, plus this receipt. Per file: title and body
translated to English; line 3 set to `IMPLEMENTED (2026-12-21) | <priority kept> | Commit: <work
commit> | Missing: none`; the `Migrated` line, `Line 3 before the migration:` and the quoted old
line 3 kept verbatim (checked: lines 4-8 of every file byte-identical to `fa8d0b14a`); a "Recorded
2026-12-21 (LEGACY02)" paragraph names the audit row's verdict, the work commit, how it was
confirmed and the evidence. Receipts (`TASK/<ID>-STATUS-*.MD`) untouched. Old hashes translated
with `tools/oldhash.sh` and written as `<new> (old hash <old>)`: `bd9cd19` → `4ad58441f`,
`fb82794` → `141945085`, `08a41d3` → `237e35700`, `6ed0bf3` → `800781b49`, `21c9a3c` →
`d529a7068`, `accfe8d` → `c82896993`, `1c4414a` → `11bee3504`, `022d6d0` → `41247924a`,
`a570123` → `52c4362b6`, `de487fe` → `750177db4`. NewTOS line numbers of the September 2026
working trees are written as "then line N of `path`" (historical, not live cites); live claims
carry `path:line@symbol` anchors at `main`; cites into the removed kernel desktop
(kernel/src/desk/menu.rs, kernel/src/desk/main.rs) are plain text with the `programs/desktop`
successor named; bare relative paths (shots/…, method/dumpwin.py, host-tests/…,
tests/…) written out in full.

## Table

Every commit on line 3 was confirmed at `main` with `git log -S` on the carrying symbol (or, for
the documentation tickets, the commit's diff and message); all 22 agree with the audit's commit
column. Every work commit is an ancestor of `fa8d0b14a`.

| Id | Prio | Line 3 commit | Confirmed by | Recording commit | Work commit names the id |
|---|---|---|---|---|---|
| A36 | P1 | `4cbd74855` | body names A36, array-wise relocation over `n_ted`/`n_ib`/`n_bb` | `187efe70c` | yes |
| A38 | P1 | `4cbd74855` | `-S header_is_sound` (resource.rs) | `187efe70c` | yes |
| A48 | P2 | `11bee3504` (tier 1) | `-S gl_changerez` (shell.rs; `47b29a96f` before it is a comment only) | `187efe70c` | yes |
| A62 | P2 | `b6604917b` (stage 1) | `-S "MAX_PROCESSES + 1"` (pd.rs); `KERNEL_CONTEXT` is the later rename `49f475c9b` | `187efe70c` | yes |
| A64 | P2 | `237e35700` | `-S "fn fs_start"` (fsel.rs) | `187efe70c` | yes |
| A67 | P2 | `46c4301a2` | changes `add_3d_effect`, adds `aes_object_3d_box_border.rs` and the A67 receipt | `187efe70c` | **no** |
| A71 | P3 | `1794be822` (with A57) | `-S "fn save_under"` removal (menu.rs) | `821b277a5` | yes |
| A72 | P3 | `800781b49` | diff: `_raster.md`, `object-form.md`, `_discrepancies.md`, A64 erratum | `821b277a5` | yes |
| A73 | P3 | `0ec60038d` | `-S OUTSIDE_STATE` (menu.rs) | `821b277a5` | yes |
| A76 | P3 | `4513486c7` | `-S "fn on_mfree"` (resource.rs) | `821b277a5` | yes |
| A79 | P3 | `c82896993` | `-S "fn gadget_ink"` (window.rs); closing look decision `bb0cc1c8f` (see below) | `821b277a5` | yes |
| A82 | P3 | `1e0f4e016` | diff: `window-graphics.md` "Redraw scope", body names A82 | `821b277a5` | yes |
| A91 | P4 | `7a250028e` | `-S` on the `event.md` deviation note; DEVIATIONS row `edbce6d5b` | `024d21137` | yes |
| A93 | P4 | `1babcf9bb` | body opens A93; adds `aes_window_slid_rect.rs` | `024d21137` | yes |
| A95 | P2 | `4ad58441f` | `-S "fn boxchar_origin"` (window.rs) | `024d21137` | yes |
| A97 | P2 | `41247924a` (with A96) | `-S NEWDESK_OWNER`, `-S "fn newdesk_owner"` (window.rs) | `024d21137` | yes |
| A98 | P4 | `1babcf9bb` | `-S "fn draw_vslide("` (window.rs) | `024d21137` | yes |
| A100 | P3 | `1b3ce18cf` (with A102) | `-S 0x00FF_1100`; desktop half in `programs/desktop` since `90b044441` (DESK43 U8b) | `38e4d8d04` | yes |
| A103 | P4 | `cf31f1d14` | body names A103; adds the two `a103_*` cases | `38e4d8d04` | yes |
| A105 | P4 | `cf31f1d14` | `-S "fn gr_just_text"` (window.rs); adds `aes_a105_frame_remnants.rs` | `38e4d8d04` | yes |
| A107 | P3 | `90671b304` | `-S PENDING_SWEEP` (aes/mod.rs), `-S "fn wm_new_for_slot"` | `38e4d8d04` | yes |
| A109 | P3 | `90671b304` | `-S "fn arrow_change"` (window.rs); `entry_h` in `programs/desktop` since `c7c2e9550` (DESK43 U7) | `38e4d8d04` | yes |

The recording commits are branch hashes; after `cargo xtask land` the squash commit on `main`
carries them. "Work commit names the id" was checked against `cargo xtask accept`'s rule (the
full message, word-bounded, `tools/xtask/src/tickets.rs:1843@names`) with `/usr/bin/grep`:
only `46c4301a2` (A67) names no ticket id, so A67 is accepted on the recording commit (or the
landed squash commit); the other 21 can be accepted on their work commit.

**A79, two commits.** `git log -S "fn gadget_ink"` gives `c82896993` (the frame draws from the
colour words, the ticket's own work and its reopen condition "a commit that implements
`WF_COLOR`/`WF_DCOLOR`"), as the audit says. The ticket's closure (the user's look decision:
`FrameLook`/`Tos4Gray` removed, the DONE receipt) landed in `bb0cc1c8f`, which also names A79.
Line 3 records `c82896993`; the Recorded paragraph names `bb0cc1c8f`. If the lead prefers the
closing commit on line 3, it is a one-word change.

No ticket was left on its old line 3: all 22 works were confirmed at `main`.

## Checks run

- `cargo xtask status-check` (worktree, after the last ticket commit): `770 checked, 0 rejected,
  7 reported, 0 legacy`; `656 of 656 Migrated lines match their owner-approved batch row`. The 7
  reports are pre-existing (MEM11, PROC08 and others), none of the 22 ids.
  `status-check --new-only`: 0 rejected.
- `cargo xtask doc-check --base fa8d0b14a` on the 22 files: `22 files, 413 path cites and 0 ADR
  cites checked, 0 failures`; 30 anchored line cites, 0 unanchored. Baseline at `fa8d0b14a`: 15
  failures (missing or ambiguous paths) and 11 unanchored legacy cites in the same files.
- Every commit passed the pre-commit hook (status-check `--staged --new-only`, doc-check
  `--staged`) and commit-msg (ids in the subject) without bypass.
- Residual German: only the quoted old line 3 of each ticket (verbatim by rule); checked with
  `/usr/bin/grep` for common German words below line 8.
- Build / clippy / host tests: not applicable, no code touched (`build: n/a` in substance; the
  status block reports no build because none was needed).

Agent directory target-agents/agent-a3b18b2c13d62486a (gitignored) is 1.7 GB (worktree plus
cargo target of `xtask`); no gitignored output is cited.

## Tester handoff

Per id: confirm the audit row's evidence at the landed `main` (the anchored symbol, the host test
or in-crate test module named in the Recorded paragraph; the audit's runs are in
`measurements/measurement-2026-12-21-legacy02-b/RUNINFO.TXT`), then
`cargo xtask accept <ID> --commit <hash> --result PASS`. Host tests named: `aes_rsrc_substruct_arrays`,
`aes_rsrc_short_blob`, `aes_rsrc_tedinfo_txtlen`, `aes_shel_write_reschng`, `aes_pd_by_slot`,
`aes_object_3d_box_border`, `aes_screen_buffer_save_under`, `aes_a73_event_neighbours`,
`aes_window_color_words`, `aes_window_slid_rect`, `aes_window_frame_reference`,
`aes_window_open_oldtop`, `aes_window_slider_subtree`, `aes_a100_a102_desk_menu_geometry`,
`aes_a89_a92_menu_event_neighbours`, `aes_a105_frame_remnants`, `aes_a96_zombie_windows`; in-crate
`fsel::tests`, `mfree_tests`, `newdesk_owner_tests`. A72, A82 and A91 are documentation tickets
(the text at main is the evidence). The developer receipt for each id is the legacy one plus the
verified Migrated line (ADR-037 point 20, developer unknown). No screendump and no board exercise
belongs to this change; the real-Pi items are the audit's section 7 and the owner's session of
2026-12-21 (`measurements/measurement-2026-12-21-pitest02-pi/RUNINFO.TXT`).

## Proposed STATUS line

2026-12-21 — LEGACY02 part B second half: 22 legacy AES tickets recorded IMPLEMENTED on their
work commits (A36 A38 A48 A62 A64 A67 A71-A73 A76 A79 A82 A91 A93 A95 A97 A98 A100 A103 A105 A107
A109; every commit confirmed with `git log -S`, all match the audit) and translated to English
(branch `legacy02-b2`).

## Out-of-scope observations

- The audit's A62 evidence symbol `KERNEL_CONTEXT` was named `DESKTOP` until `49f475c9b`; the
  work commit is still `b6604917b`.
- `46c4301a2` (A67) names no ticket id in its message, so `accept` cannot take it.
- LEGACY02B-002 (stale `gl_changerez` comment in `tos-api/src/aes/shell.rs`) and LEGACY02B-003
  (A76's fixed defect still in COMPATIBILITY/DEVIATIONS) are open in LEGACY03; untouched here.
