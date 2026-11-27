# XBIOS06 — `Rsconf(-1 x6)`: TSR byte without bit 7, upper 32 bits zero instead of sign-extended

Status: IMPLEMENTED (2026-11-27) | Priority: P2 | Commit: self | Missing: tester run of rsprobe on NewTOS against the oracle tt/falcontc and the bios-r1, bios-core-r1, xbios-chardev-r1, xbios-system-r1 retest

Migrated (owner batch 12, 2026-11-11), evidence: TASK/XBIOS06.md status line: GEPARKT 2026-10-30 (Anwender: wieder aufnehmen mit MIDI/[IO01](IO01.md), Fix geparkt, Messung `measurements/me

Line 3 before the migration:
Status: **GEPARKT** 2026-10-30 (Anwender: wieder aufnehmen mit MIDI/[IO01](IO01.md); Fix geparkt; Messung `measurements/measurement-2026-10-30-xbios06-rsprobe/RUNINFO.TXT` bleibt Beleg) · Prioritaet: **P2** · Typ: Developer (Erweiterung) + Researcher (Spec gegen ABI, Geraeteprofil der Registerbytes) — Anwenderentscheidung 2026-10-28, aus Audit `docs/audits/2026-10-28-xbios-chardev.md`

## Facts

**XBIOS-CHARDEV-006 — S3 — CONFIRMED.** Evidence: report section 2, run `measurements/measurement-2026-10-28-xbios-chardev-audit/RUNINFO.TXT`.

- Cases: `bios-r1` 105, `xbios-chardev-r1` 31 — EXACT-DIFF: TT `0xFFFFFFFF_88018100`, Falcon `0xFFFFFFFF_88000000` (SCC), NewTOS `0x00000000_88010100` (`measurements/measurement-2026-10-28-xbios-chardev-audit/runs/NEWTOS-xbios-chardev-r1/tosdiff-newtos-vs-emutos.txt`).
- Probe S01–S18: setting/querying the baud rate, `-1` keeps, `16`/`-3` out of range, setting and reading back UCR/RSR, masking and restoring are equal; only the TSR byte (`81` against `01`) and the upper half differ (`measurements/measurement-2026-10-28-xbios-chardev-audit/runs/PROBE-EMUTOS-tt`, `measurements/measurement-2026-10-28-xbios-chardev-audit/runs/PROBE-NEWTOS-raspi4b`).
- Localized: `tos-api/src/xbios/system.rs:239@RS_TSR` (shadow `0x01`) and `tos-api/src/xbios/system.rs:254-286@rsconf` (`old as i64`, zero-extended).
- EmuTOS site: `references/emutos/bios/serport.c:217-249` (`rsconf_mfp` reads the MFP registers; TSR bit 7 = "buffer empty").
- Spec: `docs/api/xbios/0f-rsconf.md` said "zero-extended into `x0`", contradicting `tos-api/src/trap.rs` ("sign-extended `i64`") and `docs/TOS-REFERENCE-DUMPER.md` §3 (`ret_hi`). The register bytes are device parameters (TT ≠ Falcon); without a COMPATIBILITY entry they are a DIFF.
- Failure: an LP64 program that expects `long r = Rsconf(-1,…)` to be negative, or that polls the TSR bit "transmitter empty".

## Work

1. Researcher: correct the spec `docs/api/xbios/0f-rsconf.md` against the trap ABI; decide the device profile of the register bytes (TT/Falcon).
2. Developer: sign extension and TSR bit 7 as decided; one host test per return value.

## Acceptance

- Confirming cases: `bios-r1` 105 and `xbios-chardev-r1` 31 EQUAL against the oracle (with a device-profile decision: DIFF only in the register bytes, ACCEPTED with a COMPATIBILITY entry); probe S01–S18 equal.
- No case of `bios-r1.tsv`, `bios-core-r1.tsv`, `xbios-chardev-r1.tsv`, `xbios-system-r1.tsv` that was equal before differs now.
- `cargo xtask test` green.
- `docs/STATUS.md` and the spec in the same work unit; `cargo xtask doc-check` of the changed docs 0 failures.

## Owner 2026-10-28 and check by the lead

- Sign extension according to the rule (`tos-api/src/trap.rs:6@TrapArgs`;
  `docs/COMPATIBILITY.md`, "LONG results in `x0`"). The comments in
  `tos-api/src/xbios/system.rs` (today "zero-extended", matching today's
  code) are changed **with this fix**, not before.
- TSR byte, the owner's conclusion checked: EmuTOS itself uses TSR bit 7 as
  "transmitter empty" — it sends when the ring is empty and the bit is set
  (`:314`, TT MFP `:433`). **Corrected 2026-10-30:** in the reference build
  `Bcostat` answers from the output ring (`references/emutos/bios/serport.c:278-281`);
  the query `tsr & 0x80` exists only in the debug build with
  `RS232_DEBUG_PRINT` (`:275-276`); `Rsconf` returns the old TSR in byte
  15–8 (`:229`). Measured: TT `0x81`, NewTOS `0x01`; Falcon (SCC) `0x00`.
  Derived: a program that waits for bit 7 waits forever on NewTOS. No ported
  user of `Rsconf` found (`docs/analysis/abi-assumptions-check-2026-10-28.md`
  §5). Proposal for the decision: an idle port reports "transmitter empty"
  (bit 7 set).

## Sub-item 2026-10-29 (owner, from XBIOS01)

- `Rsconf` does not write the baud rate and flow control into the record of
  device 0 (`Iorec(0)`); EmuTOS does (`references/emutos/bios/serport.c:222-240`).
  Found in the XBIOS01 run, not measured
  (`measurements/measurement-2026-10-29-xbios01/RUNINFO.TXT`).
- **Acceptance:** MEASURED probe on both sides against the oracle (probe rule,
  CLAUDE.md "Testing"): `Rsconf(speed, flow, …)`, then a field dump of
  `Iorec(0)` (layout from `docs/api/structures/iorec.md`, TOOL16 capture),
  `baudrate`/`flowctrl` equal to the oracle.

## Researcher 2026-10-30

`docs/analysis/xbios06-rsconf-profile-2026-10-30.md`; spec
`docs/api/xbios/0f-rsconf.md` corrected against the trap ABI (contract
sign-extended, today zero-extended, marked apart).

- **Correction above (checked by the lead):** `Bcostat(1)` = `-1` on
  `tsr & 0x80` holds only in the build with `RS232_DEBUG_PRINT`
  (`references/emutos/bios/serport.c:275-276`); in the reference build
  `bcostat1` answers from the output ring (`:278-281`). TSR bit 7 is used only
  in `bconout1`/`bconoutTT` (`:314`, `:433`).
- Against Falcon two bytes differ (RSR and TSR), not only TSR.
- Options (a) TT/MFP with TSR `0x81`, (b) Falcon/SCC, (c) own bytes +
  COMPATIBILITY; the researcher recommends (a), matching the Bconmap table
  (device 6, MFP; XBIOS05). Open questions in the analysis, section "Offene
  Fragen". The owner's decision follows.

## Decision (owner, 2026-10-30)

1. **Option (a) TT/MFP**, matching XBIOS05 (device 6). Return value
   sign-extended to 64 bits per the ABI (`tos-api/src/trap.rs:6@TrapArgs`).
   The difference against Falcon is **ACCEPTED** with an entry in `docs/COMPATIBILITY.md`.
2. **Measure first, then fix:** a new permanent probe `rsprobe.c` (new, under `tosdump/probes/`)
   (model `mdprobe`, both sides against the oracle, input trace
   `bios-arg-trace`): TSR `0x00`/`0x08`/`0xFF` and P16 (where `Rsconf(-2)`
   answers from: record or shadow). **Report before the fix.**
3. `Rsconf` writes only `baudrate` and `flowctrl` into `Iorec(0)` (MFP path),
   not `ucr`/`datamask`.
4. Follow-up ticket [TOOL27](TOOL27.md): `rsprobe` cases to tosdiff once the
   Rsconf lock in `tosdump/core/cases.c:4050-4055@CR_RSCONF` allows it.
5. Ticket text on `Bcostat` corrected (above).

## Work, step 1 (developer, probe and measurement only)

- `rsprobe.c` + build/run scripts after `mdprobe` (`tosdump/Makefile`,
  `tosdump/build-mdprobe-newtos.sh`, `tosdump/probes/run-mdprobe.sh`);
  case draft in `docs/analysis/xbios06-rsconf-profile-2026-10-30.md`
  (P00–P17, S19–S21).
- Runs: oracle tt and falcontc, NewTOS raspi4b (with `bios-arg-trace`).
- No product code. Result as a measurement run; then a decision paper.

## Measurement step 1 (2026-10-30)

Probe `tosdump/probes/rsprobe.c`, run
`measurements/measurement-2026-10-30-xbios06-rsprobe/RUNINFO.TXT` (each side
twice, logs byte-identical; NewTOS with `bios-arg-trace`, trace checked).

- Upper half: tt/falcontc `ffffffff` with bit 31 set, NewTOS always 0.
- TSR readback: tt (Hatari MFP) read = written `| 0x80`
  (00→80, 08→88, FF→FF); falcontc only bit 3; NewTOS read = written.
- P16: tt and falcontc answer `Rsconf(-2)` from the `Iorec(0)` record (7),
  NewTOS from the shadow `RS_BAUD` (4).
- Record: tt writes only `baudrate` (0..15) and `flowctrl` (0..3); falcontc
  also `ucr`, `datamask`, `wr5`; NewTOS writes no field.
- Note: in the analysis §3.2 the bit labels for ucr `0x28`/`0x68` are
  swapped (measured: `0x28` → 7 bits, `0x68` → 5 bits; dated snapshot, not
  changed).
- The owner's fix decision was pending.

## Parked (owner, 2026-10-30)

No program on the card uses AUX or `Rsconf`; resume with MIDI
([IO01](IO01.md)). The measurements stay as evidence.

## Reopened (owner, 2026-11-20 and 2026-11-27)

TASK/BIOS23.md: EmuTOS is the yardstick, "no program calls it" no longer keeps a difference parked. The review
`docs/analysis/bios-parked-review-2026-11-20.md` (section XBIOS06) classes all three parts as (a), equal to EmuTOS
without hardware the Pi lacks: (1) sign extension, (2) TSR byte `0x81` and readback `written | 0x80` as a software
image of the 68901 flag, (3) `baudrate`/`flowctrl` written into `Iorec(0)` and `Rsconf(-2)` answered from the
record. The owner put XBIOS06 next in the queue after XBIOS11 (2026-11-20) and started it on 2026-11-27. The fix
decision is the one of 2026-10-30 above; the measurement of step 1 is its acceptance basis.

## Status history

- 2026-11-27: reopened (was "Status: PARKED (2026-11-11) | Priority: P2 | Reason: owner 2026-10-30: resume with MIDI/IO01, fix parked, measurement xbios06-rsprobe stays as evidence | Reopen: IO01 (MIDI) is taken up"): owner 2026-11-20 (TASK/BIOS23.md queue order) and 2026-11-27: started, fix as decided 2026-10-30
