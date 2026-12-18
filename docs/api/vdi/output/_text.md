# VDI text output — `v_gtext` (Phase 00b D4)

> Source: EmuTOS @ `1a7484ab` — `vdi/vdi_text.c:546` (`vdi_v_gtext`),
> `:288` (`output_text`), `:176` (`calc_width`); glyph blit in
> `vdi/vdi_textblit.c`. Calling convention:
> [`../_dispatcher.md`](../_dispatcher.md). Text attribute state from the
> [`Vwk`](../../structures/vwk.md), set via the
> [text attribute setters](../attributes/_text.md) and summarised in
> [`../_state.md`](../_state.md). **No output array, no error return.**
>
> The **justified** text variant (`v_justified`) is **GDP sub-opcode 10 of
> opcode 11 (`v_gdp`)**, not opcode 11 itself — it is documented in
> [`_gdp.md`](_gdp.md#justified-text-sub-op-10). This file covers the
> plain graphic-text output `v_gtext` (opcode 8).
>
> **Contract vs. reference** — see [`docs/COMPATIBILITY.md`](../../../COMPATIBILITY.md).
> **Contract:** opcode 8; the `INTIN[]` character-code array with count in
> `CONTRL[3]` (one ADE code per WORD); `PTSIN[0..1]` as the single
> alignment point; which text attributes are consulted; the "no output"
> shape. **Reference:** `calc_width`, the alignment arithmetic in
> `output_text`, the DDA scaling, and the glyph blit (`vdi_textblit.c`) —
> NewTOS reimplements the raster text path with its own font subsystem.

| Op | Fn | Input | Draws |
|----|----|-------|-------|
| 8 | `v_gtext` | `CONTRL[3]` = char count; `INTIN[i]` = char code (one WORD each); `PTSIN[0..1]` = alignment `(x,y)` | the string in the current font, size, effects, rotation, colour and writing mode |

Native ABI: GEM trap `svc #2`, selector 115 in `x0`, `VDIPB*` in `x1`;
opcode 8 in `CONTRL[0]`, handle in `CONTRL[6]`, char count in `CONTRL[3]`,
codes in `INTIN[]`, position in `PTSIN[0..1]`. Dispatcher pre-loads
`CONTRL[2]=CONTRL[4]=0` (no outputs; `jmptb1[7]={0,0}`, `vdi_main.c:39`).

## EmuTOS source

**Primary location:** `vdi/vdi_text.c:546` — `vdi_v_gtext(Vwk *vwk)`, which
calls `output_text(vwk, CONTRL[3], INTIN, -1, NULL)` (`:548`). The width
argument `-1` means "compute the natural width" (via `calc_width`); the
`NULL` `justified` argument means "no justification" (that is the
distinction from GDP sub-op 10).

**Helpers called (reference):**
- `vdi_text.c:288` — `output_text()` — snapshots the draw state, applies
  alignment, walks the string, blits each glyph.
- `vdi_text.c:176` — `calc_width()` — computes the run width for
  horizontal alignment (accounts for monospace/proportional, scaling,
  thicken/skew/outline).
- `vdi_textblit.c` — the glyph bit-blit (clipping, effects, rotation).

**Globals read (attribute state, from `Vwk`):** `cur_font` (face + metrics
+ `dat_table`/`form_width`), `dda_inc`/`t_sclsts`/`scaled` (size scaling),
`wrt_mode`, `style` (effect bits `F_THICKEN`/`F_LIGHT`/`F_SKEW`/
`F_UNDER`/`F_OUTLINE`), `chup` (rotation 0/900/1800/2700), `h_align`/
`v_align`, `text_color` (applied by the blit), the clip rect. Reads
`CONTRL[3]` (char count), `INTIN[]` (codes), `PTSIN[0..1]` (position).

**Globals written (reference):** many Line-A blit globals (`DDAINC`,
`WRT_MODE`, `CLIP`, `XMINCL..YMAXCL`, `STYLE`, `CHUP`, `WEIGHT`,
`LITEMASK`, `SKEWMASK`, `LOFF`/`ROFF`, `FBASE`, `FWIDTH`, `DESTX`/`DESTY`,
…) — the assembler-support mirror; NewTOS replaces these with backend
parameters.

**Build configuration:**
- `CONF_WITH_VDI_TEXT_SPEEDUP` (default **1**, `include/config.h:1636-1638`) enables
  a direct-blit fast path (`ok_for_direct_blit`, `vdi_text.c:227`) taken
  only when there are no effects, no rotation, and left alignment. A pure
  raster optimisation — **reference**, no observable effect on the output.
- `HAVE_BEZIER` = 0 (`vdi_defs.h:18`) — not relevant to `v_gtext`.

## Source extraction summary

`v_gtext` draws a run of characters at a single anchor point using the
current text attributes. The character codes arrive **one ADE code per
`INTIN` WORD** (not packed bytes); `CONTRL[3]` is the character count.
`PTSIN[0..1]` is the *alignment point* — the glyph origin is derived from
it by the current horizontal/vertical alignment, not a fixed corner.

`output_text` first quick-outs if `count <= 0`. It computes the run width
(`calc_width`) to place the alignment point, snapshots the `Vwk` draw
state (font base/width, scaling DDA, writing mode, clip rect, effect
masks, rotation) into the blit globals, then converts `PTSIN[0..1]` into
the glyph origin using `h_align` (0=left, 1=centre, 2=right) and `v_align`
(0=baseline, 1=half, 2=ascent, 3=bottom, 4=descent, 5=top). Skew and
outline shift the origin slightly (outlined text starts one pixel earlier,
`vdi_text.c:347-352`). It then blits each glyph from the font bitmap,
advancing by the per-character cell width and honouring `wrt_mode` and the
clip rectangle.

Effects (`style`) drive the blit: `F_THICKEN` (bold), `F_LIGHT` (grey via
`LITEMASK` in the planar path only; **no effect on glyph cells in a 16-bit mode**,
see [Text effects in a 16-bit mode](#text-effects-in-a-16-bit-mode)), `F_SKEW` (italic via `SKEWMASK` + left/right offsets),
`F_UNDER` (underline placed inside the cell, `:399-405`), `F_OUTLINE`.
Rotation `chup` is one of 0/900/1800/2700 on the screen driver (3600 folds
to 0). The size scaling state (`scaled`/`dda_inc`/`t_sclsts`, set by
`vst_height`/`vst_point`) may double or DDA-scale the glyphs.

## Trap interface

| | |
|--|--|
| Opcode | `CONTRL[0] = 8` |
| Handle | `CONTRL[6]` (resolved to the drawing `Vwk`) |
| `# INTIN` (`CONTRL[3]`) | character count — `INTIN[i]` = char `i`'s ADE code (one WORD) |
| `# PTSIN` (`CONTRL[1]`) | 1 — `PTSIN[0..1]` = alignment `(x,y)` |
| `# INTOUT` / `# PTSOUT` | 0 / 0 |

Native ABI: GEM trap `svc #2`, selector 115 in `x0`, `VDIPB*` in `x1`.

## Inputs

| Slot | Name | Meaning |
|------|------|---------|
| `CONTRL[3]` | char count | number of character codes (one WORD each) in `INTIN`; **the string length is `CONTRL[3]`, there is no NUL terminator** |
| `INTIN[i]` | char code | ADE (Atari Device Encoding) code of character `i`; used to index the font's `off_table`/`dat_table` |
| `PTSIN[0]`, `PTSIN[1]` | `x`, `y` | the alignment point (raster coordinates); the glyph origin is derived from it via `h_align`/`v_align` |

Each `INTIN[i]` is a full WORD holding one character code — the GEM-side
binding passes the string as an array of WORDs, not packed bytes.

## Outputs

**None.** No `INTOUT`, no `PTSOUT` (`{nptsout,nintout}={0,0}`). No error
return — an invalid handle is a dispatcher no-op; `count <= 0` draws
nothing.

## Verification criteria

- **Nominal:** `CONTRL[3]=N`, `INTIN[0..N-1]` = the ADE codes,
  `PTSIN=[x,y]`, default attributes (left/baseline, `cur_font`=system
  font, no effects, `chup=0`) → `N` glyphs placed left-to-right with the
  baseline through `y` and the first glyph's left edge at `x`, in
  `text_color`, clipped to the `Vwk` clip rect when `clip` is on.
- **Length via `CONTRL[3]`:** with `CONTRL[3]=3` only three glyphs draw,
  regardless of any following `INTIN` slots — the count, not a terminator,
  bounds the string.
- **Empty string:** `CONTRL[3]=0` (or negative) draws nothing (no error).
- **Centre alignment:** `h_align=1` with the same input places the run so
  its width straddles `x` (origin shifted left by `width/2`).
- **Effects/rotation are read here:** setting `style`/`chup` via
  `vst_effects`/`vst_rotation` before the call changes the rendered glyphs
  (bold/italic/underline/outline, right-angle rotation).

## Edge cases discovered in source

1. **The character count is `CONTRL[3]` (the `INTIN` count), not a
   terminator.** `v_gtext` passes `CONTRL[3]` straight to `output_text` as
   `count` (`vdi_text.c:548`); there is no scan for a NUL. A caller sets
   `CONTRL[3]` to the exact number of glyphs.
2. **Codes are one-per-WORD.** `calc_width` and the blit both step `str`
   one WORD per character (`vdi_text.c:189`); a program must not pack two
   chars into one WORD.
3. **Alignment substitutes 0 for out-of-range values.** `output_text`'s
   `h_align`/`v_align` `switch` use the `default` (left/baseline) for any
   value outside the documented range (`vdi_text.c:354-390`), matching the
   `vst_alignment` setter which already clamps to 0.
4. **Outlined text shifts the origin one pixel earlier** and widens the
   run (`+2px` per char in `calc_width`, `vdi_text.c:207-208,352`), which
   moves the centre/right alignment point too.
5. **`v_gtext` never fails on a missing font** — `cur_font` always points
   at a loaded face (the system font at open, per
   [`../attributes/_text.md`](../attributes/_text.md)); an unmapped char
   code indexes the font's fallback glyph, not an error.

## Underline

`F_UNDER` draws `ul_size` lines once the run is out (`output_text`,
`vdi_text.c:500-542`), at every `chup`, for `v_gtext` and `v_justified` alike:

- From `startx` to the pen *behind* the last glyph: `line->x2 = DESTX` at 0 and
  1800, `line->y2 = DESTY` at 900 and 2700 (`:504-510`). `abline` draws that end
  point too, so at `chup` 0 the rule is one pixel longer than the glyph cells
  (measured: `tosdump/cases/vdi-v18-t2.tsv` 61/67, control 64). `startx`,
  `DESTX` and `DESTY` all carry the outline's shift (`:410-413`), the justified
  horizontal run as well (measured: probe TVN).
- `LN_MASK` starts as `lighten` under `F_LIGHT`, else solid (`:513-516`), and
  carries over from line to line: `abline` turns it once per pixel of a vertical
  line and not at all for a horizontal one, then `rorw1` turns it after every
  line (`:541`). The second line of a light, doubled underline holds the opposite
  dots (measured: probes TVF, TVG, TVH, TVI, TWA).
- With `clip` on each line goes through `clip_line` first, with `clip` off it does
  not (`:519-534`).
- The end pixel in XOR mode follows `abline`'s `LSTLIN`, which the last `polyline`
  left behind (`vdi_text.c:527,534` call `abline` directly): TRUE after one of two
  or more points, the normal case (probe TVJ), FALSE after a one-point `v_pline`,
  where a non-vertical rule loses its far end — the right one at 0 and 1800, as
  `abline` draws left to right (probes TVK, L40X–L40Zb); a vertical rule at 900
  and 2700 never does (L40Za). Who writes the flag:
  [`_lines-markers.md`](_lines-markers.md) § `LSTLIN` (TASK/V40).

## Clipping off

With `vs_clip(0)` nothing cuts text. `check_clip` and `do_clip` return 0 at once
(`vdi_textblit.c:128-133`, `:176-183`) and `screen_blit16` writes every cell pixel
at `v_bas_ad + DESTX * 2 + (UWORD)(DESTY + DELY - 1) * v_lin_wr`, one `v_lin_wr`
less per row above that (`:1033-1037`), without a bounds check; the underline is
`abline` without `clip_line`. So at every `chup` and in every writing mode a cell
pixel past the right edge lands in the next row, one left of `x = 0` at the end of
the previous row (measured: `vdi-v18-t2.tsv` 70/76, controls 74/79; probes TUA-TUD,
T14B, T14C, T14G, T14H, TVB, TVC, TVD, TVR, TVS, TVT, TVV, TVW, TVY).

`(UWORD)` makes a cell that lies wholly above row 0 land 65536 rows down, past any
store. NewTOS keeps the cast (`glyph_unclipped`, `tos-api/src/vdi/line.rs:114@glyph_unclipped`)
and drops every pixel outside the logical screen; EmuTOS writes the memory there, not
measured for that reason (`docs/COMPATIBILITY.md`, "Text drawn with clipping off").

**The one on-screen difference, open:** `ok_for_direct_blit` compares `DESTX + width`
with the screen in `WORD`s (`vdi_text.c:273`), and `width` wraps for a run of 4096 or
more characters of the 8-pixel font, unscaled, without effects. EmuTOS then takes the
direct blit, whose destination pointer never wraps: the characters from number 4096
on land 51 rows further down (32768 / 640), where NewTOS, on the general path as for
any other run, wraps the `WORD` pen (probe TVZ, 844 words).

## Scaled glyphs: the horizontal DDA

With `vwk->scaled` set (a `vst_height`/`vst_point` size the ring has not,
[`../attributes/_text.md`](../attributes/_text.md)) `output_text` hands `SCALE`,
`DDAINC` = `dda_inc` and `SCALDIR` = `t_sclsts` to `text_blt` (`vdi_text.c:311-313`)
and seeds the horizontal accumulator once per call, `XDDA = 32767` (`:457`); it carries
from glyph to glyph. Per glyph (`vdi_textblit.c`):

- On entry the cell's size comes from `char_resize`: `dely = char_resize(0x7fff, DELY)`,
  `delx = char_resize(XDDA, DELX)` (`:1304-1308`). `char_resize` returns `size << 1` when
  `dda_inc == 0xFFFF`, otherwise `size` (scale up) or 0 (scale down) plus the carries of
  `size` steps of `dda_inc`, at least 1 for a non-zero `size` (`:1257-1278`). It reads
  `XDDA` and leaves it. The pen moves by this `delx`, plus the outline pixels and a
  proportional font's `WEIGHT` (`upda_dst`, `:1402-1417`).
- `check_clip` gets that cell, `delx` with `LOFF + ROFF` under skew and both sides with the
  outline pixels, swapped at 900/2700, at `DESTX`/`DESTY` after the `chup` shift
  (`:1310-1342`). A cell wholly outside the clip window (`-1`, `:128-166`) jumps to
  `upda_dst` (`:1344-1346`): no `scale()`, no blit, `XDDA` unchanged. With clipping off
  `check_clip` returns 0 (`:132-133`), every glyph is scaled.
- Otherwise `scale()` scales the glyph: every row through `scaleup`/`scaledown`, each row
  seeded with `XDDA` (`:587`, `:638`), then the spacing loop runs `DELX` steps of `dda_inc`
  from `XDDA`, gives the scaled glyph's width and stores the sum in `XDDA` (`:722-736`). This
  loop has neither the exact-double shortcut nor the "at least 1" of `char_resize`.

So which source columns of a scaled glyph are doubled (or dropped) depends on the glyphs
scaled before it in the same call, and a glyph wholly outside the clip window does not
count (measured: `tosdump/cases/vdi-v18-t2.tsv` 86/90, control 94; probes T14E, T31A-T31E,
the last for `v_justified`, the three right angles and the scale-down DDA).

At an exact double `XDDA` falls by `DELX` per scaled glyph. The glyph that finds it below
`DELX` — in the 8-pixel font the 4096th of a call, then every 8192nd — doubles one source
column less and is one pixel narrower, while the pen still moves `DELX * 2` (measured:
probe T14K, 26 pixels; controls T14L with 4095 characters and T14M with clipping on, where
only the visible glyphs are scaled). Reachable only when that many glyphs of one call are
scaled: clipping off, or a clip window they pass. NewTOS does the same (TASK/V31).

## Text effects in a 16-bit mode

Spec gate of TASK/V41 (with V39, owner D4). Everything below is `vdi/vdi_textblit.c`
(`text_blt` and what it calls) unless a file is named, `TRUECOLOR_MODE` = `v_planes > 8`
(`vdi/vdi_defs.h:22`), `CONF_WITH_VDI_16BIT` = 1 in the reference build
(`docs/api/_emutos-config.md:215`). The oracle runs `falcontc` (measurements, V41 RUNINFO).
**Contract:** the pixels of the framebuffer after the call. **Reference:** the buffers and loops
that make them; a NewTOS effect path may be built any way that gives the same pixels (and, by D1,
the same scratch bytes, below). The planar path (`v_planes <= 8`, `normal_blit` straight onto the
screen) is **not** specified here (Open points).

Terms, per glyph after `scale()` (`:1352-1355`): `W0 = DELX`, `H0 = DELY` (scaled values,
`:736`), `weight = WEIGHT` = `cur_font->thicken` (`vdi_text.c:327-328`), `skew = LOFF + ROFF`
(`vdi_text.c:333-342`; both 0 without `F_SKEW`), `ol` = 1 with `F_OUTLINE` else 0,
`OUTLINE_THICKNESS` = 1 (`vdi_defs.h:126`). Row 0 of a buffer is its top row; blitting runs
bottom-up (`:365`, `:1208`).

### Which glyphs take the effect path (`text_blt`)

1. `F_THICKEN` with `WEIGHT == 0` is cancelled **before** any other test (`:1311-1316`): such a
   glyph is a plain glyph.
2. In a 16-bit mode `pre_blit` runs iff the (possibly cancelled) `STYLE` has any of
   `F_SKEW|F_THICKEN|F_OUTLINE` (`:1368-1372`, `:1380-1383`). `F_LIGHT` and `F_UNDER` alone do not.
3. Order of the stages: `scale` (if `SCALE`) -> `pre_blit` -> `rotate` (if `CHUP != 0`,
   `:1385-1388`) -> `do_clip` -> `screen_blit` -> `screen_blit16` (`:1397-1400`). A glyph the first
   `check_clip` calls wholly outside (`-1`) skips all of it and only moves the pen (`:1344-1346`).
4. The pen advance (`upda_dst`, `:1402-1417`) is independent of the buffer width: `+2*ol`, and
   `+weight` only for a **proportional** font (`!MONO`). Skew never advances the pen.
5. The gate rectangle for `check_clip` and for `CHUP == 900/1800/2700` position shifts uses
   `delx = W0 (+ weight if !MONO) + skew + 2*ol`, `dely = H0 + 2*ol` (`:1311-1342`).
   **For a MONO font the weight is missing here but present in the buffer (R2).**

### `pre_blit`: the effect cell (`:352-436`)

Geometry, all cited from the lines named:

| Quantity | Value | Line |
|---|---|---|
| bold width | `bw = W0 + weight` if `F_THICKEN`, **also for a MONO font** (`smear = weight`) | 370-375 |
| outline | `dest_width += 3`, `tddad = 1`, `DELY += 2`, `dest_height = H0 + 3` (else `H0`) | 380-388 |
| `vars->width` | `bw` (the `+3` is taken off again for outline, `width -= 3`) | 389, 406 |
| `vars->DELX` | `bw + skew + 3*ol - ol = W0 + weight + skew + 2*ol` | 390-391, 407 |
| `vars->DELY` | `H0 + 2*ol` | 386 |
| row stride (bytes) | `(((bw + 3*ol + skew) >> 4) << 1) + 2` — from `LOFF + ROFF`, **not** from the lean the skew mask really produces (R4) | 392-393 |
| buffer | `SCRTCHP + buffa`, `dest_height * stride` bytes, row stride as above, flat memory (a row that runs past its stride lands in the next row) | 394-396 |
| clear | with `F_SKEW` or `F_OUTLINE`: the whole `dest_height * stride` bytes set to 0; with bold only: **not cleared** | 398-403 |
| bottom row blitted | row `H0 - 1`; with outline row `H0 + 1` (`size += d_next`) — so outline rows 0, 1 and `H0 + 2` stay blank | 394, 404-412 |

The glyph is then written by `normal_blit` (`vdi_tblit.S:243`, `:347`) with `tddad = ol`,
`tsdad = SOURCEX & 15`, `height = H0`, `width = bw`, `WRT_MODE = 0` (replace), one plane,
foreground 1, background 0, `STYLE` cut to `F_SKEW|F_THICKEN` (`:413-421`). So the buffer is a
1-bit-per-pixel image, leftmost pixel = most significant bit of a big-endian word. What
`normal_blit` does to a row, in observable terms:

- **Source cut:** only the first `W0` columns of the glyph's font row are used; with bold they are
  smeared right: `row | row>>1 | ... | row>>weight` (the `thknop` loop,
  `vdi_tblit.S:1064-1112`, `thknopw:1127-1149`; the cut at the glyph width is `thk_msk`,
  `:377-384`, `:1066-1067`). Bold ink therefore reaches `weight` columns past `W0`.
- **Skew:** row `k` (0 = bottom row) lands `lean(k)` pixels further right than row 0 (inferred
  from the shifting masks; the model is checked by the measured cases, not derived line by line).
  `lean` steps are driven by `skew_msk`, initialised to the font's `skew` word
  (`vdi_tblit.S:510`) and rotated left once per row; the loop picked by the buffer width decides
  **which carry** counts (R5, below).
- **Outline offset:** columns start at `tddad = 1` (`:380`, `:383`).

**R5 — the two skew loops step on opposite carries.** Under `F_SKEW` a source of at most 16
columns of `bw` (`width(a6)`, `:521-522`) runs the single/double-word loops (a single-word
destination is switched to the double loop, `:514-519`); wider runs the multi-word loops
(`mlt_left`/`mlt_rite`, `:520-531`). The first set steps through `skewop`: `rol.w skew_msk`,
**carry set -> shift** (`vdi_tblit.S:1278-1280`), and does so for every row including the bottom
one (the first row enters through `jmp (a5)`, `:560-567`, `:606-632`). The multi-word loops
step through `skewopw` (`:678-679`, `:778-779`, `:1334-1336`): `rol.w skew_msk`, **carry clear ->
shift** (`jcc do_shift`), and the first (bottom) row enters through the `blttype` jump to
`mlt_left`/`mlt_rite` **without** a step (`:556-557`, `:542-543`). So for `bw > 16` row `k >= 1`
gains a pixel when the bit leaving the mask is 0, row 0 never moves. After the last row `skew_msk`
holds the mask rotated once per stepped row; `screen_blit16` starts from it (`:981`). For
`bw <= 16`: `lean(k)` counts the set bits shifted out over rows `0..k`; for `bw > 16`: the clear
bits over rows `1..k`. (Inferred from `:1278-1280` against `:1334-1336`; measured: 90 cases of
the V41 matrix depend on it.)

**R2 — mono bold keeps its spill.** `pre_blit` widens by `weight` for every font
(`:371-375`); the non-buffered path widens only `!MONO` (`:1316-1318`, `:1390-1395`) and the pen
moves only for `!MONO` (`:1414-1417`). With the effect path (always, in a 16-bit mode) a MONO
bold glyph's spill columns are written, but the next cell starts `W0` further right; in replace
mode the next cell's background erases them, in transparent mode they stay (136 cases).

**`outline()`** (`:266-345`), called in place on the buffer, `vars->DELY = H0 + 2` rows, starting
at buffer row 1 (`currline = sform + stride`, `nextline` the row below). Result per pixel =
set **iff the pixel is clear in the pre-outline buffer and at least one of its 8 neighbours is
set**: `result & ~orig` (`:328-330`), the neighbours taken across word borders through the
18-bit windows (`:293-326`). The row above is the original of the row before: kept in
buffer **row 0** as scratch (`scratch = sform`, `:290`, `:331-332`), which is overwritten with
the original rows (row 0 is outside the output). Afterwards `sform += stride`, i.e. the output is
rows `1 .. H0 + 2` (`:427-431`). **R3 — last row:** `nextline` is not advanced once `i <= 2`
(`:342-343`), so for the last row (`i == 1`) the "row below" is the row itself, and the carry bit
between words (`tmp = *nextline++`, `:334-336`) is the **already written result** word, not the
original: pixel column `16*j` of that row also sees pixel `16*j - 1` of its own result as
bottom-left neighbour (6 cases: Y006, Y009, Y147, Y149, Y152, Y155). A NewTOS implementation
that takes "nothing below" for the last row differs there.

`pre_blit` ends with `SOURCEX = SOURCEY = 0` and `STYLE &= ~(F_SKEW|F_THICKEN)` (`:433-435`),
`s_next = +stride` (`:425`). Hence the later stages see only the buffer.

### `rotate` (`:442-554`), after `pre_blit`

`CHUP == 1800`: every row bit-reversed, row order reversed, new stride
`((DELX + tsdad - 1) >> 4) + 1` words (`:462-485`), `SOURCEX = -(SOURCEX + DELX) & 15` (`:483`).
`CHUP == 900/2700`: bit-by-bit transposition into the other scratch buffer, `d_next =
((DELY >> 4) << 1) + 2` bytes; 900: source column `i` -> destination row `DELX - 1 - i`, source
rows top to bottom -> destination bits left to right; 2700: source column `i` -> destination
row `i`, source rows bottom to top -> destination bits left to right (`:491-539`). `DELX`/`DELY`
swap (`:541-544`). The buffer toggles (`buffa = SCRPT2 - buffa`, `:451`) - see Scratch buffers.
**R8:** `rotate` does not touch `skew_msk` or `LOFF + ROFF`; the window slide below still runs on
the rotated rows (`:980`, `:1068`), 11 cases (ZC series).

### `do_clip` (`:176-231`) and `check_clip` (`:128-166`)

With `clip` on: `do_clip` cuts the cell **as a rectangle** `[DESTX, DESTX + DELX) x
[DESTY, DESTY + DELY)` against `XMINCL..XMAXCL`, `YMINCL..YMAXCL` (`:189-228`): a cut on the
left or top moves `DESTX`/`DESTY` to the clip edge and adds the cut to `SOURCEX`/`SOURCEY`
(`:191-196`, `:213-218`); a cut on the right or bottom only shortens `DELX`/`DELY`
(`:204-206`, `:226-228`); wholly outside returns `-1` (`:192-193`, `:202-203`, `:214-215`,
`:224-225`). It does this on the **buffer-sized** cell, and knows nothing of the slide that
`screen_blit16` adds afterwards. **R9:** the result is that a skewed cell whose bottom row is
cut on the right still has its higher rows drawn further right than the clip (the window moves
`+1` per step beyond the shortened `DELX`), and one cut on the left starts every window at the
clip edge plus its slide, so the `s` columns of row `s` that an unclipped window would still show
inside the clip are not written (this last half inferred from `:189-196` with `:1068-1078`;
measured: 11 cases: ZD002, ZD003,
ZD006, ZD007, ZD010, ZD011, ZD014, ZD015, ZD026, ZD030, ZD031). With `clip` off `do_clip` and
`check_clip` return 0 (`:132-133`, `:183-184`).

### `screen_blit16` (`:967-1179`), the sliding window

`screen_blit` (`:1191-1232`) sets `forecol = TEXTFG`, `height = DELY`, `width = DELX` (after
`do_clip`), `tsdad = SOURCEX & 15`, and moves `sform` to the bottom row of the window:
`(SOURCEY + DELY - 1) * s_next + ((SOURCEX >> 3) & ~1)` bytes, `s_next = -s_next`
(`:1195-1208`). `screen_blit16` draws `height` rows from the bottom to the top, each `width`
pixels, foreground `palette[forecol]`, background `palette[0]` (`:1042-1044`); the writing mode
decides per pixel: replace writes `fg` for a set bit and `bg` for a clear one, transparent
writes `fg` for a set bit only, XOR inverts the destination (`~*q`) for a set bit, erase writes
`fg` for a **clear** bit (`:1051-1177`; `vars->WRT_MODE` is `WRT_MODE` again, `:424`). Destination
of the bottom row: `v_bas_ad + DESTX*2 + (UWORD)(DESTY + DELY - 1) * v_lin_wr`, one `v_lin_wr`
less per row up (`:1033-1037`).

**R1 — the window slides.** With `skew != 0` (`skew = LOFF + ROFF`, `:980`) every row, **after**
it is drawn and only while `h <= skew_start`, does (`:1068-1078`):

1. `skew_mask = rol(skew_mask, 1)`; `skew_mask` starts as the `skew_msk` that `pre_blit` left
   behind (`:981`);
2. if bit 15 of the **new** `skew_mask` is set: `src_mask = ror(src_mask, 1)` (the source window
   starts one pixel further right) and `dst += 1 pixel` (the destination window too).

`h` counts rows left, starting at `height` for the bottom row; `skew_start = height`, except for
skew **and** outline (R7). Net effect (inferred from the loop, source and destination move
together): buffer column `b` lands at screen `DESTX + b` in every row, but the written rectangle
of each row starts `s` pixels right of the one below (a parallelogram), so in replace mode the
cell background of the next glyph no longer erases the overhang of this one (measured: 213
cases; TXQ, TXIs).

**R6 — the source pointer moves one byte at a mask wrap.** Each time `src_mask` comes back to
`0x8000` (after 16 right-rotations from any start), `src`, a `UBYTE *`, is advanced by `1`
(`:1074-1075`), not by one word. The next `p = (UWORD *)src` reads a big-endian word from an
**odd byte address**, so the window is 8 pixels off the aligned one from then on (measured: 47
cases, the scratch candidate of the V41 run reproduces them with "bit address = 8 * byte address
+ position of `src_mask`" over the flat byte buffer). Only a glyph with 16 or more slide steps
reaches it (inferred).

**R7 — skew and outline** (`:1006-1022`), `skew != 0 && (vars->STYLE & F_OUTLINE)`:
(a) a non-zero `SOURCEX` (set by `do_clip`'s left cut) is forced to 0 and `tsdad` to 0
(`:1008-1013`); (b) if the global `DESTX` (not `vars->DESTX`: the glyph's nominal position, before
a `CHUP == 1800` shift and before `do_clip`) is negative, `vars->DESTX = DESTX`
(`:1015-1019`); (c) if `vars->height > 8`, `skew_start = height - OUTLINE_THICKNESS`, so the
bottom row does **not** step the window (`:1020-1021`). 88 cases.

**R4** is the stride rule above; it matters when the lean produced by the mask exceeds
`LOFF + ROFF` (loaded fonts, 35 cases): the extra pixels of a row land in the next row's first
words of the flat buffer.

### F_LIGHT in a 16-bit mode (V39)

`F_LIGHT` never reaches a 16-bit glyph cell. `pre_blit` hands `normal_blit` `STYLE & (F_SKEW|F_THICKEN)`
only (`:419`); `screen_blit16` reads neither `STYLE` nor `lite_msk` (`:967-1179`); a style of
`F_LIGHT` alone does not take `pre_blit` (rule 2 above) and `ok_for_direct_blit` refuses any
`vwk->style` (`vdi_text.c:227-236`). The lighten mask is applied only in `normal_blit` when
`STYLE` has the light bit (`vdi_tblit.S:472-485`, `:1246-1261`), which a 16-bit mode never
calls with it. So in a 16-bit mode a light glyph is drawn exactly as a plain one (cell and
all other effects unchanged). **Not light:** the underline, which uses `LN_MASK = lighten`
(`vdi_text.c:513-516`, section Underline) - unchanged and already equal (V30). NewTOS has no
light step on either path (`tos-api/src/vdi/text.rs:541@make_glyph`,
`tos-api/src/vdi/text/effect.rs:753@glyph`; V39: TUE, TUEw, TVF, TVG, TVH, TVI, TWA).

### Scratch buffers (owner D1)

`SCRTCHP` = `vwk->scrtchp`, `SCRPT2` = `vwk->scrpt2` (`vdi_text.c:324-325`). Defaults:
`vdishare.deftxbuf`, sized for the built-in fonts only (`SCRATCHBUF_SIZE = 2*212`,
`include/vdiext.h:40`; offset `SCRATCHBUF_OFFSET`, `vdi_text.c:95-121`, `:577-578`);
`vst_load_fonts` replaces them with the caller's pointer (`CONTRL[7..8]`) and byte offset
(`CONTRL[9]`) (`vdi_text.c:1314-1315`), `vst_unload_fonts` restores them (`:1359-1360`). Per glyph
`buffa` starts at 0 and each stage that needs a buffer takes the other one: `buffa = SCRPT2 -
buffa` (`:395`, `:451`, `:681`). With `scale`: scale -> `SCRTCHP + SCRPT2`, `pre_blit` ->
`SCRTCHP + 0`, `rotate` -> `SCRTCHP + SCRPT2`. Without it: `pre_blit` -> `+SCRPT2`, `rotate` ->
`+0`. No size is checked. Where the cell of `pre_blit` is longer than `SCRPT2` bytes, the buffers
overlap and `pre_blit` overwrites source rows of `scale`'s output that it has not read yet (Y145,
Y149: 12 source rows; V41 RUNINFO, "Y145/Y149").

### Decisions (owner 2026-11-08, TASK/V41.md)

- **D1 reproduce:** NewTOS uses the caller's scratch memory like EmuTOS, with the overlap
  (Y145/Y149 oracle-equal). This withdraws, for this buffer, the extra point "caller's scratch
  buffer unused" of V33 ("leave everything").
- **D2 clip cleanly:** italic stays inside the clip rectangle. Reading (inferred, from the
  cases measured): draw what EmuTOS draws - `do_clip`'s rectangle first, then the slide - and
  drop every pixel outside the clip rectangle. Per-pixel clipping of the unclipped parallelogram
  instead is **not** equal inside the clip on the left cut (R9). The four cases that EmuTOS draws
  past the right edge (ZD010: 64 px, ZD011: 13, ZD014: 72, ZD015: 16, bbox x 61..68 against a clip
  edge 60; `measurements/measurement-2026-11-06-v41/analysis/clip-overrun.txt`) become `docs/DEVIATIONS.md` rows and a `docs/COMPATIBILITY.md` entry.
  With R7(b) the left side can also write at `x < 0`; those pixels are dropped too (not measured).
- **D3 tolerance:** plain glyphs may cost +1..+2 icount ticks in QEMU; the Pi decides with Fbench.
- **D4 include V39:** the F_LIGHT rule above is part of this fix and its acceptance.

### Verification criteria (from TASK/V41.md, V39)

TXIs, TXQ, TXQ3, TVU, TVUw, the TY series, the 904-case matrix (ZA-ZG) equal to the oracle
except K5D, T14E, T14K, TPA-TPD, TVK, TVO, TVP, TVZ, ZG002/3/8/9, ZG012/13 (other tickets) and
the four D2 cases; TUE, TUEw, TVF, TVG, TVH, TVI, TWA equal (V39); `vdi-all` unchanged.

## Dependencies

### Requires
- An open workstation with a valid `cur_font` (set at open to the system
  font; changed by `vst_font`/`vst_height`/`vst_point`).
- The text attribute state (`style`, `chup`, `h_align`/`v_align`,
  `text_color`, the scaling state) — see
  [`../attributes/_text.md`](../attributes/_text.md).
- `wrt_mode` and the clip rectangle.

### Used by
- `gdp_justified` (GDP sub-op 10) calls `output_text` with the same path
  plus per-char/word deltas — see [`_gdp.md`](_gdp.md#justified-text-sub-op-10).

## Related data structures

- [`../../structures/vwk.md`](../../structures/vwk.md) — `cur_font`,
  `style`, `chup`, `h_align`/`v_align`, `text_color`, scaling fields.
- [`../_state.md`](../_state.md) — text attribute defaults and ranges.
- The `Fonthead` metrics (`top`/`half`/`ascent`/`bottom`/`descent`,
  `off_table`, `dat_table`, `form_width`) drive alignment and glyph
  placement — struct spec lives with the font subsystem.

## Cross-references

### Atari Compendium / Profibuch
- Not present in `references/` (no PDFs). Cross-check of the "count via
  `CONTRL[3]`, one code per WORD" ABI and the six vertical-alignment
  reference points is **deferred**.

## Configuration / version notes

- `CONF_WITH_VDI_TEXT_SPEEDUP` (default 1) adds a direct-blit fast path
  that only triggers for unrotated, unstyled, left-aligned text
  (`vdi_text.c:227-286`) — a raster optimisation with no observable effect
  on the drawn output, except for the run of 4096 characters described under
  [Clipping off](#clipping-off).
- Rotation is limited to right angles on the screen driver (`chup` ∈
  {0,900,1800,2700}; 3600 folds to 0), matching `vst_rotation`.

## NewTOS implementation notes

- Fonts: the three built-in system fonts and the chain of `vst_load_fonts`
  (`tos-api/src/vdi/font.rs`); scaling is EmuTOS' DDA (`scale`, `char_resize`),
  any size the ring offers.
- Char codes arrive **one per `INTIN` WORD**; the binding does not pack
  bytes. Length is `CONTRL[3]`, not a NUL.
- Glyph blit honours `wrt_mode` and clips to `vwk->{xmn..ymx}_clip`;
  target framebuffer = `vwk->device` (ADR-011). Effects (`style`) and
  rotation (`chup`) are read here, set by
  [`vst_effects`](../attributes/_text.md) / `vst_rotation`.
- A plain glyph (no effect, or thicken with a weight of 0) is its own cell, scaled and
  rotated in row stores (`tos-api/src/vdi/text.rs:637@assemble_and_blit`).
- A glyph with thicken, skew or outline takes the effect path
  (`tos-api/src/vdi/text/effect.rs:753@glyph`, section "Text effects in a 16-bit mode"): the
  stages run in EmuTOS' order on a byte image of the scratch memory, with the caller's buffer
  of `vst_load_fonts` when there is one (D1: `CONTRL[7..]` at the caller's pointer width, the
  offset `CONTRL[11]` LP64 / `CONTRL[9]` ILP32, `tos-api/src/vdi/attributes.rs:420@vst_load_fonts`),
  otherwise two halves of 68 KiB that never overlap, taken from the heap at the first glyph
  that needs them. A glyph without outline and rotation on the workstation's own buffer, whose
  cell needs no cut, takes a shortcut with the same pixels
  (`tos-api/src/vdi/text/effect.rs:649@fast`). The rows are blitted with their slide through
  `draw_glyph_rows` (`tos-api/src/vdi/backend.rs:335@draw_glyph_rows`,
  `kernel/src/vdi_backend.rs:772@draw_glyph_rows`), every pixel inside the clip rectangle (D2).

## Open points

- **Planar path not specified (out of scope):** `v_planes <= 8` draws skew, bold and light through `normal_blit` straight onto the screen (`text_blt` gate `:1373-1378`, `screen_blit` `:1225-1231`); only the 16-bit path is written down. The TT oracle runs that path. Needs its own pass if a planar mode is ever offered.
- **Skew model is inferred, not derived:** "row `k` is `lean(k)` pixels right" for both skew loops follows from the mask shifts of `skewop`/`skewopw` (`vdi/vdi_tblit.S:1278-1327`, `:1334-1393`), but the fringe-mask bookkeeping (`nxt_word`, `wnxt_wrd`, `inc_rite`, the `thknopwf` count refresh `:1186-1214`) was not traced line by line; the measured scratch candidate (V41 RUNINFO, 42 of 904 cases differ, all attributed elsewhere) is the evidence. A bold+skew glyph wider than 16 columns, `weight > 1`, loaded fonts: verify through the TY/ZE cases. The implementation of TASK/V41 is equal to the oracle in every TY and ZA-ZG case of the VDPROBE run (986 cases; differing only K5D, TVZ, TPH and the four D2 cases; receipt `TASK/V41-STATUS-UNFINISHED.MD`).
- **D2 reading is inferred:** "draw what EmuTOS draws (do_clip rectangle, then the slide), drop pixels outside the clip rectangle". The owner text only says "stays in the clip rectangle". Left/top/bottom overruns and the R7(b) `x < 0` write were not measured (clip-overrun.txt covers the right side only).
- **D1 mapping to NewTOS memory (settled by the lead, TASK/V41 "Spec gate"):** the scratch pointer is read with `contrl_ptr` at the caller's pointer width, the offset follows it; the stages fetch the bytes they read from that memory and write back every byte of the glyph's span. Plain (no-effect) glyphs that `scale` or `rotate` do not write the caller's buffer, which EmuTOS' `scale`/`rotate` do (`:681`, `:451`): only the effect path follows D1.
- **Default scratch size:** the built-in fonts fit `SCRATCHBUF_SIZE` by a compile-time check (`vdi_text.c:120-121`); a NewTOS effect cell for a larger font without a caller buffer has no EmuTOS counterpart (it would overrun `deftxbuf`). Behaviour there is undefined in the source; NewTOS uses two halves that do not overlap.
- **Negative or absurd metrics:** `DELX`, `weight`, `LOFF + ROFF` negative or larger than the buffer (V33 `v33_absurd_metrics_do_not_panic`): the source does no bounds check anywhere in this path. NewTOS's own bound: a cell wider or taller than 1024 pixels, a negative width or no rows is not drawn; a stage byte outside the 136 KiB window is neither read (0) nor written.
- **Scaled (DDA) glyphs with effects:** the order is cited (`scale` first), proportional fonts scaled or rotated with effects and DDA scale-down with effects were not measured (V41 RUNINFO, "NOT MEASURED").
