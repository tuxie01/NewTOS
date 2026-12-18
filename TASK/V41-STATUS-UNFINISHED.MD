# V41 — receipt (developer): text effects in a 16-bit mode, with V39

Role: developer
Agent: developer-v41 (Opus, agent ae4c5b4c8cf17f93a)

Date 2026-12-18. Branch `v41` from `main` @ `254a21940`, in the harness worktree
`.claude/worktrees/agent-ae4c5b4c8cf17f93a` (a worktree under `target-agents/agent-ae4c5b4c8cf17f93a/wt` could not be
created from inside the harness worktree; scratch, kernels and runs are in the agent's scratch directory (target-agents, agent ae4c5b4c8cf17f93a),
6.2 GiB before cleanup). One commit names V41 and V39 (owner decision D4).

Spec: `docs/api/vdi/output/_text.md` "Text effects in a 16-bit mode" (R1-R9, "F_LIGHT in a 16-bit mode", "Scratch
buffers (owner D1)", "Decisions"), TASK/V41.md "Decisions (owner 2026-11-08)", "ZG013 added", "Spec gate ... the lead's
answers" 1-5; TASK/V39.md. EmuTOS read: `references/emutos/vdi/vdi_textblit.c` `text_blt` `:1281-1432`, `pre_blit`
`:352-436`, `outline`/`merge_byte` `:239-345`, `rotate` `:442-554`, `scale` `:672-741`, `check_clip` `:128`, `do_clip` `:176-231`,
`screen_blit16` `:967-1179`; `vdi/vdi_tblit.S` `normal_blit` (thicken `:1186-1214`, skew `:1278-1393`, light
`:1246-1261`); `vdi/vdi_text.c` `vst_load_fonts` `:1314-1315`, `vst_unload_fonts` `:1359-1360`, scratch defaults
`:95-121`, `:576-578`.

## What changed

- `tos-api/src/vdi/text/effect.rs` (new): the effect path. `glyph` runs `text_blt` from `check_clip` on for a glyph with
  thicken (weight != 0), skew or outline: `scale`'s output into the scratch (`put_scale_stage`), `pre_blit` (smear,
  the two skew loops R5, stride from `LOFF + ROFF` R4, `outline` with the last row reading its own result R3),
  `rotate`, `do_clip` (WORD arithmetic), `screen_blit16` (`blit16`: sliding window R1, the odd-byte step R6, the skew
  and outline adjustments R7). `Flat` is the scratch memory byte for byte; with a `vst_load_fonts` buffer it mirrors
  the caller's memory (bytes read are fetched first, every byte of the glyph's span is written back: D1, overlap
  included). `fast` is a shortcut for the common glyph (no outline, no rotation, own buffer, nothing to cut, cell <= 64
  px): same pixels, no scratch. `takes_effect_path` is the gate. Bounds: a cell wider or taller than 1024 px, negative
  width or no rows is not drawn; a stage byte outside the 136 KiB window is neither read nor written. The window comes
  from the heap at the first glyph that needs it (`window`): in `.bss` it pushed the debug rpi4 image past
  `STRAM_OS_RESERVE` (link error "kernel image + stack overruns STRAM_OS_RESERVE").
- `tos-api/src/vdi/text.rs`: `build_cell` and its helpers (`row_shr`, `row_shl1`, `row_or`, `skew_shifts`,
  `row_or_zero`) removed; `make_glyph` builds a plain cell only (no light step: V39; thicken with weight 0 cancelled);
  `output_glyph` dispatches to `effect::glyph`; `GlyphStores` gains the effect store; module docs. Tests: `agree`
  copies the effect store between the narrow and the wide run, new `effect_shortcut_equals_the_scratch_stages` (the
  shortcut against the scratch stages on a caller buffer, every built-in font and scale) and `light_changes_no_glyph`
  (V39, every effect, scale and right angle).
- `tos-api/src/vdi/backend.rs`: `RasterBackend::draw_glyph_rows` (default: row by row through `draw_glyph_sized`).
- `kernel/src/vdi_backend.rs`: `draw_glyph_rows` override. A slanted cell wholly on the screen and in the clip goes
  through the NEON expansion of V50 as `p` sheared expansions (rows `c, c+p, ...` of a cell whose shift steps by one
  `k` every `p` rows; the 8x16 skew mask gives `p = 2`), one cache clean for the box; any other row by row through
  `draw_glyph_sized`, which clips per pixel (D2).
- `tos-api/src/vdi/vwk.rs`: `Vwk::scratch: Option<TextScratch>` (`addr`, `offset`, `owner`), `TextScratch`.
- `tos-api/src/vdi/attributes.rs`: `vst_load_fonts` takes the scratch pointer with `contrl_ptr(0)` at the caller's width
  and the offset `CONTRL[11]` (LP64) / `CONTRL[9]` (ILP32) (lead's answer 1); `vst_unload_fonts` gives the own buffer
  back. `tos-api/src/vdi/workstation.rs`: comment. `tos-api/src/vdi/font.rs`: `write_mem`, the mirror of `read_mem`.
- `tos-api/tests/vdi_reference/cases_v33.rs`: the V33 harness passed `0x12345678` as scratch pointer ("not read"); now
  it is read, so the harness hands real (leaked) 160 KiB memory, the offset 2048 as the probe's `t13_scratch`.
- Docs: `_text.md` implementation notes rewritten (stale Phase 12 notes), F_LIGHT note, open points (D1 settled,
  NewTOS bound for absurd metrics, default scratch, oracle result of the skew model); `docs/COMPATIBILITY.md` "GDOS
  font chain": the "scratch buffer is not used" bullet now says the effect path uses it (D1), plain glyphs keep the
  V33 decision; `docs/analysis/deps/mapping.tsv`: rows for `pre_blit`, `outline`, `merge_byte`, `rotate`, `do_clip`,
  `scale`, `screen_blit16`, `normal_blit`, `text_blt`, `vdi_vst_load_fonts`, `vdi_vst_unload_fonts`
  (`deps --check-mapping`: 2016 rows, all resolve). 26 further docs and tickets: anchor line numbers only (the moved
  code lines; no `--fix-anchors` in this xtask, rewritten from doc-check's "nearest occurrence", word diff = numbers
  only). TASK/V39.md translated to English (touched for line 3).

## Verified (developer)

- **Builds:** `cargo xtask build --board qemu-virt` and `--board rpi4`, debug and `--release`: OK.
- **Clippy:** `cargo clippy -p tos-api --lib` 74 = 74 (main `254a21940`), `--lib --tests` 118 = 118; `cargo clippy -p
  kernel --features board-qemu-virt` / `board-rpi4` 196 = 196 each, same warnings per file. Delta 0.
- **Host tests:** `cargo xtask test` (full): 2658 passed, 0 failed, 7 ignored; `cases_v33::v33_absurd_metrics_do_not_panic`
  ok (lead's answer 4). Main baseline `cargo xtask test --fast` green before the change.
- **Probe run against the oracle** (my own run, scratch, not committed): VDPROBE `falcontc` on the pinned EmuTOS oracle
  (run `e1`, `VDPROBE.BIN` sha256 `fb3735440973c7a37ebf1e88944588591e74d0831d0599fffd29af29d4501942`), NewTOS on QEMU
  raspi4b release kernels head `fb16eb08e4e4e7229b11a45375720f09f387855679f5dca8a31c6124fa800eb3` and fix
  `e7f6eee1fe0979612c473eec65cc6da3f6f7a675d6108983b2b3ad9491b3cceb`, compared with `tosdump/probes/vdprobe-compare.py`
  (compare output head sha256 `0abebc8c…`, fix sha256 `28797d3c…`). 986 cases: head 332 differ, fix 7.

| Probe (differing px, head -> fix) | | Probe | |
|---|---|---|---|
| TXIs | 288 -> 0 | TUE (V39) | 53 -> 0 |
| TXQ | 278 -> 0 | TUEw (V39) | 7 -> 0 |
| TXQ3 | 0 -> 0 | TVF, TVG, TVH, TVI, TWA (V39) | 784 each -> 0 |
| TVU | 44 -> 0 | ZG013 | 98 -> 0 |
| TVUw | 40 -> 0 | Y145 / Y149 (D1 overlap) | 15844 / 9958 -> 0 |

| Group | cases | differ head (px) | differ fix (px) |
|---|---|---|---|
| Y (TY series) | 174 | 106 (148630) | 0 |
| ZA | 160 | 92 (13621) | 0 |
| ZB | 16 | 8 (3266) | 0 |
| ZC | 24 | 16 (4936) | 0 |
| ZD | 32 | 16 (1720) | 4 (165): ZD010 64, ZD011 13, ZD014 72, ZD015 16 = the D2 cases |
| ZE | 54 | 52 (16541) | 0 |
| ZF | 18 | 15 (20004) | 0 |
| ZG | 14 | 13 (5943) | 0 (ZG002/3/8/9/12/13 included) |

  The other three that differ, unchanged by the fix: K5D 593, TVZ 844 (other tickets per the ticket), TPH 1086 (not in
  the ticket's list; out-of-scope observation). Inferred readings settled by the oracle (lead's answer 2): the skew
  model (both loops, bold+skew wider than 16 columns, `weight > 1`, loaded fonts: all TY/ZE equal) and D2 on the right
  edge (the four cases differ exactly by EmuTOS' pixels at x >= 61, past the clip edge 60). No spec point contradicted.
- **txbench** (`measurements/measurement-2026-11-06-v41/method/txbench`, rebuilt, `TXBENCH.NAP` sha256 `66975b99…`
  = the cause run's; `txbench-run.sh` with `-icount shift=0,sleep=off`, release kernels above, ticks of `_hz_200`,
  fix run twice, identical):

| Case | head | fix |
|---|---|---|
| A clip off, plain | 61 | 56 |
| B clip on, plain | 56 | 52 |
| C bold | 64 | 64 |
| D skew + underline | 35 | **48** |
| E 9 chars | 40 | 37 |

  **D is slower (+13 ticks, +37 %).** Split by two probe kernels (glyph draw skipped): head D 15 CPU + 20 draw, fix
  (before the last loop rewrite) 29 CPU + 26 draw. The fix draws a skewed glyph as EmuTOS does, a 16-px window per row
  at its own slide (the parallelogram that is the point of V41), in two sheared expansions; head drew one rectangle of
  `8 + lean` px whose background erased the neighbour (the V41 defect). The CPU part is the two skew loops per row.
  Plain text (D3) is faster, bold equal.

## Tester handoff

- Probe: `tosdump/probes/run-vdprobe.sh emutos falcontc <dir>` and `newtos <dir> <kernel8.img>` (release rpi4 kernel of
  this branch), `vdprobe-compare.py`: expected 7 differing cases (K5D 593, TVZ 844, TPH 1086, ZD010 64, ZD011 13, ZD014
  72, ZD015 16 px), every case named in the acceptance equal.
- `vdi-all` table: not run by me; expected unchanged.
- txbench as above: expected A 56, B 52, C 64, D 48, E 37 on QEMU icount; D does not meet "not slower" (open point).
- Real Pi 4 only: the NEON sheared expansion (`draw_glyph_rows`) runs on QEMU too, but the cache clean of the slanted box
  and Fbench text timing (D3) are Pi matters; a skewed/bold dialog text (e.g. a desktop info line with effects) on the
  card is the visual check.

## Proposed rows (the lead routes them)

- `docs/DEVIATIONS.md`, remove (fixed): the `F_LIGHT` row ([V39]) and the "Skewed text in replace mode;
  `bold+skew+outline`" row ([V41]).
- `docs/DEVIATIONS.md`, add: | Skewed text whose slant crosses the right edge of the clip rectangle (probes ZD010,
  ZD011, ZD014, ZD015) | pixels outside the clip rectangle dropped | up to 8 px drawn past the right clip edge
  (`do_clip` cuts the rectangle, `screen_blit16` then slides the window right) | measured | sanctioned D2,
  `docs/COMPATIBILITY.md` ([V41]) |
- `docs/DEVIATIONS.md`, add: | `vst_load_fonts` with a scratch buffer, then plain (no-effect) text that is scaled or
  rotated | the buffer is not written | `scale`/`rotate` write it | read | V33 decision, `docs/COMPATIBILITY.md` "GDOS
  font chain" |
- `docs/DEVIATIONS.md`, add: | A font whose effect cell is wider or taller than 1024 px, or has a negative width | the
  glyph is not drawn, nothing written past the store | writes the scratch past any buffer | read | lead's answer 4,
  TASK/V41 |
- `docs/COMPATIBILITY.md`, text section, add: **Skewed text stays inside the clip rectangle (TASK/V41 D2, owner
  2026-11-08).** EmuTOS cuts a skewed cell as a rectangle (`do_clip`) and then slides the window right as it draws up
  the glyph, so the top rows can land up to `LOFF + ROFF` pixels past the right clip edge (measured: ZD010, ZD011,
  ZD014, ZD015). NewTOS draws the same pixels and drops those outside the clip rectangle. Observable: only for italic
  text cut by the right edge of a clip rectangle.

## Proposed docs/STATUS.md line

2026-12-18 — V41 + V39 implemented on branch `v41`: own text-effect path for 16-bit modes (scratch stages as EmuTOS,
caller's `vst_load_fonts` buffer used per D1, skewed rows slid per row, clip D2, `F_LIGHT` gone from glyph cells);
VDPROBE 332 -> 7 differing cases (ZG013 equal: V45 can be brought to the owner); txbench skew case slower (open).

## Out-of-scope observations

- TPH differs by 1086 px at `main` and after the fix (not in V41's list of other tickets).
- `chup` 3600: EmuTOS' `rotate` would treat it as 2700 (`rotate` tests `== 900` / else), NewTOS draws it unrotated as
  before; not measured.
- ZG013 is now equal: V45's closing is the lead's to bring to the owner (TASK/V41.md "ZG013 added").
- The xtask of this tree has no `doc-check --fix-anchors` (CLAUDE.md names it, TASK/TOOL49.md).

## Open points

1. Acceptance "txbench not slower than before the fix" is not met for case D (skew + underline, 35 -> 48 ticks); the
   other cases are equal or faster. The cost is the per-row windows EmuTOS draws; a decision (accept for D3/Fbench on
   the Pi, or a further speed ticket) is needed.
