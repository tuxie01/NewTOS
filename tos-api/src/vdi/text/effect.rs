//! Text effects in a 16-bit mode: EmuTOS `text_blt` for a glyph with thicken,
//! skew or outline (`vdi/vdi_textblit.c:1281-1432`). Spec:
//! `docs/api/vdi/output/_text.md` "Text effects in a 16-bit mode" (TASK/V41, V39).
//!
//! EmuTOS builds such a glyph in its scratch buffer and blits it from there:
//! `scale` (a scaled workstation), `pre_blit` (thicken and skew by `normal_blit`
//! into a one-plane cell, then `outline`), `rotate` (a right-angle `chup`),
//! `do_clip` on the cell as a rectangle, and `screen_blit16`, whose source and
//! destination window slide right as it goes up a skewed glyph. What the screen
//! shows depends on that buffer's layout — the row stride from `LOFF + ROFF`
//! (R4), a window that runs on into the next row or reads from an odd byte (R6),
//! the last outline row that reads its own result (R3) — so this path keeps the
//! layout: [`Flat`] is the scratch memory, byte for byte as the m68k addresses
//! it. The stages run in EmuTOS' order on it.
//!
//! **Scratch buffer (decision D1).** With a buffer from `vst_load_fonts`
//! ([`Vwk::scratch`](crate::vdi::vwk::Vwk::scratch)) the stages use the caller's
//! memory: the bytes a stage reads are fetched from it first and every byte of
//! the glyph's span is written back, so the buffer holds what EmuTOS leaves in
//! it, overlap of the two buffers included (`SCRPT2` smaller than a cell: Y145,
//! Y149). Without one the workstation's own buffer is two halves that never
//! overlap (EmuTOS' `deftxbuf` holds only the built-in fonts' cells and has no
//! defined result for larger ones).
//!
//! **Bounds.** EmuTOS bounds nothing here. A cell — the glyph with its weight,
//! skew and outline — wider or taller than [`EFFECT_MAX`] pixels, or with a
//! negative width, a glyph of no rows or of more than `MAX_ROWS`, is not drawn
//! (only fonts with absurd metrics reach it); a stage byte outside [`Flat`]'s
//! window is neither read (0) nor written.
//!
//! **Clipping (decision D2).** EmuTOS cuts the cell with `do_clip` and then
//! slides the window past the cut. NewTOS draws what EmuTOS draws and drops every
//! pixel outside the clip rectangle: skewed text stays inside it.

use alloc::boxed::Box;
use alloc::vec::Vec;

use super::super::backend::{ClipRect, WriteMode};
use super::super::font::{self, FontOwner, LoadedRef};
use super::super::vwk::TextScratch;
use super::super::Vdipb;
use super::{
    glyph_advance, raw_glyph, resize, row_test, scale_glyph, wholly_clipped, Advance, GlyphStore, Row, SrcSize, TextCall,
    MAX_ROWS, OUTLINE_THICKNESS, T_OUTLINE, T_SKEW, T_THICKEN, WIDE_BYTES,
};

/// The widest and the tallest effect cell that is drawn, in pixels (module
/// comment, "Bounds"): a 512-pixel glyph with its weight, skew and outline fits.
const EFFECT_MAX: i32 = 1024;
/// Words of one effect row: [`EFFECT_MAX`] pixels and one word more.
const FX_WORDS: usize = EFFECT_MAX as usize / 64 + 1;
/// One row of the effect cell, the leftmost pixel at bit 63 of word 0.
type FxRow = [u64; FX_WORDS];

/// One half of the workstation's own scratch buffer: holds the largest stage of
/// a cell within the bounds (a `pre_blit` cell of 1025 × 515 pixels at 130 bytes
/// a row; a 90° turn of 1024 rows at 66 bytes).
const HALF: usize = 69_632;
/// Bytes of the scratch window. A caller's buffer lies at offsets from
/// `min(0, SCRPT2)` on, and every stage within the bounds ends inside the window
/// for any `SCRPT2` a `WORD` can hold.
const SCRATCH_BYTES: usize = 2 * HALF;

/// The effect path's working store: the scratch window and the slide of each row.
/// The window comes from the heap with the first glyph that needs the stages
/// ([`window`]): 136 KiB more in the kernel image would overrun its fixed budget
/// (`STRAM_OS_RESERVE`, `kernel/src/bios/machine/layout.rs`).
pub(super) struct EffectStore {
    flat: Option<Box<[u8; SCRATCH_BYTES]>>,
    shifts: [i16; EFFECT_MAX as usize],
}

impl EffectStore {
    pub(super) const ZERO: Self = Self { flat: None, shifts: [0; EFFECT_MAX as usize] };

    /// Make this store a copy of `other`: a test runs one glyph twice from the same
    /// scratch, whose stale bytes a stage may read (past its cell, as EmuTOS does).
    #[cfg(test)]
    pub(super) fn copy_from(&mut self, other: &Self) {
        match &other.flat {
            Some(o) => self.flat.get_or_insert_with(|| window().expect("host heap")).copy_from_slice(&o[..]),
            None => self.flat = None,
        }
        self.shifts = other.shifts;
    }
}

/// A zeroed scratch window from the heap, built in place (never on the stack);
/// `None` when the heap cannot hold it.
fn window() -> Option<Box<[u8; SCRATCH_BYTES]>> {
    let mut v = Vec::new();
    v.try_reserve_exact(SCRATCH_BYTES).ok()?;
    v.resize(SCRATCH_BYTES, 0u8);
    v.into_boxed_slice().try_into().ok()
}

/// Whether the glyphs of `call` take the effect path: thicken with a non-zero
/// `WEIGHT` (a weight of 0 cancels it, `:1311-1316`), skew or outline
/// (`:1368-1372`). `F_LIGHT` and `F_UNDER` alone do not, and light never reaches
/// a 16-bit cell (`_text.md` "F_LIGHT in a 16-bit mode", V39).
pub(super) fn takes_effect_path(call: &TextCall) -> bool {
    let style = call.vwk.style;
    style & (T_SKEW | T_OUTLINE) != 0 || (style & T_THICKEN != 0 && call.f.thicken != 0)
}

// ---- the scratch memory --------------------------------------------------------

/// The caller's buffer behind [`Flat`]: which scratch offsets `[lo, hi)` are
/// loaded from it.
struct Mirror {
    addr: u64,
    owner: FontOwner,
    lo: i64,
    hi: i64,
    /// Cleared when the caller's memory cannot be read or written: the glyph goes on
    /// in the window alone.
    live: bool,
}

/// The scratch memory as the m68k addresses it: byte offsets from `SCRTCHP`,
/// words big-endian at any byte address.
struct Flat<'a> {
    b: &'a mut [u8; SCRATCH_BYTES],
    /// The scratch offset of `b[0]`.
    base: i64,
    /// `SCRPT2`, the offset of the second buffer.
    scrpt2: i64,
    caller: Option<Mirror>,
}

impl Flat<'_> {
    #[inline]
    fn index(&self, o: i64) -> Option<usize> {
        let i = o.wrapping_sub(self.base);
        (0..SCRATCH_BYTES as i64).contains(&i).then_some(i as usize)
    }

    #[inline]
    fn byte(&self, o: i64) -> u8 {
        self.index(o).map_or(0, |i| self.b[i])
    }

    #[inline]
    fn set_byte(&mut self, o: i64, v: u8) {
        if let Some(i) = self.index(o) {
            self.b[i] = v;
        }
    }

    /// `*(UWORD *)p`.
    #[inline]
    fn word(&self, o: i64) -> u16 {
        u16::from_be_bytes([self.byte(o), self.byte(o + 1)])
    }

    #[inline]
    fn set_word(&mut self, o: i64, v: u16) {
        let [a, b] = v.to_be_bytes();
        self.set_byte(o, a);
        self.set_byte(o + 1, b);
    }

    /// `*(ULONG *)p`.
    #[inline]
    fn long(&self, o: i64) -> u32 {
        (self.word(o) as u32) << 16 | self.word(o + 2) as u32
    }

    /// The 8 pixels from bit address `bit` (8 × byte offset + bit, bit 0 = the most
    /// significant of a byte).
    #[inline]
    fn bits8(&self, bit: i64) -> u8 {
        let (o, s) = (bit.div_euclid(8), bit.rem_euclid(8) as u32);
        let w = u16::from_be_bytes([self.byte(o), self.byte(o + 1)]);
        (w << s >> 8) as u8
    }

    /// `n` pixels from bit address `bit` into `out` (the rest of `out` clear).
    fn get_bits(&self, bit: i64, n: i64, out: &mut FxRow) {
        *out = [0; FX_WORDS];
        let n = n.clamp(0, (FX_WORDS * 64) as i64) as usize;
        for j in 0..n.div_ceil(8) {
            let v = self.bits8(bit + 8 * j as i64) as u64;
            out[j / 8] |= v << (56 - 8 * (j % 8));
        }
        mask_row(out, n);
    }

    /// Replace the `n` pixels from bit address `bit` by the leftmost `n` of `src`
    /// (`normal_blit` in replace mode: the other bits of a byte stay).
    fn put_bits(&mut self, bit: i64, src: &[u64], n: i64) {
        if n <= 0 {
            return;
        }
        let end = bit + n;
        for o in bit.div_euclid(8)..=(end - 1).div_euclid(8) {
            let at = o * 8;
            let lo = (bit.max(at) - at) as u32;
            let hi = (end.min(at + 8) - at) as u32;
            let m = ((0xFFu16 >> lo) & !(0xFFu16 >> hi)) as u8;
            let v = src_bits8(src, at - bit);
            let old = self.byte(o);
            self.set_byte(o, (old & !m) | (v & m));
        }
    }

    /// Zero `len` bytes from `o`.
    fn clear(&mut self, o: i64, len: i64) {
        let (lo, hi) = (o.max(self.base), (o + len.max(0)).min(self.base + SCRATCH_BYTES as i64));
        if lo < hi {
            let (a, b) = ((lo - self.base) as usize, (hi - self.base) as usize);
            self.b[a..b].fill(0);
        }
    }

    /// Before a stage touches the scratch offsets between `a` and `b`: load what of
    /// them is not loaded yet from the caller's buffer.
    fn ensure(&mut self, pb: &Vdipb, a: i64, b: i64) {
        let (wlo, whi) = (self.base, self.base + SCRATCH_BYTES as i64);
        let (a, b) = (a.min(b).max(wlo), a.max(b).min(whi));
        let Some(m) = self.caller.as_mut().filter(|m| m.live) else { return };
        if a >= b {
            return;
        }
        let (lo, hi) = if m.lo < m.hi { (m.lo.min(a), m.hi.max(b)) } else { (a, b) };
        let parts = if m.lo < m.hi { [(lo, m.lo), (m.hi, hi)] } else { [(lo, hi), (0, 0)] };
        for (p, q) in parts {
            if p >= q {
                continue;
            }
            let at = LoadedRef { addr: m.addr, owner: m.owner };
            let buf = &mut self.b[(p - self.base) as usize..(q - self.base) as usize];
            if !font::read_mem(pb, at, m.addr.wrapping_add_signed(p), buf) {
                m.live = false;
                return;
            }
        }
        (m.lo, m.hi) = (lo, hi);
    }

    /// After the glyph: write the loaded span back to the caller's buffer.
    fn flush(&mut self, pb: &Vdipb) {
        let Some(m) = self.caller.as_ref().filter(|m| m.live && m.lo < m.hi) else { return };
        let buf = &self.b[(m.lo - self.base) as usize..(m.hi - self.base) as usize];
        font::write_mem(pb, m.owner, m.addr.wrapping_add_signed(m.lo), buf);
    }
}

/// The 8 pixels of a row from pixel `off` on (0 outside the row).
#[inline]
fn src_bits8(src: &[u64], off: i64) -> u8 {
    let (w, s) = (off.div_euclid(64), off.rem_euclid(64) as u32);
    let word = |i: i64| if (0..src.len() as i64).contains(&i) { src[i as usize] } else { 0 };
    let x = if s == 0 { word(w) } else { (word(w) << s) | (word(w + 1) >> (64 - s)) };
    (x >> 56) as u8
}

/// Keep the leftmost `n` pixels of a row.
#[inline]
fn mask_row(r: &mut [u64], n: usize) {
    for (i, w) in r.iter_mut().enumerate() {
        let left = n.saturating_sub(i * 64);
        if left == 0 {
            *w = 0;
        } else if left < 64 {
            *w &= !0u64 << (64 - left);
        }
    }
}

/// A row moved `n` pixels right; what leaves the row is gone.
#[inline]
fn fx_shr(r: &FxRow, n: usize) -> FxRow {
    let (words, bits) = (n / 64, (n % 64) as u32);
    let mut out = [0; FX_WORDS];
    for i in words..FX_WORDS {
        out[i] = r[i - words] >> bits;
        if bits != 0 && i > words {
            out[i] |= r[i - words - 1] << (64 - bits);
        }
    }
    out
}

/// Thicken: `row | row>>1 | ... | row>>weight` (`normal_blit`'s `thknop` loop,
/// `vdi/vdi_tblit.S:1064-1112`), by doubling.
fn smear(r: &mut FxRow, weight: usize) {
    let mut len = 1;
    while len * 2 <= weight + 1 {
        let s = fx_shr(r, len);
        for (a, b) in r.iter_mut().zip(s.iter()) {
            *a |= *b;
        }
        len *= 2;
    }
    if weight + 1 > len {
        let s = fx_shr(r, weight + 1 - len);
        for (a, b) in r.iter_mut().zip(s.iter()) {
            *a |= *b;
        }
    }
}

/// [`smear`] on one word.
#[inline]
fn smear64(mut b: u64, weight: u32) -> u64 {
    if weight == 1 {
        return b | b >> 1; // the system fonts' weight
    }
    let mut len = 1;
    while len * 2 <= weight + 1 {
        b |= b >> len;
        len *= 2;
    }
    if weight + 1 > len {
        b |= b >> (weight + 1 - len);
    }
    b
}

/// `scaledown`'s output pixels for one source row (`:628-666`): a clear source
/// pixel always moves on, a set one only on a DDA carry, the accumulator steps
/// only on set pixels.
fn down_bits<const N: usize>(row: &Row<N>, w: i16, dda_inc: u16, seed: u16) -> i64 {
    let (mut n, mut acc) = (0i64, seed);
    for s in 0..w.max(0) as usize {
        if row_test(row, s) {
            acc = acc.wrapping_add(dda_inc);
            n += (acc < dda_inc) as i64;
        } else {
            n += 1;
        }
    }
    n
}

// ---- the stages ----------------------------------------------------------------

/// EmuTOS `outline()` (`:266-345`) on the cell at `sform`, `stride` bytes a row,
/// `dely` rows from row 1 on; row 0 is its scratch. Ported word by word: the last
/// row reads its own result as the row below (R3).
fn outline(fl: &mut Flat, sform: i64, stride: i64, dely: i32) {
    let form_width = stride / 2;
    let merge = |fl: &Flat, p: i64, n: u16| (fl.long(p) & 0xFFFF_FF00) | (n as u32 & 0xFF);
    let mut currline = sform + 2 * form_width;
    let mut nextline = currline + 2 * form_width;
    let mut i = dely;
    while i > 0 {
        let save_next = nextline;
        let (mut prev, mut curr): (u16, u16) = (0, 0);
        let mut bottom_left = fl.long(nextline) >> 1;
        let mut scratch = sform;
        for _ in 0..form_width {
            let current_left = merge(fl, currline, curr);
            let current_noshift = current_left.rotate_right(1);
            let current_right = current_noshift.rotate_right(1);
            let top = merge(fl, scratch, prev).rotate_right(1);
            let top_left = top ^ current_left; // neighbours 1,2,3
            let top_noshift = (top ^ current_noshift).rotate_left(1);
            let top_right = (top ^ current_right).rotate_left(2);
            let mut result = top_left | top_noshift | top_right;
            let bottom = bottom_left;
            bottom_left ^= current_left; // neighbours 4,5,6
            let bottom_noshift = (bottom ^ current_noshift).rotate_left(1);
            let bottom_right = (bottom ^ current_right).rotate_left(2);
            result |= bottom_left | bottom_noshift | bottom_right;
            let side_left = current_left ^ current_noshift; // neighbours 7,8
            let side_right = (current_right ^ current_noshift).rotate_left(2);
            result |= side_left | side_right;
            let result = (result >> 16) as u16;
            curr = fl.word(currline);
            fl.set_word(currline, (curr ^ result) & result);
            currline += 2;
            prev = fl.word(scratch);
            fl.set_word(scratch, curr);
            scratch += 2;
            let tmp = fl.word(nextline);
            nextline += 2;
            bottom_left = merge(fl, nextline, tmp).rotate_right(1);
        }
        nextline = save_next;
        currline = nextline;
        if i > 2 {
            nextline += 2 * form_width;
        }
        i -= 1;
    }
}

/// The cell as `rotate`, `do_clip` and `screen_blit16` see it (EmuTOS `LOCALVARS`).
struct Cell {
    /// Scratch offset of row 0.
    sform: i64,
    /// Bytes from one row to the next.
    s_next: i64,
    delx: i16,
    dely: i16,
    sourcex: i16,
    sourcey: i16,
    /// The scratch offset `buffa` the last stage wrote at.
    buffa: i64,
}

/// EmuTOS `rotate` (`:442-554`) at `chup` 900, 1800 or 2700, into the other buffer.
fn rotate(fl: &mut Flat, pb: &Vdipb, c: &mut Cell, chup: i16) {
    let tsdad = (c.sourcex & 15) as u32;
    let mut src = c.sform + (((c.sourcex >> 4) << 1) as i64);
    c.buffa = fl.scrpt2 - c.buffa;
    let mut dst = c.buffa;
    let (width, height) = (c.delx, c.dely);
    if chup == 1800 {
        let form_width = ((width as i32 + tsdad as i32 - 1) >> 4) + 1; // words
        let d_next = form_width as i64 * 2;
        let mut q = dst + d_next * height as i64;
        fl.ensure(pb, dst, q);
        for _ in 0..height.max(0) {
            let mut p = src;
            for _ in 0..form_width.max(0) {
                let v = fl.word(p).reverse_bits();
                p += 2;
                q -= 2;
                fl.set_word(q, v);
            }
            src += c.s_next;
        }
        c.s_next = d_next;
        c.sform = c.buffa;
        c.sourcex = c.sourcex.wrapping_add(width).wrapping_neg() & 15;
        c.sourcey = 0;
        return;
    }
    let mut d_next = ((c.dely >> 4) << 1).wrapping_add(2) as i64; // a `WORD`
    fl.ensure(pb, dst, dst + d_next * width as i64);
    let mut s_next = c.s_next;
    if chup == 900 {
        dst += (width as i64 - 1) * d_next;
        d_next = -d_next;
    } else {
        src += (c.sourcey as i64 + height as i64 - 1) * s_next;
        s_next = -s_next;
    }
    let mut srcbit: u16 = 0x8000 >> tsdad;
    let mut dstbit: u16 = 0x8000;
    let mut out: u16 = 0;
    let mut p = src;
    let mut q = dst;
    for _ in 0..width.max(0) {
        for _ in 0..height.max(0) {
            if fl.word(p) & srcbit != 0 {
                out |= dstbit;
            }
            dstbit >>= 1;
            if dstbit == 0 {
                dstbit = 0x8000;
                fl.set_word(q, out);
                q += 2;
                out = 0;
            }
            p += s_next;
        }
        dstbit = 0x8000;
        fl.set_word(q, out);
        out = 0;
        dst += d_next;
        q = dst;
        srcbit >>= 1;
        if srcbit == 0 {
            srcbit = 0x8000;
            src += 2;
        }
        p = src;
    }
    (c.delx, c.dely) = (height, width);
    c.s_next = d_next.abs();
    c.sform = c.buffa;
    c.sourcex = 0;
    c.sourcey = 0;
}

/// EmuTOS `do_clip` (`:176-231`) on the cell at `(destx, desty)`; false when it lies
/// wholly outside. `WORD` arithmetic.
fn do_clip(c: &mut Cell, destx: &mut i16, desty: &mut i16, clip: ClipRect) -> bool {
    if *destx < clip.xmn {
        let n = destx.wrapping_add(c.delx).wrapping_sub(clip.xmn);
        if n <= 0 {
            return false;
        }
        c.sourcex = c.sourcex.wrapping_add(c.delx.wrapping_sub(n));
        c.delx = n;
        *destx = clip.xmn;
    }
    if *destx > clip.xmx {
        return false;
    }
    let n = destx.wrapping_add(c.delx).wrapping_sub(clip.xmx).wrapping_sub(1);
    if n > 0 {
        c.delx = c.delx.wrapping_sub(n);
    }
    if *desty < clip.ymn {
        let n = desty.wrapping_add(c.dely).wrapping_sub(clip.ymn);
        if n <= 0 {
            return false;
        }
        c.sourcey = c.sourcey.wrapping_add(c.dely.wrapping_sub(n));
        c.dely = n;
        *desty = clip.ymn;
    }
    if *desty > clip.ymx {
        return false;
    }
    let n = desty.wrapping_add(c.dely).wrapping_sub(clip.ymx).wrapping_sub(1);
    if n > 0 {
        c.dely = c.dely.wrapping_sub(n);
    }
    true
}

/// What `screen_blit16` slides by: `LOFF + ROFF`, the `skew_msk` `pre_blit` left,
/// and the first row that steps.
#[derive(Clone, Copy)]
struct Slide {
    skew: i16,
    mask: u16,
    start: i32,
}

/// EmuTOS `screen_blit` + `screen_blit16` (`:1191-1232`, `:967-1179`): `height`
/// rows from the bottom up, each `width` pixels from bit address `bit` of the
/// scratch, the window sliding per [`Slide`] (R1, R6). Rows go to the backend in
/// runs that fit `bytes`, with clipping per decision D2.
#[allow(clippy::too_many_arguments)]
fn blit16(
    call: &TextCall,
    fl: &Flat,
    bytes: &mut [u8; MAX_ROWS * WIDE_BYTES],
    shifts: &mut [i16; EFFECT_MAX as usize],
    mut src: i64,
    s_next: i64,
    mut mpos: i64,
    width: i16,
    height: i16,
    destx: i16,
    desty: i16,
    slide: Slide,
) {
    if width <= 0 || height <= 0 {
        return;
    }
    let (w, h) = ((width as i32).min(EFFECT_MAX) as usize, (height as i32).min(EFFECT_MAX) as usize);
    let bpr = w.div_ceil(8);
    let tail = 0xFFu8 << ((8 - w % 8) % 8);
    let run = (bytes.len() / bpr).min(shifts.len());
    let vwk = call.vwk;
    let mode = WriteMode::from_wrt_mode(vwk.wrt_mode);
    let mut mask = slide.mask;
    let mut sl: i16 = 0;
    let mut done = 0usize; // rows from the bottom
    while done < h {
        let n = run.min(h - done);
        for j in 0..n {
            let t = n - 1 - j; // row within the run, from its top
            let at = src * 8 + mpos;
            for k in 0..bpr {
                bytes[t * bpr + k] = fl.bits8(at + 8 * k as i64);
            }
            bytes[t * bpr + bpr - 1] &= tail; // nothing past the cell's width
            shifts[t] = sl;
            let left = (height as i32) - (done + j) as i32; // EmuTOS `h`
            if slide.skew != 0 && left <= slide.start {
                mask = mask.rotate_left(1);
                if mask & 0x8000 != 0 {
                    mpos = (mpos + 1) & 15;
                    if mpos == 0 {
                        src += 1; // `src++`, a `UBYTE *`
                    }
                    sl = sl.wrapping_add(1);
                }
            }
            src += s_next;
        }
        let top = desty.wrapping_add(height).wrapping_sub((done + n) as i16);
        let glyph = &bytes[..n * bpr];
        if slide.skew != 0 {
            call.backend.draw_glyph_rows(destx, top, glyph, w as i16, n as i16, &shifts[..n], vwk.text_color, mode, call.clip);
        } else {
            call.backend.draw_glyph_sized(destx, top, glyph, w as i16, n as i16, vwk.text_color, mode, call.clip);
        }
        done += n;
    }
}

// ---- one glyph -----------------------------------------------------------------

impl<'a> Flat<'a> {
    /// The workstation's scratch: its own two halves, or the caller's buffer.
    fn of(b: &'a mut [u8; SCRATCH_BYTES], scratch: Option<TextScratch>) -> Self {
        match scratch {
            None => Flat { b, base: 0, scrpt2: HALF as i64, caller: None },
            Some(s) => {
                let off = s.offset as i64;
                let caller = Mirror { addr: s.addr, owner: s.owner, lo: 0, hi: 0, live: true };
                Flat { b, base: off.min(0), scrpt2: off, caller: Some(caller) }
            }
        }
    }
}

/// EmuTOS `scale`'s output in the scratch (`:672-741`): row `d` at `at + d * d_next`,
/// `(bits >> 4) + 1` words of it written, `bits` the pixels `scaleup`/`scaledown`
/// emitted for that row. `rows` holds them ([`scale_glyph`]); `raw` the source rows.
#[allow(clippy::too_many_arguments)]
fn put_scale_stage<const N: usize, const R: usize>(
    fl: &mut Flat,
    pb: &Vdipb,
    at: i64,
    d_next: i64,
    raw: &[Row<N>; R],
    raw_size: SrcSize,
    scaled: &[Row<N>; R],
    scaled_size: SrcSize,
    dda_inc: u16,
    up: bool,
    seed: u16,
) {
    let n = scaled_size.h.max(0) as usize;
    fl.ensure(pb, at, at + d_next * n as i64);
    let (mut vacc, mut d): (u16, usize) = (0x7fff, 0);
    for src in raw.iter().take((raw_size.h.max(0) as usize).min(R)) {
        vacc = vacc.wrapping_add(dda_inc);
        let carry = vacc < dda_inc;
        let times = if up { 1 + carry as usize } else { carry as usize };
        let bits = if up { (scaled_size.w as i64).max(0) } else { down_bits(src, raw_size.w, dda_inc, seed) };
        for _ in 0..times {
            if d < n {
                let words = (bits >> 4) + 1;
                fl.put_bits((at + d as i64 * d_next) * 8, &scaled[d], words * 16);
            }
            d += 1;
        }
    }
}

/// The common effect glyph without the scratch: no outline, no rotation, the
/// workstation's own buffer, nothing for `do_clip` to cut, a cell of at most 64
/// pixels whose lean stays in its buffer row (no R4) and whose window never wraps
/// a word (no R6). The same pixels as the stages; false, with nothing drawn, for
/// any other glyph.
#[allow(clippy::too_many_arguments)]
fn fast<const N: usize, const R: usize>(
    call: &TextCall,
    rows: &[Row<N>; R],
    w0: i16,
    h0: i16,
    weight: i16,
    skewing: bool,
    skew: i16,
    destx: i16,
    desty: i16,
    shifts: &mut [i16; EFFECT_MAX as usize],
    bytes: &mut [u8; MAX_ROWS * WIDE_BYTES],
) -> bool {
    let thicken = weight != 0;
    if w0 < 0 || h0 < 1 || h0 as usize > R || skew < 0 || weight < 0 {
        return false;
    }
    let bw = w0 as i32 + weight as i32;
    let delx = bw + skew as i32;
    if bw > 64 || delx > 64 || delx <= 0 {
        return false;
    }
    let h = h0 as usize;
    let vwk = call.vwk;
    if vwk.clip {
        let c = vwk.clip_rect();
        if (destx as i32) < c.xmn as i32
            || (desty as i32) < c.ymn as i32
            || destx as i32 + delx - 1 > c.xmx as i32
            || desty as i32 + h as i32 - 1 > c.ymx as i32
        {
            return false;
        }
    }
    // `pre_blit`'s row is `dest_width = bw + skew` pixels rounded up past a word.
    let fits = (((delx >> 4) + 1) * 16).min(64);
    let multi = bw > 16;
    let mut mask = call.f.skew;
    let turns = if multi { h as u32 - 1 } else { h as u32 };
    let mut win = mask.rotate_left(turns % 16);
    let wmask = if w0 >= 64 { !0u64 } else { !(!0u64 >> w0) };
    let wb = (delx as usize).div_ceil(8);
    let dmask = !(!0u64).checked_shr(delx as u32).unwrap_or(0);
    let bits = |r: usize| {
        let b: u64 = rows[r][0] & wmask;
        if thicken { smear64(b, weight as u32) } else { b }
    };
    let mode = WriteMode::from_wrt_mode(vwk.wrt_mode);
    if !skewing {
        // No lean and no slide (`skew` is 0): every row is `bw = delx <= fits` wide.
        // Top down, eight bytes a row: each row's spill is overwritten by the next,
        // the last one's lies past the cell (`(h - 1) * wb + 8 <= 511 * 8 + 8`,
        // inside `bytes`). A copy of `wb` bytes would be a `memcpy` call per row.
        for r in 0..h {
            bytes[r * wb..r * wb + 8].copy_from_slice(&(bits(r) & dmask).to_be_bytes());
        }
        call.backend.draw_glyph_sized(destx, desty, &bytes[..h * wb], delx as i16, h0, vwk.text_color, mode, call.clip);
        return true;
    }
    // Bottom up as the stages: row `r`'s `wb` bytes end at `GAP + (r + 1) * wb`, written
    // as eight whose first `8 - wb` spill into the rows above, which come later and
    // overwrite them; `GAP` takes row 0's spill (`GAP + h * wb <= 8 + 512 * 8`,
    // inside `bytes`). A copy of `wb` bytes would be a `memcpy` call per row.
    const GAP: usize = 8;
    let tail = 64 - 8 * wb as u32;
    let (mut lean, mut slide, mut used) = (0u32, 0u32, 0u32);
    for k in 0..h {
        let carry = mask & 0x8000 != 0;
        if !multi {
            mask = mask.rotate_left(1);
            lean += carry as u32;
        } else if k != 0 {
            mask = mask.rotate_left(1);
            lean += !carry as u32;
        }
        let r = h - 1 - k;
        // A lean or slide past the bounds below is refused after the loop.
        let v = (bits(r).checked_shr(lean).unwrap_or(0).checked_shl(slide).unwrap_or(0) & dmask) >> tail;
        let end = GAP + (r + 1) * wb;
        bytes[end - 8..end].copy_from_slice(&v.to_be_bytes());
        shifts[r] = slide as i16;
        used = slide;
        if skew != 0 {
            win = win.rotate_left(1);
            slide += (win >> 15) as u32;
        }
    }
    // Lean and slide only grow: the top row's bound every row. Nothing is drawn yet.
    if lean as i32 + bw > fits || used as i32 + delx > fits || used > 15 {
        return false;
    }
    let glyph = &bytes[GAP..GAP + h * wb];
    if skew != 0 {
        call.backend.draw_glyph_rows(destx, desty, glyph, delx as i16, h0, &shifts[..h], vwk.text_color, mode, call.clip);
    } else {
        call.backend.draw_glyph_sized(destx, desty, glyph, delx as i16, h0, vwk.text_color, mode, call.clip);
    }
    true
}

/// One glyph on the effect path — EmuTOS `text_blt` (`:1281-1432`) from
/// `check_clip` on. `place` gives the cell's top-left (`vars.DESTX`/`DESTY`, the
/// `chup` shift included) from the pen advance.
#[allow(clippy::too_many_arguments)]
pub(super) fn glyph<const N: usize, const R: usize>(
    st: &mut GlyphStore<N, R>,
    fx: &mut EffectStore,
    bytes: &mut [u8; MAX_ROWS * WIDE_BYTES],
    call: &TextCall,
    gcode: u16,
    xdda: &mut u16,
    place: impl FnOnce(i16) -> (i16, i16),
) -> Advance {
    let advance = glyph_advance(call, gcode, *xdda);
    let (destx, desty) = place(advance.pen);
    if wholly_clipped(call, advance.pen, destx, desty) {
        return advance; // `goto upda_dst`
    }
    let (pb, base, f, vwk) = (call.pb, call.base, call.f, call.vwk);
    let style = vwk.style;
    // `WEIGHT`, the smear; 0 cancels thicken (`:1311-1316`).
    let weight = if style & T_THICKEN != 0 { f.thicken } else { 0 };
    let skewing = style & T_SKEW != 0;
    // `LOFF + ROFF`: the cell's skew extent and `screen_blit16`'s slide switch.
    let skew = if skewing { f.left_offset.wrapping_add(f.right_offset) } else { 0 };
    let ol = style & T_OUTLINE != 0;
    let chup = vwk.chup;
    let rotating = matches!(chup, 900 | 1800 | 2700);
    let EffectStore { flat, shifts } = fx;

    // `scale` (`:1348-1351`).
    let raw = raw_glyph(pb, base, gcode, &mut st.raw);
    let seed = *xdda;
    let size = if vwk.scaled { scale_glyph(&st.raw, raw, vwk.dda_inc, vwk.t_sclsts, xdda, &mut st.scaled) } else { raw };
    let rows = if vwk.scaled { &st.scaled } else { &st.raw };
    // `vars.DELY`: `char_resize(0x7fff, DELY)` when scaled (`scale` sets `tmp_dely`).
    let h0 = if vwk.scaled { resize(0x7fff, raw.h as u16, vwk.dda_inc, vwk.t_sclsts) as i16 } else { raw.h };

    if !ol && !rotating && vwk.scratch.is_none() && size.h == h0 {
        let done = fast(call, rows, size.w, h0, weight, skewing, skew, destx, desty, shifts, bytes);
        if done {
            return advance;
        }
    }

    // The stages need the window; without the heap the glyph is not drawn, the pen
    // still moves.
    let flat = match flat {
        Some(b) => b,
        None => match window() {
            Some(b) => flat.insert(b),
            None => return advance,
        },
    };
    let mut fl = Flat::of(flat, vwk.scratch);
    let mut buffa: i64 = 0;
    let mut scaled_at = None;
    if vwk.scaled {
        buffa = fl.scrpt2 - buffa;
        // `d_next = ((width >> 3) << 1) + 2` of the unscaled width, a `WORD`.
        let d_next = (((raw.w >> 3) << 1).wrapping_add(2)) as i64;
        put_scale_stage(&mut fl, pb, buffa, d_next, &st.raw, raw, &st.scaled, size, vwk.dda_inc, vwk.t_sclsts, seed);
        scaled_at = Some((buffa, d_next));
    }

    // `pre_blit` (`:352-436`), `WORD` arithmetic.
    let olw = ol as i16;
    let thicken = weight != 0;
    let bw = if thicken { size.w.wrapping_add(weight) } else { size.w };
    let dest_width = bw.wrapping_add(3 * olw).wrapping_add(skew);
    let delx = dest_width.wrapping_sub(olw);
    let dely = h0.wrapping_add(2 * olw);
    if h0 < 1 || h0 as usize > MAX_ROWS || bw < 0 || bw as i32 > EFFECT_MAX || dest_width < 0 || delx as i32 > EFFECT_MAX {
        fl.flush(pb);
        return advance; // outside the bounds (module comment)
    }
    buffa = fl.scrpt2 - buffa;
    let at = buffa;
    let stride = (((dest_width >> 4) << 1) + 2) as i64; // bytes
    let dest_height = h0 as i64 + 3 * olw as i64;
    fl.ensure(pb, at, at + dest_height * stride + 4);
    if skewing || ol {
        fl.clear(at, dest_height * stride);
    }
    // The bottom row of the glyph: row `H0 - 1`, with outline `H0 + 1`.
    let bottom = at + stride * (h0 as i64 - 1) + if ol { 2 * stride } else { 0 };
    let tddad = olw as i64;
    let multi = (bw as u16) > 16; // `cmpi.w #0x10,width(a6)`, unsigned
    let w0 = (size.w.max(0) as usize).min(FX_WORDS * 64);
    let smear_by = if weight > 0 { weight as usize } else { 0 };
    let mut mask = f.skew;
    let mut lean = 0i64;
    let mut row: FxRow = [0; FX_WORDS];
    for k in 0..h0 as i64 {
        if skewing {
            // R5: the two skew loops step on opposite carries.
            let carry = mask & 0x8000 != 0;
            if !multi {
                mask = mask.rotate_left(1);
                lean += carry as i64;
            } else if k != 0 {
                mask = mask.rotate_left(1);
                lean += !carry as i64;
            }
        }
        let r = (h0 as i64 - 1 - k) as usize;
        match scaled_at {
            Some((s, d_next)) => fl.get_bits((s + r as i64 * d_next) * 8, w0 as i64, &mut row),
            None => {
                row = [0; FX_WORDS];
                if let Some(src) = rows.get(r) {
                    row[..N.min(FX_WORDS)].copy_from_slice(&src[..N.min(FX_WORDS)]);
                }
                mask_row(&mut row, w0);
            }
        }
        if smear_by > 0 {
            smear(&mut row, smear_by);
        }
        fl.put_bits((bottom - k * stride) * 8 + tddad + lean, &row, bw as i64);
    }
    let skew_msk = mask;
    let mut c = Cell { sform: at, s_next: stride, delx, dely, sourcex: 0, sourcey: 0, buffa };
    if ol {
        outline(&mut fl, at, stride, dely as i32);
        c.sform = at + stride;
    }

    // `rotate` (`:1385-1388`).
    if rotating {
        rotate(&mut fl, pb, &mut c, chup);
    }

    // `do_clip` (`:1397`).
    let (mut dx, mut dy) = (destx, desty);
    if vwk.clip && !do_clip(&mut c, &mut dx, &mut dy, vwk.clip_rect()) {
        fl.flush(pb);
        return advance;
    }

    // `screen_blit` (`:1191-1215`) and `screen_blit16` (`:967-1022`).
    let mut tsdad = (c.sourcex & 15) as i64;
    let src = c.sform + (c.sourcey as i64 + c.dely as i64 - 1) * c.s_next + (((c.sourcex >> 3) & !1) as i64);
    let mut start = c.dely as i32;
    if skew != 0 && ol {
        // R7: `SOURCEX` forced to 0 (the byte offset above stays), the nominal
        // `DESTX` when it is negative, and no step on the bottom row of a glyph
        // over 8 rows.
        if c.sourcex != 0 {
            tsdad = 0;
        }
        let nominal = if chup == 1800 { destx.wrapping_add(advance.pen).wrapping_add(skew) } else { destx };
        if nominal < 0 {
            dx = nominal;
        }
        if c.dely > 8 {
            start -= OUTLINE_THICKNESS as i32;
        }
    }
    let slide = Slide { skew, mask: skew_msk, start };
    blit16(call, &fl, bytes, shifts, src, -c.s_next, tsdad, c.delx, c.dely, dx, dy, slide);
    fl.flush(pb);
    advance
}
