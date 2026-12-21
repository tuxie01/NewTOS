# DESK45 — The four self-tests in the kernel's `desk` module hang in no boot path

Status: DONE (2026-12-21) | Priority: P3 | Commit: 846ba999b | Receipt: DESK45-STATUS-DONE.MD

Migrated (owner batch 15, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by 87436d523 (test(desk43): U10 tester run on 22e01597 - baselin), named by status-line-named

Line 3 before the migration:
Status: **ERLEDIGT als Form A** (DESK43 U8a `09eaca14`: Feature `selftest-desk`, ein Kommando, Gegenprobe Karte unberuehrt; Tester-Lauf nach U10 `87436d52`: 64 PASS / 1 FAIL vorbestehend); offen/optional: Form B (EL0-Testprogramm) · Prioritaet: **P3** · Typ: Verrottungsrisiko — aus DESK43 U4, 2026-09-26

Dependencies: —

## The finding

Four `pub fn selftest()` sit in the desktop and are called by **nobody**
(lines as of `4d16ace00`, in the kernel's former `desk` module):

| Function | What it checks | What it changes |
|---|---|---|
| `dir.rs` line 2557 | file operations (`Dcreate`, copy, rename, recursive delete) against a live drive | **the SD card** (`C:\DESKT9\`) |
| `inf.rs` line 4381 | `NEWDESK.INF` save→read round trip, in memory and over the disk | **the SD card** (`C:\NEWDESK.INF`) |
| `inf.rs` line 4491 (`selftest_install`) | install-application association (`#G`/`#P` lines) | **the SD card** |
| `ins.rs` line 1130 | `ins_devices`/`rmv_icon` on the model | only `G.g_ahead`, restores the state |

`/usr/bin/grep -rn 'selftest()' kernel/src tools` finds **zero** hits outside the
kernel's `desk` module — there is no caller. They are compiled (no `#[cfg(test)]`), so the compiler catches
signature breaks — but **no run** catches behaviour breaks.
[[unwired-selftests-rot-silently]]: exactly this state has let an
ABI change through once before.

## Why DESK43 U4 did not wire them

1. **Three of four write to the card.** A call in the normal boot path
   would touch user data on every start. The repository has the
   convention "not in the boot, switch on in `lib.rs` when needed" for this
   (lines 373-382 of `kernel/src/lib.rs` at `4d16ace00`) or a Cargo feature of its own
   (`#[cfg(feature = "selftest-emmc")]`, line 323 of the same file).
2. **Their output hangs on the same block as the rest of U4**: they print
   through `crate::kprintln`, and the replacement `Cconws` is not open to the desktop
   today (two reasons, recorded in the head of the `desk` module root, then `mod.rs`).
   Whoever wires them decides at the same time where their lines go.

## Order (one of the two forms, not both)

* **A — feature switch.** `selftest-desk` in `kernel/Cargo.toml`, a
  `#[cfg(feature = "selftest-desk")]` block in `kernel/src/lib.rs` beside the
  `selftest-emmc` call, which runs the four in a fixed order, and one
  line in the test instructions. Cheap, doable today, but runs only when
  someone switches it on.
* **B — EL0 test program.** The way the plan foresees for U8 anyway
  (`docs/analysis/desktop-userspace-plan-v2.md` §5, U8: *"The four self-tests
  become an EL0 test program (model `sdk/apps/apitest`)"*). Then the
  output question solves itself — an EL0 program may use `Cconws` — and the
  run is part of the test round. More expensive, but the end state.

**If B, this ticket belongs attached to U8 and A falls away.** If the
schedule gets in between, A is the placeholder that keeps the four from
disappearing silently in the move.

## Acceptance

The four functions run in **one** named, repeatable command and
their PASS/FAIL lines stand in a measurement folder. Cross-check: the normal boot
does not touch the card.

## Working rule

[Common rules](README.md) apply.

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `09eaca142` (DESK43 U8a, form A: feature `selftest-desk`; with `944838f49`, U9) by the
owner decision of 2026-12-21 in [LEGACY02](LEGACY02.md); bookkeeping only, no code change. Audit row DESK45 of
`docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN (read), with finding LEGACY02A-001. Evidence:
`programs/desktop/src/selftest.rs:81@run_once`, `tools/xtask/src/main.rs:577@PROGRAM_FEATURES`; run
`measurements/measurement-2026-10-16-desk43-u10-test/RUNINFO.TXT` item 6: 64 PASS / 1 FAIL. The one FAIL is the
`ins_devices` check that assumes the card's desktop icons match QEMU's drive map (LEGACY02A-001, now
[LEGACY03](LEGACY03.md)); until it is fixed, a real regression in that check is indistinguishable from the
standing FAIL.
