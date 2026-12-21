# PITEST02 — Pi queue: triage of the tickets that wait for a real-Pi run

Status: OPEN (2026-11-12) | Priority: P2

Title: Pi queue: triage of the tickets that wait for a real-Pi run

## Owner decision 2026-11-12

Pi acceptance becomes one merged session driven by a test program on the
card, not about 44 separate manual checks. This ticket is the triage that
the test program is designed from; it builds nothing.

## Scope

Classify every ticket whose line 3 is `IMPLEMENTED` and whose `Missing`
field asks for a real-Pi or hardware run (about 44) for a merged Pi test
program.

Role: researcher. Inputs: `TASK/*.md` line 3 at `main` HEAD;
`TASK/PITEST01.md`; `docs/api/desktop/_hw-test-checklist.md`;
`docs/HW-TEST-LOG.md`.

## Acceptance

docs/analysis/pi-queue-triage-2026-11-12.md (to be written) with one row
per ticket:

- id;
- what must be observed on the Pi (one sentence, cited from the ticket or
  its receipt);
- kind `auto` | `capture` | `ask` | `none`;
- the scene or API call the program needs;
- for `ask`: the one question the owner answers with yes/no.

Kinds:

- `auto` — the program calls the API and checks the result itself;
- `capture` — the program builds the scene and saves the framebuffer to the
  card, a tester judges the image on the Mac;
- `ask` — only the eye or hand at the Pi can judge (flicker, speed, HDMI
  output, input feel);
- `none` — cannot be driven by a program, with the reason.

Plus:

- the list of tickets whose `Missing` field does not name a Pi run after all;
- the tickets that share one scene;
- what PITEST01 (card, `tools/sync-card.sh`, probes) already provides.

## Stop conditions

- No ticket text is edited; no `Missing` field is rewritten.
- A ticket whose required observation is not stated in its ticket or
  receipt is listed as "not stated", not guessed.

## Umbrella (owner 2026-11-12)

The triage is landed (af74d7700,
`docs/analysis/pi-queue-triage-2026-11-12.md`). PITEST02 stays `OPEN` as
the umbrella for the Pi queue.

Not in the first program version, case to be named by the owner (triage
STOP points, "Open points"):

- A90 — no Pi-specific observation stated in ticket or receipt.
- A118 — "HypView-Serie" is open in the receipts but not defined.
- T04 — which of the 13 TeraDesk menu entries is not stated.

## Real-Pi session of 2026-11-19 (lead)

Owner 2026-11-19: card in the Mac, prepare the kernel and say what to test. Preparation
`measurements/measurement-2026-11-19-pitest02-prep/RUNINFO.TXT` (kernel `kern1119.img` of `afc2bb1c0`, test sheet
`measurements/measurement-2026-11-19-pitest02-prep/TESTBLATT.md`); the card was written with `tools/sync-card.sh --write`
by the lead on the owner's word (`measurements/measurement-2026-11-19-pitest02-card/card.manifest`); evaluation of the
card's result files `measurements/measurement-2026-11-19-pitest02-pi/RUNINFO.TXT`.

Owner's answers: the first boot failed at the bootloader (sector 0 read as garbage) and worked after reseating the
card; the Pi boots with both settings, 16 and 32; nothing unusual noticed; the sheet was not gone through step by step
("wir brauchen nicht die ganzen apps durchgehen").

Shown by files (written at `vdiplanes=32`): sheet steps B2, B5, A5, and A4 with the cases 87, 213, 230-235 as
expected; A7 at 16 planes within the spread. `_SND` is in the jar.

Still open in the collected list, no file and no explicit answer: SCRNINFO and `bios-r1` at the default start, Fbench
at 32 planes, PRESENT's times, the pitch, the two serial boot lines, the mouse click on Cancel in TeraDesk's Video
options dialog, the SND03 hearing test.

New observation, values only, for the owner to decide on a ticket: `bios-r1` cases 31 `Bconstat(1)` and 36
`Bconstat(6)` return -1 on the Pi where the `falcontc` reference and QEMU return 0.

Owner 2026-11-19 on the two `Bconstat` cases: nothing is connected to the serial inputs of the Pi, so the open input
floats and delivers noise as received characters. No ticket. Not measured; it is confirmed or refuted by the same
`bios-r1` run with a USB serial adapter connected (the sheet's optional step A11), which joins the collected list.

## Added 2026-12-21: VDIBench (TASK/TOOL78.md)

TOOL78 landed `2303ab4d3`: VDIBench 3.2 as a native program (`docs/sdk/18-vdibench.md`). Next Pi sheet: the owner
runs `VDIBENCH.NAP` at 16 and at 32 planes and brings the two `.VBR` files back; they are the Pi baseline for later
per-call comparisons (QEMU baseline: `measurements/measurement-2026-12-21-tool78-tester/RUNINFO.TXT`).

## Real-Pi session of 2026-12-21 (running, lead)

Owner 2026-12-21: the card is at the Pi and the session runs; the owner restarts the Mac meanwhile. State to resume from:

- Card: kernel `kern1221.img` of `b78fa68db` as `kernel8.img` (`kern1119.img` kept for rollback), `CMDLINE.TXT` =
  `vdiplanes=32`; written by `tools/sync-card.sh --write` (`measurements/measurement-2026-12-21-pitest-card/card.manifest`,
  then `measurements/measurement-2026-12-21-pitest-queue-card/card.manifest`, which is the card's `C:\CARDMAN.TXT`).
- Sheets: `measurements/measurement-2026-12-21-pitest-prep/TESTBLATT.md` (Teil 0-3: ZVIEW06 pictures, Fbench at 32 and
  16 planes for V41/V39, text effects, A106 via TeraDesk's Video options, the open items of 2026-11-19) and
  `measurements/measurement-2026-12-21-pitest-queue/TESTBLATT.md` (Teil 4, Q1-Q19 by scene, SND06 first: bell, click,
  both during a DMA tone, chip calls silent; coverage table ticket -> step). `C:\KERNDESK.IMG` is only for the DESK43
  step and is swapped back to `kern1221.img` afterwards.
- Already known, skip: SCRNINFO at 32 planes (2026-11-19, 1920x1080, 32 planes, 8/8/8). Open from it: SCRNINFO at the
  default start (16 planes), unless the owner reports it from memory.
- `C:\AC\` holds deactivated accessories on purpose (owner); not a finding.
- Not on the card yet: VDIBench (TASK/TOOL78.md, section "Added 2026-12-21: VDIBench" above); on the owner's word a
  tester builds `VDIBENCH.NAP` and the lead adds it.
- To return: photos, the result files named in the sheets (`SCRNINFO.TXT`, `P32.FBP`, `P16B.FBP`, `LATEST.TXT`,
  `PRESENT.LOG`, `BIOS.BIN`, `BIOS.LOG`, the Teil 4 files), PASS / FAIL / not run per step. A tester evaluates them into
  a run directory; the lead routes each result to its ticket.

## Real-Pi session of 2026-12-21: results (owner and lead)

The Pi has no clock: every boot starts at 2026-12-21 00:00, so the Pi's files are the ones stamped 00:00 to 02:00 on
that day. The lead read them from the card (read only, no write) and handed copies to the tester.

Files from the Pi (kernel `kern1221.img` of `b78fa68db`; `DUMPVDI` build `45c8`):

| File on the card | Planes | Step |
|---|---|---|
| `C:\PITEST\SCRNIN32.TXT` | 32 | 1.2 |
| `C:\PITEST\SCRNINFO.TXT` | 16 | 2.1 |
| `C:\Apps\FBENCH\211226` (profile, saved under this name instead of `P32`), `FBENCH.TXT`, `RESULTS.PDF` | 32 | N2 |
| `C:\Apps\FBENCH\FBEN16.TXT` (report only, no profile) | 16 | N3 |
| `C:\PITEST\BIOS\BIOS.BIN`, `BIOS.LOG` | 32 (owner) | 2.3 |
| `C:\PITEST\Q\PSPROBE.LOG` | 16 | Q4 |
| `C:\PITEST\Q\VDI\VDI.BIN`, `VDI.LOG` | 16 | Q16a |

Owner's word, 2026-12-21:

- Works as wanted: 1.1, N1, 1.4 (DOOM runs), N4 (all text looked right), 2.5 (Cancel closes the dialog), 2.7, the
  sound steps (bell and key click heard, Q1 to Q4), A3 (the `sndtone.ncp` sine read 440 Hz exactly on a pitch app).
- All of Teil 4 works as wanted. Q11 and Q17 to Q19 were not run in this session ("schon mehrfach gemacht", "das schon
  lange"): `C:\NEWDESK.INF` is unchanged (sha256 `133b8618...`), the card has no `C:\ACC`.
- The key click sounds somewhat too high to the owner. First the pitch is measured, on the Pi and on the oracle; no
  ticket before that.
- Struck by the owner: PRESENT (1.3, 2.6); the steps that need a USB serial adapter (boot lines, `bios-r1` with the
  adapter); A106 (2.4, Q15a: "TeraDesk ist nicht das Mass der Dinge, daran wird keine Zeit verbrannt").
- Not run: Q16b `DUMPRAST` at 16 planes (R05 stays open); 2.3 at 16 planes (the run is at 32).

Lead's reading of Fbench (to be confirmed in the tester's run): at 16 planes 109 of 110 rows are within 10 % of
`C:\Apps\FBENCH\P16.FBP` (2026-11-19, kernel `afc2bb1c0`, before V41); `VDI.TEXTEFF` (text with effects) falls from
19319 to 8572 (-56 %), and the 32-plane run gives the same 8572. That is the condition of TASK/V41.md for a follow-up
ticket that optimises effect text for the Pi.

### Q19 on the Pi, 2026-12-21 (owner)

The lead put `C:\KERNDESK.IMG` (sha256 `a95e6766...`, `measurements/measurement-2026-12-21-pitest-queue-card/card.manifest`)
in place as `kernel8.img` on the owner's word. Owner: "test bestanden, wie erwartet kommt die gewuenschte Meldung und
NewTOS landet in EmuCON" (the `No desktop: NEWDESK could not be loaded (GEMDOS error -66).` line, then the console).
Afterwards the lead copied `kern1221.img` back to `kernel8.img` (sha256 `4991649e...`). A106 is PARKED (`feedf2394`).

### Q17 on the Pi, 2026-12-21 (owner, photos)

The lead made `C:\ACC\` on the owner's word with `A116ACC.NAC`, `A117ACC.NAC` (from `C:\PITEST\Q\ACC\`) and
`SYSACC.NAC` (from `C:\AC\`), copied in that order; kernel `kern1221.img`, 16 planes. Four photos by the owner (to the
tester): the `A116W` screen in two frames, the Desk menu, the Desktop info dialog. The lead reads on them: `#1
appl_init id 0 -> 0`, `#2 appl_find A116ACC 0 -> 2`, P1 `msg 1..8 -> 1`, `msg 9 begin`, the accessory deaf 3 s, then
`#13 P1 write acc msg 9 returned 9 -> 1`; P2 `self msg 1..8 -> 1`, `msg 9 begin`, the accessory's `appl_read`, then
`#24 ... returned 9 -> 1` and the `evnt_mesag` lines; no hang. The Desk menu shows `Desktop info...`, then `System Info`
above `A117 probe`; *Desktop info...* opens the info dialog.

Owner's answers, 2026-12-21:

- SYSINFO02 Q18(a): `Esc` does **not** close the choice list in System Info (the open point of the receipt).
- DESK09: accept on the owner's word; *Save desktop* and the cold start "work, done several times".
- Key click: too short to read on a pitch app; the owner accepts the click as it is, no ticket.
- Owner on the `Esc` point, 2026-12-21: no time for it while this one dialog is the only effect ("das benutzt keiner").
  SYSINFO02 is judged without it; TASK/KEYOWNER.md stays PARKED. No ticket for the one-space title `" System Info"` of
  `sdk/examples/sysacc.c` either.
