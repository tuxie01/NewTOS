# DESK41 — `TERADESK.INF` belongs in the card image, not only on the card

Status: DONE (2026-12-21) | Priority: P2 | Commit: 846ba999b | Receipt: DESK41-STATUS-DONE-2.MD

Migrated (owner batch 19, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by 337f3553c (feat(tools): make-sd-image.sh generates TERADESK.I), named by body

Line 3 before the migration:
Status: **ERLEDIGT** (HW-Abnahme aus TeraDesk 2026-10-01, [Statusdatei](DESK41-STATUS-DONE.MD)) — implementiert 2026-09-29 · Prioritaet: **P2** · Typ: Werkzeugkette + Ergaenzung — Pi-Runde 2026-09-25

Dependencies: —

## What happened

After the card clean-up TeraDesk no longer knew our file extensions.
Cause: **the lead deleted `TERADESK.INF`** — it looked like an old
desktop variant, but was TeraDesk's configuration.

The file registers the extensions in `ptype` blocks:

```
	ptype=
	{
		name=*.NAP
		flag=0x2001
	}
```

Shown: `*.NAP` and `*.NCP` stand in it
(`/Volumes/Daten/Development/newtos-card-archive-2026-09-24/C-BOOT/TERADESK.INF`,
322 lines). A copy lies in `measurements/hw-round-2026-09-24/TERADESK.INF`.

## Two findings, not one

1. **It was maintained by hand and lived only on the card.** So it is gone
   with every re-write of the card — the error was unavoidable, only the timing
   was chance. `tools/make-sd-image.sh` must **generate** it, as it generates
   `NEWDESK.INF`'s content and the programs. As long as it is not in the
   image build, it is not reproducible.
2. **It knows only `.NAP` and `.NCP`.** `.NTP` (takes a command line) and
   `.NAC` (accessory) are missing — they did not exist at the time of the last
   hand edit. ADR-018 now lists all four.

## Work

1. Move the generation into `tools/make-sd-image.sh`, with all **four**
   extensions of the ADR-018 family. First settle from TeraDesk's source
   (`sdk/apps/teradesk`) what the `flag` values mean and which one
   is right for `.NTP` and `.NAC` — do not copy `0x2001` for `.NAP` blindly.
2. Settle whether TeraDesk looks for the file in the root directory or beside
   its program; the card had it in the root.

Acceptance: build a fresh image, start TeraDesk; a `.NAP`, a `.NCP` and
a `.NTP` show their program icon and start by double-click.

## Working rule

[Common rules](README.md) apply.

---

## Completion (2026-09-29)

`tools/make-sd-image.sh` **generates** `TERADESK.INF` — one changed file,
+412/−2. The file lands in the root **and** beside `DESKTOP.NAP` in
`C:\Apps\TERADESK\`, from the same heredoc, so they cannot
drift apart.

### The ticket's open question, answered from TeraDesk's source

| Extension | `appt` | `flag` | Evidence |
|---|---|---|---|
| `*.NAP` | — | `0x2001` | card state **and** TeraDesk's `.PRG`/`.APP` default (`sdk/apps/teradesk/prgtype.c:346-347`) |
| `*.NCP` | 3 (`PTOS`) | `0x2000` | `.TOS` default, same place |
| `*.NTP` | 4 (`PTTP`) | `0x2000` | `.TTP` default, same place |
| `*.NAC` | 2 (`PACC`) | `0x2000` | `.ACC` default, same place |

`ApplType` from `sdk/apps/teradesk/desk.h:130-137` (`PGEM=0, PGTP=1, PACC=2, PTOS=3, PTTP=4`),
flag bits from `sdk/apps/teradesk/prgtype.h:42,55` (`PT_ARGV=0x0001`, `PD_PDIR=0x2000`, so
`0x2001 = PD_PDIR|PT_ARGV`). The lead looked up all five places.

**`0x2001` was not copied blindly, and that is the point:** `.NTP` and
`.NAC` get **no** `PT_ARGV`, because TeraDesk's own `.TTP` and
`.ACC` defaults do not have it. With the bit set, the tail would be signalled as
ARGV (`cl.length = 127`, `sdk/apps/teradesk/startprg.c:654-655`) instead of being passed
the ordinary way.

The choice carries the wanted behaviour twice on the side: `PTTP` triggers
TeraDesk's command-line dialog (`sdk/apps/teradesk/applik.c:1390`), `PACC` makes a
double-click on an accessory **refuse instead of start**
(`sdk/apps/teradesk/startprg.c:644`, `alert_iprint(MCANTACC)`) — which ADR-018/ACC02 require.

### Second question: root or beside the program

**Both, program directory first.** TeraDesk resolves `"teradesk.inf"`
through `shel_find` (`sdk/apps/teradesk/main.c:1111-1132`); `shel_find` searches the
application directory, then the current directory, then the root (EmuTOS
`findfile`, `aes/gemshlib.c:406-470`; for us
`tos-api/src/aes/shell.rs::sh_find`).

### Scope: one point more, with a reason

`CMDLINE.NTP` now lies on the card — the same built `cmdline.c` a
second time under `.NTP`. Reason: `.NTP` was the only family member
**without any file on the card**, but the acceptance above asks for a
double-click on it. The lead holds this to be within scope, not beyond
it: without the file the acceptance cannot be carried out.

### Evidence

**Points checked independently by the lead:** fresh image built,
`TERADESK.INF` read out with `mtools` — 3058 bytes, 339 lines, LF (no
CR), first line `TeraDesk-inf`, ending `end`, all four `*.N*` blocks
with the values above; `fsck_msdos -n` phases 1–3 clean; the four files
`ARGVTEST.NAP`, `CMDLINE.NCP`, `CMDLINE.NTP`, `SYSACC2.NAC` lie in the
root. Baselines **unchanged**: 962/0/1, 64/94 both boards, 80/125
both feature sets (no Rust file touched).

**The developer's cross-check in QEMU raspi4b** (headless, `#Z` autorun,
screen grab): with the generated file TeraDesk shows four HARD DISC icons
(C–F) and TRASH on plain green — that is the file's `deskicons` section;
**the same card without** `TERADESK.INF` shows FLOPPY A/B, one HARD
DISC, PRINTER on patterned green, that is `dsk_default()`
(`sdk/apps/teradesk/icon.c:2931-2962`). That shows the file is **found and
read**. None of the three complaint alerts (`AUNKRTYP`, `AVALIDCF`,
`BADCFG`) appeared — so the file was parsed completely without error,
including `appt=2` and `appt=4`.

### What only the real Pi shows

The actual acceptance: `.NAP`, `.NCP`, `.NTP` in the opened `C:\` window
with **program icon**, start by double-click. For that a window must be
opened, that is a click. Plus the four-partition case — the
`deskicons` name C–F; in the one-partition image three of them are dead
drives, on the card they are right.

### Split off as tickets of their own

- [DESK49](DESK49.md) — the `filetypes` section (mask list of the
  window popup) still does not know the four extensions.
- [PORT09](PORT09.md) — `PT_ARGV` on `*.NAP` promises the
  ARGV convention; our `cmdargs.c` does not know it.

---

## Addendum 2026-09-30 — the acceptance has **not** been run yet

The Pi round of 2026-09-30 (kernel `2597951a`, an id from before the 2026-10-19 rewrite that
`docs/commit-map.txt` does not list, so it maps to no current hash; card fresh from
`make-sd-image.sh`) checked the four extensions **from our own desktop**,
not from TeraDesk. The user confirmed this when asked.

**That is not this ticket's acceptance.** `TERADESK.INF` configures
**TeraDesk**; our desktop does not read it and cannot read it. What was
observed says nothing about the generated file.

What the round showed instead: `.NTP` starts from our desktop without a
parameter dialog — that is [DESK47](DESK47.md), confirmed there.

**What stays open is literally the acceptance above:** start TeraDesk, open `C:`,
and there `.NAP`, `.NCP` and `.NTP` must carry their **program icon** and
start by double-click — for `.NTP` with TeraDesk's own
command-line dialog first (`sdk/apps/teradesk/applik.c:1390`), for `.NAC` with the refusal
(`sdk/apps/teradesk/startprg.c:644`). The QEMU cross-check (file is found, read and
parsed without error) carries the ticket until then, but does not replace it.

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `337f3553c` by the owner decision of 2026-12-21 in [LEGACY02](LEGACY02.md);
bookkeeping only, no code change. Audit row DESK41 of `docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN
(measured). Evidence: `tools/make-sd-image.sh:725@TERAINF`; in the audit run
(`measurements/measurement-2026-12-21-legacy02-a/RUNINFO.TXT`) the heredoc at `00cb53cfa` (3058 B, sha256
`f659c896…`) equals both copies on the real Pi card
(`measurements/measurement-2026-12-21-pitest-queue-card/card.manifest`, lines 85 and 170). The TeraDesk double-click
acceptance above stays on the real-Pi list.
