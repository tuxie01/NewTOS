# XBIOS20 — XBIOS: oracle cases for the 13 mapped entries without case or ticket

Status: ACCEPTED (2026-12-17) | Priority: P3 | Ref: ADR-031

Type: measurement. From the inventory snapshot docs/analysis/inventory-2026-11-11.md, gap G12 (T11).

## Facts

- Mapped XBIOS entries without a case: `Initmous`, `Mfpint`, `Midiws`, `Offgibit`, `Ongibit`, `Setpalette`, `Xbtimer`, `Floprd`, `Flopwr`, `Flopfmt`, `Flopver`, `DMAread`, `DMAwrite` (inventory section 2.2). `Bioskeys`, `Ikbdws`, `Scrdmp`, `Settime` have live tickets.
- The six floppy and DMA entries answer an error code and are cheap to add.
- Owner decision 2026-11-12: the floppy routines are obsolete (no floppy; reopen only for USB floppy support). `Floprd`, `Flopwr`, `Flopfmt`, `Flopver`, `DMAread`, `DMAwrite` answer `EUNDEV` as a sanctioned deviation (docs/COMPATIBILITY.md, "XBIOS floppy group") and leave this ticket; seven entries remain.

## Work

1. Write the cases, run on the oracle, compare.

## Acceptance

- The 7 remaining entries (`Initmous`, `Mfpint`, `Midiws`, `Offgibit`, `Ongibit`, `Setpalette`, `Xbtimer`) appear in a table with an oracle dump.

## Closed as accepted (lead on the owner's decision of 2026-11-20, 2026-12-17)

TASK/BIOS23.md, owner decision 2026-11-20 item 3: the table case for `Mfpint` and `Xbtimer` and the measurement of
`Initmous`'s `d0` go with TASK/XBIOS16.md; the hardware part becomes an accepted deviation under ADR-031 once the
measurement is in. It is in (XBIOS16 DONE `a43033ea4`). Per entry:

- `Mfpint`, `Xbtimer`: returns equal to the oracle, measured by the permanent probe `tosdump/probes/hkprobe.c` Part M,
  accepted with the probe as the case (XBIOS16); move to tosdiff: TASK/TOOL74.md. Handler not called (ADR-031).
- `Initmous`: `d0` and the `mousevec` value equal to the oracle since XBIOS16 (owner decisions 2026-12-17); the
  effect (IKBD command bytes, mouse packets to a program's handler) is the accepted deviation (ADR-031).
- `Ongibit`, `Offgibit`: no longer a deviation at the call level since TASK/SND06.md (register image, ADR-012
  amendment 2026-11-27); their probe moves to tosdiff with TASK/TOOL71.md. Port bits drive nothing (accepted).
- `Midiws`: no MIDI hardware; accepted deviation, its `docs/DEVIATIONS.md` row with TASK/SPEC08.md.
- `Setpalette`: `colorptr` and the VBL coupling are the accepted deviation (no Shifter palette, no VBL); NewTOS applies
  the palette at the call. The value `Setcolor(n,-1)` returns after a `Vsync` is expected equal but was not measured;
  TASK/V70.md or a later probe may show it.

## Status history

- 2026-12-17: set to ACCEPTED by `cargo xtask set-status` (was "Status: PARKED (2026-11-11) | Priority: P3 | Reason: proposal modelled on XBIOS16 and XBIOS19 (parked with no program calls) and XBIOS08 to XBIOS10 (until a port needs it); for the owner | Reopen: a program calls one of them")
