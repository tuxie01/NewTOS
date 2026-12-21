# DESK44 — `.NTP` runs as GEM, but should be a console program with parameters

Status: DONE (2026-12-21) | Priority: P3 | Commit: 846ba999b | Receipt: DESK44-STATUS-DONE-2.MD

Migrated (owner batch 15, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by 4d16ace00 (feat(desk): U4 - the kernel lets go of desk, drift), named by body

Line 3 before the migration:
Status: **BEHOBEN — HW-Gegenprobe offen** (2026-09-26) · Prioritaet: **P3** · Typ: Belegter Widerspruch im Baum — aus DESK43 U3, Anwenderentscheidung 2026-09-26

Dependencies: —

## The contradiction

The tree says two things about the same extension (the kernel's former `desk` module at `4d16ace00^`):

* `ftype.rs` line 82 maps `.NTP` to `Flavor::Params`, and
  `main::default_flavor` maps `Params` to **`AppFlavor::Ttp`** — that is, to
  a **console** program with a parameter line.
* `main.rs` line 1059 and `ftype.rs` line 13 name as the Atari analogue
  *"`.TTP` / `.GTP`"*, and `isgraf` today treats `.NTP` as **GEM**
  (`#Y`/`.GTP`).

`.TTP` and `.GTP` carry **different** `AF_ISCRYS` in EmuTOS
(`references/emutos/desk/deskapp.c:181-188`) — so it can only be one of
the two.

## The decision (user 2026-09-26)

**`.NTP` is like `.TTP`: console, with parameters.** That fits the name of the
ADR-018 family — `.NCP` console, `.NTP` console *with parameters*, exactly
analogous to `.TOS`/`.TTP`.

**So today's GEM behaviour is the error**, not the entry in
`default_flavor`.

## Order

1. Set `isgraf` (`desk::main::isgraf`, = `desksupp.c:876` +
   `deskapp.c:181-188`) for `.NTP` to **console**, with citation.
2. Align the doc places that name `.GTP` as the analogue — search **all**
   copies ([[justification-is-copied-to-several-places]]):
   `ftype.rs` line 13, `main.rs` line 1059, ADR-018 in `docs/MEMORY.md` (then line 1039) and whatever the
   sweep finds besides.
3. `docs/MEMORY.md` ADR-018 carries the decision with its date.

## Acceptance

A `.NTP` starts through the console arm (VT52 screen, no AES window), with
the parameter line from the tail dialog. Cross-check: `.NAP` stays GEM,
`.NCP` stays console without dialog.

## Working rule

[Common rules](README.md) apply.

## Completion (2026-09-26)

`isgraf` now returns **`false`** for `Flavor::Params`, `App` alone
`true`. Evidence: `app_parse`'s fallthrough `case 'Y' → case 'G'` sets
`AF_ISPARM|AF_ISCRYS`, `case 'P' → case 'F'` sets **only** `AF_ISPARM`
(`deskapp.c:310-322`, table `:181-188`); `isgraf` reads exactly `AF_ISCRYS`
(`desksupp.c:876`).

**No second code place needed** — the console arm is the regular path:
`pro_run` → `shel_write(SHW_EXEC, isgr=0)` → `sh_isgem = 0` → `sh_chgrf` →
`sh_toalpha`, against `gemshlib.c:513-523`.

Sweep for `.GTP`-as-analogue: **three** copies, all corrected
(`ftype.rs` line 13, `main.rs` line 1059, `docs/sdk/01-overview.md:47` — the latter additionally
said wrongly "treated like `.NAP`"). All other `GTP` hits
are statements **about EmuTOS** or the classic m68k family and stay
right.

**Acceptance only half redeemable, and that is an old gap, not a
new one:** `opn_appl` (the tail dialog, `deskinf.c:1253-1271`) is still not
built. The double-click therefore starts with an **empty** parameter line — but now
on the text screen, where it belongs. Cross-check in the code:
`inf::default_type_anodes` always wrote `#P *.NTP`; both sides agree
now.

**HW cross-check open:** double-click `.NTP` → `sh_isgem=0` in the serial log and
text screen instead of desktop; `.NAP` stays GEM, `.NCP` stays console without dialog.

## Hardware round 2026-09-28 — and what it made visible

The user on point 4 of the test list: *"Double-click only works in the desktop and
not in the text screen, and no argument input window opens; the
desktop flashes briefly and that's it."*

**The core of the feedback is the missing tail dialog** — exactly the half
of the acceptance this ticket recorded as "not redeemable", because
`opn_appl` (`deskinf.c:1253-1271`) is not built. Without it a `.NTP` starts
with an **empty** parameter line and so cannot be told apart from a `.NCP`.
**Ticket of its own: [DESK47](DESK47.md).**

The brief flash itself matches the measurement from
[DESK46](DESK46.md): the console screen stands for **25 ms**, program run
included. With the naked eye one cannot decide from it whether the
text screen was entered — for `.NCP` that is shown by screendump
(`measurements/measurement-2026-09-27-desk46/screendumps/a3-3-console.png`), for `.NTP`
the same evidence is outstanding and is part of DESK47's acceptance.

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `4d16ace00` by the owner decision of 2026-12-21 in [LEGACY02](LEGACY02.md);
bookkeeping only, no code change. Audit row DESK44 of `docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN
(read). Evidence: `programs/desktop/src/main.rs:1129@isgraf` (`Params` = false); re-driven at main `e6037a4c3`:
`measurements/measurement-2026-12-17-desk47/RUNINFO.TXT` (`.NTP` starts with `sh_isgem=0`, console screen).
