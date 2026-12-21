# DESK50 — `do_wopen`/`do_diropen` are missing; the window tail is spread out in our desktop

Status: DONE (2026-12-21) | Priority: P2 | Commit: 846ba999b | Receipt: DESK50-STATUS-DONE-2.MD

Migrated (owner batch 19, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: hand-check rejected the automatic match: 4b3d73828 (feat(desk): opn_appl asks a .NTP for its parameters, and the) names the id by body, its message names the ticket-title identifier do_wopen,

Line 3 before the migration:
Status: **ERLEDIGT — Pi-Abnahme 2026-10-04** ([Statusdatei](DESK50-STATUS-DONE.MD)) · Prioritaet: **P2** · Typ: Fehlende EmuTOS-Funktion — abgegrenzt aus [DESK47](DESK47.md)

Dependencies: [DESK47](DESK47.md) (recognised there as a package of its own), [DESK43](DESK43.md) U3 (made the branch reachable)

## Why this is a ticket of its own

[DESK47](DESK47.md) named `pro_run`'s `(wh, curr)` branch and `do_wopen` as
"open in the same corner" and had it checked how much of that belongs there.
The answer from the source: **none of it.**

`do_wopen` (`references/emutos/desk/desksupp.c:294`) has **two**
callers in EmuTOS — `pro_run` (`deskpro.c:61`) and `do_diropen`
(`desksupp.c:454`) — and `do_diropen` itself **four** (`deskfun.c:413`,
`deskmain.c:1496`, `desksupp.c:1067`, `:1156`). It is the **shared
tail of every window open**, not a helper of `pro_run`.

Building `do_wopen` only for `pro_run` would have produced a function that carries the
name without being it. Exactly the kind of approximation ADR-022 rules out.

## The finding

- **`do_diropen` does not exist in our desktop.** Its body is spread over
  `open_dir_window_at`, `navigate_window`, `rebuild_window`,
  `open_root_window` and the `cnx_get` path (the kernel's former `desk` module).
- **None of these paths does `graf_growbox`**, and none the deselection
  `act_chg(…, FALSE, FALSE)`. `do_fopen`'s doc comment already records the same
  gap from the window side — so the reason already stands
  twice in the tree, yet the code is still missing.
- **A `graf_growbox` binding is missing** in the `desk` module root (then `mod.rs`).
  Opcode 73 is **present** in `tos-api/src/aes/graf.rs` (line 356 at `4b3d73828`); only
  the desktop's way there is missing.
- Present and usable: `do_xyfix`, `obj_extent` (= `get_xywh` +
  root offset), `act_chg`, `g_wlastsel`.

**The branch was unreachable until [DESK43](DESK43.md) U3 and has not been
since.** That is why the gap counts now and did not
before.

## Visible consequence, already shown today

After *Cancel* in the parameter dialog the program icon stays selected
(`measurements/measurement-2026-09-30-desk47/screendumps/c2-after-cancel.png`).

**That is EmuTOS-conformant and not an error** — the deselection sits in `do_wopen`,
which only a **successful** `pro_run` reaches. It is noted here only
so that the next unit does not ticket it as a defect
(["tickets from screendumps often misfire"](../docs/MEMORY.md)).

## Work

1. Build `do_wopen` after `desksupp.c:294`, with `graf_growbox` through a new
   binding in `mod.rs` (the AES opcode is there).
2. Build `do_diropen` after `desksupp.c:454` and map the **four** EmuTOS callers
   to our counterparts — that is the part that pulls the spread-out
   body back together.
3. Connect `pro_run`'s `(wh, curr)` branch.

**Mind the order:** point 2 takes code away from existing paths. The
drift probe (`sh tools/desk-drift-probe.sh`, currently **32**) must not
rise in the process.

## Acceptance

* A window opens with `graf_growbox` out of the icon — visible in the
  screendump, not only in the log.
* After a **successful** program start the icon is deselected, after
  *Cancel* it stays selected (both EmuTOS).
* The four `do_diropen` call paths go through **one** function.

## Working rule

[Common rules](README.md) apply.

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `c438fbd51` (the migration line names `4b3d73828`, which is DESK47) by the owner
decision of 2026-12-21 in [LEGACY02](LEGACY02.md); bookkeeping only, no code change. Audit row DESK50 of
`docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN (read + host test). Evidence:
`programs/desktop/src/main.rs:3263@do_wopen`, `programs/desktop/src/main.rs:3314@do_diropen`, three of EmuTOS's four
callers; host test `aes_graf_growbox_desk` 2/0 in the audit run (`measurements/measurement-2026-12-21-legacy02-a/RUNINFO.TXT`);
QEMU run `measurements/measurement-2026-10-01-desk50/`. The fourth caller (`search_display`, `deskfun.c:413`) has no
NewTOS counterpart because File > Search is not recursive (audit out-of-scope observation).
