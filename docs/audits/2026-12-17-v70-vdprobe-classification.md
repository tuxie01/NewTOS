# Audit V70 — classification of the `vdprobe` cases that differ from the oracle

## 1. Header

| | |
|---|---|
| Scope | Every case of `tosdump/probes/vdprobe.c` that differs between the pinned oracle (profiles `tt` and `falcontc`) and NewTOS `raspi4b` at `main`, one class each ([V70](../../TASK/V70.md)) |
| Date | 2026-12-17 |
| NewTOS commit | `d09b817ac` (frozen detached worktree; `main` moved to `b66d7cc52` during the run with two docs-only commits, nothing under `kernel/`, `tos-api/`, `tos-types/`, `tosdump/`) |
| EmuTOS commit | `1a7484aba1bfba23e2c0899e243b6d8177fe41df` |
| ROM | `tools/oracle/etos512de-1a7484ab.img`, sha256 `323c87bb…d2750c` |
| Hatari | 2.6.1, `tools/oracle/hatari.cfg` via `tools/hatari-oracle.sh` |
| Image | card `6b39f8e6…cb14f` (`tools/mkcard.sh` through `tosdump/probes/run-vdprobe.sh`), kernel8.img `60c14b11…1359f3` (rpi4 release) |
| Boards | QEMU 11.0.2 `raspi4b`, `serial=on`; oracle profiles `falcontc` (640×480 16-bit truecolor, the NewTOS device model, ADR-024) and `tt` (640×480, 4 planes) |
| Canary | `canary tt: OK`, `canary falcontc: OK` (`docs/analysis/ORACLE.md` §6) |
| Case table at the audited commit | `vdi-all.tsv` vs `EMUTOS-1a7484ab-VDI-all-falcontc`: 0 of 182 differ |
| Run | `measurements/measurement-2026-12-17-v70/RUNINFO.TXT` |
| Machine | Ingo's Mac mini, macOS 27.3, Claude Code 2.1.351 |

**Result in one line.** `falcontc`: 332 of 986 cases differ in the BIN and 2 in the LOG; every one is class (a) or
(b), none is new. `tt`: 795 of 986 differ; 793 of them are not observable with this probe on a 4-plane device (the
oracle refuses the read-back), 2 are a measured device parameter. The per-case table is
`measurements/measurement-2026-12-17-v70/analysis/classification.tsv` (no row unclassified).

**Method.** The class comes from measured bytes, not from case names. The pinned oracle's bytes of each of the 332
falcontc cases equal those of the V41 run of 2026-11-06 (`measurements/measurement-2026-11-06-v41/RUNINFO.TXT`,
oracle `e1`), so the probe cases are unchanged. For each case the script compares NewTOS's bytes today with that run's
NewTOS (`n-head`, main `1f1ffdb7`) and with its two scratch candidates, `c9` (the V41 effect path) and `c39` (`c9`
without the light mask). Where NewTOS's bytes are unchanged since then and a candidate equals the oracle, the
candidate removed exactly today's difference. The four V41 BINs, which are gitignored in their run, are kept
gzipped in this run (`measurements/measurement-2026-12-17-v70/v41-inputs/`) with sha256 values that match the V41 RUNINFO. A replay from the committed
`.gz` files gives the same table byte for byte.

## 2. Findings

No class (c) case, so no new deviation in NewTOS. Three S4 items about the instrument and the docs:

### VDPROBE-001 — S4 — MEASURED — `vdprobe` cannot see a screen case on the oracle profile `tt`

- **Observed via:** `measurements/measurement-2026-12-17-v70/probe/e-tt`. 793 of 986 cases hold only the probe's fill word `0x5A5A`
  (`measurements/measurement-2026-12-17-v70/analysis/three-way.txt`: 461 of them equal on falcontc, 332 differ there). The probe reads the screen back with
  `vro_cpyfm` into a 16-plane memory MFDB (`tosdump/probes/vdprobe.c:151@grab`). EmuTOS returns before copying
  when the plane counts differ: `if (info->s_nxwd != info->d_nxwd) return;`
  (`references/emutos/vdi/vdi_raster.c:1360-1361`; the screen has 4 planes on tt, so `s_nxwd` is 8 and `d_nxwd` is 32).
  So on tt the probe sees only the 193 memory-form cases (W*, TR*).
- **Effect:** V70's step 1 ("run on tt and falcontc") gives no tt evidence about drawing. This is not a NewTOS
  defect. ADR-024 makes the falcontc profile NewTOS's colour reference, and tt is the reference for geometry.
- **Case that would settle it:** a tt variant of `grab` that reads into a memory form of `vq_extnd(1)` `INTOUT[4]`
  planes and compares by pen (`vdprobe-compare.py` already maps pens per side from `CAL`). Tool work, not done here.
- **Route:** researcher (instrument). Retest: `run-vdprobe.sh emutos tt` after the change.

### VDPROBE-002 — S4 — MEASURED — `docs/DEVIATIONS.md` lacks rows for two sanctioned deviations that `vdprobe` shows

- **K5D** (`v_fillarea`, 1030 vertices): 593 px. NewTOS fills the triangle of the first 1024 vertices, while the
  oracle fills nothing (`measurements/measurement-2026-12-17-v70/analysis/pairs-byname.txt`: 574× E `ffff`/N `0000`). This is the behaviour that
  `docs/COMPATIBILITY.md` records ("`v_fillarea` with 1024 or more vertices closes the polygon cleanly", decision C,
  V22), and it matches what is recorded there. `docs/DEVIATIONS.md` has no row for it.
- **TXZ** (LOG): after a child loads a font chain and ends without unloading, `vqt_name(2)` gives id 7 "AUDIT FONT
  SEVEN" on EmuTOS and id 1 "6x6 system font" on NewTOS. `vst_font` gives 7 and 1, and the `vqt_attributes`
  cells differ (`measurements/measurement-2026-12-17-v70/analysis/log-diff-falcontc.txt`). This is what `docs/COMPATIBILITY.md` "GDOS font chain", point
  "Memory of an ended program", records ("its fonts are gone at once"; "a current font there reads as `fon6x6`").
  `docs/DEVIATIONS.md` has no row for it.
- **Route:** researcher (doc). The rule is "a difference found and not fixed adds a row" (CLAUDE.md companion
  documents). Retest: none (doc only).

### VDPROBE-003 — S4 — MEASURED — two `docs/DEVIATIONS.md` VDI rows state a status the measurement does not support

- The V42 row says "open (P4)", but the ticket is PARKED (`TASK/V42.md` line 3). TVZ still differs (844 px).
- The V45 row says "likely done, to be confirmed". Measured today: ZG012 is equal, ZG013 still differs by 98 px.
  V45's acceptance ("ZG012, ZG013 equal to the oracle") is not met. The claim "the rest of ZG013 is skew (V41)" comes
  from V31's receipt. No candidate measured it: the V41 candidates predate the V31 fix (`17bcaf56f`, after
  `1f1ffdb7`), and ZG013 is not on V41's acceptance list.
- **Case that would settle it:** ZG013 with the V41 fix applied. If it then equals the oracle, V45 is done. If not, V45
  has a cause of its own.
- **Route:** researcher (doc). The lead may add ZG013 to V41's acceptance.

## 3. Open tickets in scope

| Ticket | State | Cases (falcontc) | Today |
|---|---|---|---|
| [V41](../../TASK/V41.md) | OPEN | 305: 299 removed by the V41 candidate `c9`; Y145, Y149 (D1); ZG002/003/008/009 | DIFF |
| [V39](../../TASK/V39.md) | OPEN (fix with V41, D4) | 23: TUE TUEw TVF TVG TVH TVI TWA, ZA032-035, ZA072-075, ZA112-115, ZA152-155 | DIFF |
| [V42](../../TASK/V42.md) | PARKED | TVZ | DIFF (844 px, unchanged) |
| [V45](../../TASK/V45.md) | PARKED | ZG012 EQUAL, ZG013 98 px | DIFF (ZG013 only) |
| [V52](../../TASK/V52.md) | PARKED | TPH (BIN 1086 px, LOG `vsl_width` 3 vs 9) | DIFF |

V41's 305 cases by series: Y 106, ZA 76, ZE 52, ZC 16, ZD 16, ZF 15, ZG 12, ZB 8, TVU/TVUw 2, TXIs 1, TXQ 1. By root
of V41's attribution (a case can have several roots): R1 206, R2 136, R5 90, R7 85, R6 47, R4 35, R8 11, R9 10, R3 6.
33 cases have no attribution row: the attribution ran before ZF/ZG existed, plus ZA037/038/077/078/117/118 (light
plus skew), which `c9` removes all the same (`measurements/measurement-2026-12-17-v70/analysis/v41-roots.txt`). Note for V41's fix: by decision D2 the cases
ZD010/011/014/015 will stay different after the fix and then need their DEVIATIONS/COMPATIBILITY rows, as V41
already states.

## 4. Coverage matrix

Status per group of cases (function under test). The class reasons are in §8 and in `classification.tsv`.

| EmuTOS path | NewTOS | Cases (falcontc diff/total) | falcontc | tt | Case IDs |
|---|---|---|---|---|---|
| `text_blt`/`screen_blit16`/`pre_blit` effects (bold, skew, outline) | `tos-api/src/vdi/text.rs` effect path | 299+4+2 of Y, Z*, TVU, TXIs, TXQ | DIFF (b) V41 | not observable | see §3 |
| `F_LIGHT` in truecolor | `text.rs` `build_cell` | 23 | DIFF (b) V39 | not observable | see §3 |
| `ok_for_direct_blit` past 4096 chars | text path | 1 (TVZ) | DIFF (b) V42 | not observable | TVZ |
| scaled text with clip and skew | text path | 1 (ZG013) | DIFF (b) V45 | not observable | ZG013 |
| handler writes into the `PTSIN` copy (`arb_corner` in `vs_clip`) | VDI dispatcher, `vs_clip` | 1 (TPH) | DIFF (b) V52 | LOG as falcontc | TPH |
| `v_fillarea` ≥ 1024 vertices | `primitives.rs` `v_fillarea` | 1 (K5D) | ACCEPTED (COMPAT decision C) | not observable | K5D |
| GDOS font chain, loader ended | `vst_load_fonts` chain walk | LOG TXZ | ACCEPTED (COMPAT "GDOS font chain") | as falcontc | TXZ |
| `vrt_cpyfm` 1 → 16-plane memory colours | raster | Wd01d, Wd11d | EQUAL | ACCEPTED (device: TT palette in `vrt_cpyfm16`) | Wd01d Wd11d |
| `v_opnvwk` colour count, `v_get_pixel` word | workstation, inquiry | LOG H00, K10, K16A | EQUAL | ACCEPTED (device, ADR-024) | H00 K10 K16A |
| all other drawing (K*, L*, P*, T*, TR*, W*, rest of TV/TX/TP) | | 0 of 654 | EQUAL | 191 memory cases EQUAL to falcontc, rest not observable | `measurements/measurement-2026-12-17-v70/analysis/compare-falcontc.txt` |

Counts on falcontc: EQUAL 654 cases, ACCEPTED 1 BIN case + 1 LOG case, DIFF 331 cases + 1 LOG (TPH). Every DIFF
belongs to an open or parked ticket. Bug density for new confirmed bugs: 0.

## 5. New cases

None added. The tt read-back variant is proposed under VDPROBE-001.

## 6. Measured vs. open

Measured: all three probe runs, both comparisons, the LOG diffs, the case-by-case match against the V41 run, and
`vdi-all` (0 of 182). The oracle falcontc and NewTOS BINs are byte-identical to the V36 run at `870b7d273`
(`measurements/measurement-2026-12-17-v36/RUNINFO.TXT`).

Reasoned, not measured:
- ZG002/003/008/009 are classed V41 because V37's receipt records today's counts (500/1024/604/1296) as the V41
  rest. The differing pairs show the V41 R1 pattern seen in ZG000, which `c9` removes (cell rectangle against
  parallelogram, ink lost; `measurements/measurement-2026-12-17-v70/analysis/pairs-byname.txt`). No candidate was built after V37.
- ZG013 (V45/V41): see VDPROBE-003.
- Probe inputs are not traced on NewTOS. No VDI argument tracer exists; the same C source runs on both sides.
- The tt drawing (VDPROBE-001).

## 7. Real-Pi4 list

None. The scope is raster output read back through the VDI, with the same code path in QEMU.

## 8. Acceptable deviations

- **K5D**: `docs/COMPATIBILITY.md`, "`v_fillarea` with 1024 or more vertices", decision C. It behaves as recorded:
  NewTOS draws the first 1024 vertices closed, EmuTOS an undefined shape.
- **TXZ**: `docs/COMPATIBILITY.md`, "GDOS font chain", point "Memory of an ended program". It behaves as recorded.
- **tt, 793 cases**: device. The TT screen has 4 planes, and the oracle refuses the 16-plane read-back
  (`references/emutos/vdi/vdi_raster.c:1360-1361`). The same ROM and probe read back on falcontc, and NewTOS's
  device is the 16-plane Falcon truecolor workstation (ADR-024).
- **tt Wd01d, Wd11d**: device. The colours come from the workstation palette
  (`references/emutos/vdi/vdi_raster.c:1234-1236`, through `MAP_COL` at `:1391`). The oracle's tt and falcontc
  differ from each other (40 words each), and NewTOS equals falcontc.
- **tt LOG H00** (colours 16 vs 256, `references/emutos/vdi/vdi_control.c:206`), **K10, K16A** (`v_get_pixel`
  colour index vs truecolor word, `references/emutos/vdi/vdi_fill.c:1105-1114`): device. NewTOS equals falcontc, and
  ADR-024 point 1 applies.

## 9. Out-of-scope observations

- The V41 RUNINFO cites its probe BINs, but they are gitignored (`*.bin`) and exist only in the main tree's working
  copy. This run keeps gzipped copies (`measurements/measurement-2026-12-17-v70/v41-inputs/`).

## 10. Cleanup

No probe code was written. Nothing changed in the frozen tree except the build outputs (`target/`, `tosdump/build`).
No `AUDIT:` marker was needed: there is no probe image of my own, and the permanent `vdprobe` ran unchanged. No disk
profile was used, so there is no Hatari disk clone. The scratch replay directory was deleted.
