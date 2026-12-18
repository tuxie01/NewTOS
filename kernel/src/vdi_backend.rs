//! Software VDI rasterizer backend (Phase 12).
//!
//! Implements [`tos_api::vdi::backend::RasterBackend`] over the board's
//! linear [`Framebuffer`]. Scalar CPU code, except fills, 1-bit expansions and
//! the screen copy: NEON, [`crate::raster_kernel`] (TASK/V49),
//! [`crate::raster_expand`] (TASK/V50), [`crate::raster_copy`] (V51), ADR-036. The swappable
//! boundary the VDI layer draws through — NEON / DMA / VideoCore-V3D work
//! replaces parts of this impl without the VDI layer changing (`RasterBackend` docs).
//!
//! Colours arrive as PEL (palette index); we resolve each at the write
//! point through the **active** per-workstation pseudo-palette
//! ([`ACTIVE_PALETTE`], EmuTOS `CUR_WORK->ext->palette`, `vdi_line.c:459`),
//! which the VDI dispatcher points at the drawing workstation before every
//! colour-sensitive op. The pseudo-palette holds one RGB555-in-565 word per
//! pen (Falcon truecolor, `vdi_col.c:601-614`); the backend expands each gun
//! 5→8 bits into the 32-bpp XRGB8888 framebuffer (`c8 = (c5<<3)|(c5>>2)`)
//! and keeps the word's `OVERLAY_BIT` in the X byte, so the whole 16-bit
//! screen word round-trips through the store ([`word_to_device`] /
//! [`device_to_word`]).
//! VDI convention: index 0 = white (background), 1 = black (foreground).
//! Pens 0..15 default to EmuTOS `videl_palette1`, pens 16..255 to
//! `videl_palette2`. The advertised colour count (`DEV_TAB[13]`) is 256,
//! matching a Falcon truecolor workstation, while the framebuffer stays
//! 32-bpp XRGB8888 (an internal detail per `docs/COMPATIBILITY.md`).

use core::sync::atomic::{AtomicBool, AtomicU16, AtomicU32, Ordering};

use tos_api::vdi::backend::{ClipRect, MonoSrc, PatternFill, Pel, RasterBackend, Rect, WriteMode};
use tos_api::vdi::line::LineTarget;

use crate::{hal::framebuffer::{rgb, Framebuffer}, raster_copy, raster_expand, raster_kernel};

/// Number of palette entries the VDI advertises as `DEV_TAB[13]`. The
/// Falcon truecolor profile reports 256 (`vdi_control.c:206`,
/// `numcolors = (v_planes<8) ? (1<<v_planes) : 256`), decoupled from the
/// bit-plane count [`PLANES`].
const NUM_COLORS: u16 = 256;

/// Bit-plane count the VDI advertises as `INQ_TAB[4] = v_planes`
/// (`vdi_control.c:210`). Under Falcon truecolor this is **16**
/// (`bios/videl.c:320-341`, `get_videl_bpp` SPS_HICOLOR → 16), *not*
/// `log2(NUM_COLORS)` — the two only coincide in the palette modes
/// (`vdi/vdi_defs.h:22`, `TRUECOLOR_MODE (v_planes > 8)`). V62: 16, or 32 by [`set_planes`].
static PLANES: AtomicU16 = AtomicU16::new(crate::bootargs::VDI_PLANES_DEFAULT);

/// EmuTOS' `videl_palette1` (`vdi/vdi_col.c:130-136`): the Falcon default
/// palette for pens 0..15, as VDI `(r, g, b)` triples in the 0..=1000
/// range. This is the device-global default a truecolor workstation seeds
/// its low pens from (`init_colors`, `vdi_col.c:718`
/// `memcpy(REQ_COL, videl_palette1, …)`). Index 0 is white (background),
/// 1 is black (foreground); pens 16..255 come from [`VIDEL_PALETTE2`].
/// Pens 8..15 are the Falcon look (light grey 733, dark grey 533,
/// half-intensity primaries 667) — visibly different from the plain GEM-16
/// greys, and the intended appearance for a 1:1 EmuTOS-Falcon desktop.
#[rustfmt::skip]
const VIDEL_PALETTE1: [(u16, u16, u16); 16] = [
    (1000, 1000, 1000), (0, 0, 0),       (1000, 0, 0),    (0, 1000, 0),    // 0..3
    (0, 0, 1000),       (0, 1000, 1000), (1000, 1000, 0), (1000, 0, 1000), // 4..7
    (733, 733, 733),    (533, 533, 533), (667, 0, 0),     (0, 667, 0),     // 8..11
    (0, 0, 667),        (0, 667, 667),   (667, 667, 0),   (667, 0, 667),   // 12..15
];

/// EmuTOS' extended VIDEL default palette for pens 16..255, as VDI
/// `(r, g, b)` triples in the 0..=1000 range — copied verbatim from
/// `vdi/vdi_col.c:137-199` (`videl_palette2[240][3]`). This is the
/// device-global default a truecolor workstation seeds its extended pens
/// from; the current desktop/AES never use these pens, so their exact
/// values are not observable yet, but they are kept EmuTOS-faithful.
#[rustfmt::skip]
const VIDEL_PALETTE2: [(u16, u16, u16); 240] = [
    (1000, 1000, 1000), (933, 933, 933), (867, 867, 867), (800, 800, 800),
    (733, 733, 733), (667, 667, 667), (600, 600, 600), (533, 533, 533),
    (467, 467, 467), (400, 400, 400), (333, 333, 333), (267, 267, 267),
    (200, 200, 200), (133, 133, 133), (67, 67, 67), (0, 0, 0),
    (1000, 0, 0), (1000, 0, 67), (1000, 0, 133), (1000, 0, 200),
    (1000, 0, 267), (1000, 0, 333), (1000, 0, 400), (1000, 0, 467),
    (1000, 0, 533), (1000, 0, 600), (1000, 0, 667), (1000, 0, 733),
    (1000, 0, 800), (1000, 0, 867), (1000, 0, 933), (1000, 0, 1000),
    (933, 0, 1000), (867, 0, 1000), (800, 0, 1000), (733, 0, 1000),
    (667, 0, 1000), (600, 0, 1000), (533, 0, 1000), (467, 0, 1000),
    (400, 0, 1000), (333, 0, 1000), (267, 0, 1000), (200, 0, 1000),
    (133, 0, 1000), (67, 0, 1000), (0, 0, 1000), (0, 67, 1000),
    (0, 133, 1000), (0, 200, 1000), (0, 267, 1000), (0, 333, 1000),
    (0, 400, 1000), (0, 467, 1000), (0, 533, 1000), (0, 600, 1000),
    (0, 667, 1000), (0, 733, 1000), (0, 800, 1000), (0, 867, 1000),
    (0, 933, 1000), (0, 1000, 1000), (0, 1000, 933), (0, 1000, 867),
    (0, 1000, 800), (0, 1000, 733), (0, 1000, 667), (0, 1000, 600),
    (0, 1000, 533), (0, 1000, 467), (0, 1000, 400), (0, 1000, 333),
    (0, 1000, 267), (0, 1000, 200), (0, 1000, 133), (0, 1000, 67),
    (0, 1000, 0), (67, 1000, 0), (133, 1000, 0), (200, 1000, 0),
    (267, 1000, 0), (333, 1000, 0), (400, 1000, 0), (467, 1000, 0),
    (533, 1000, 0), (600, 1000, 0), (667, 1000, 0), (733, 1000, 0),
    (800, 1000, 0), (867, 1000, 0), (933, 1000, 0), (1000, 1000, 0),
    (1000, 933, 0), (1000, 867, 0), (1000, 800, 0), (1000, 733, 0),
    (1000, 667, 0), (1000, 600, 0), (1000, 533, 0), (1000, 467, 0),
    (1000, 400, 0), (1000, 333, 0), (1000, 267, 0), (1000, 200, 0),
    (1000, 133, 0), (1000, 67, 0), (733, 0, 0), (733, 0, 67),
    (733, 0, 133), (733, 0, 200), (733, 0, 267), (733, 0, 333),
    (733, 0, 400), (733, 0, 467), (733, 0, 533), (733, 0, 600),
    (733, 0, 667), (733, 0, 733), (667, 0, 733), (600, 0, 733),
    (533, 0, 733), (467, 0, 733), (400, 0, 733), (333, 0, 733),
    (267, 0, 733), (200, 0, 733), (133, 0, 733), (67, 0, 733),
    (0, 0, 733), (0, 67, 733), (0, 133, 733), (0, 200, 733),
    (0, 267, 733), (0, 333, 733), (0, 400, 733), (0, 467, 733),
    (0, 533, 733), (0, 600, 733), (0, 667, 733), (0, 733, 733),
    (0, 733, 667), (0, 733, 600), (0, 733, 533), (0, 733, 467),
    (0, 733, 400), (0, 733, 333), (0, 733, 267), (0, 733, 200),
    (0, 733, 133), (0, 733, 67), (0, 733, 0), (67, 733, 0),
    (133, 733, 0), (200, 733, 0), (267, 733, 0), (333, 733, 0),
    (400, 733, 0), (467, 733, 0), (533, 733, 0), (600, 733, 0),
    (667, 733, 0), (733, 733, 0), (733, 667, 0), (733, 600, 0),
    (733, 533, 0), (733, 467, 0), (733, 400, 0), (733, 333, 0),
    (733, 267, 0), (733, 200, 0), (733, 133, 0), (733, 67, 0),
    (467, 0, 0), (467, 0, 67), (467, 0, 133), (467, 0, 200),
    (467, 0, 267), (467, 0, 333), (467, 0, 400), (467, 0, 467),
    (400, 0, 467), (333, 0, 467), (267, 0, 467), (200, 0, 467),
    (133, 0, 467), (67, 0, 467), (0, 0, 467), (0, 67, 467),
    (0, 133, 467), (0, 200, 467), (0, 267, 467), (0, 333, 467),
    (0, 400, 467), (0, 467, 467), (0, 467, 400), (0, 467, 333),
    (0, 467, 267), (0, 467, 200), (0, 467, 133), (0, 467, 67),
    (0, 467, 0), (67, 467, 0), (133, 467, 0), (200, 467, 0),
    (267, 467, 0), (333, 467, 0), (400, 467, 0), (467, 467, 0),
    (467, 400, 0), (467, 333, 0), (467, 267, 0), (467, 200, 0),
    (467, 133, 0), (467, 67, 0), (267, 0, 0), (267, 0, 67),
    (267, 0, 133), (267, 0, 200), (267, 0, 267), (200, 0, 267),
    (133, 0, 267), (67, 0, 267), (0, 0, 267), (0, 67, 267),
    (0, 133, 267), (0, 200, 267), (0, 267, 267), (0, 267, 200),
    (0, 267, 133), (0, 267, 67), (0, 267, 0), (67, 267, 0),
    (133, 267, 0), (200, 267, 0), (267, 267, 0), (267, 200, 0),
    (267, 133, 0), (267, 67, 0), (1000, 1000, 1000), (0, 0, 0),
];

/// The **active** VDI pseudo-palette the draw path resolves each PEL
/// through at the write point (EmuTOS `CUR_WORK->ext->palette`,
/// `vdi_line.c:459-460`). One value per pen in the form of [`PLANES`]: at 16 the
/// word `RRRRRGGGGG0BBBBB` (bit 5 always 0 — EmuTOS `set_color16`,
/// `vdi_col.c:601-614`), at 32 the pixel `0x00RRGGBB` ([`pen_entry`], V64). The VDI
/// dispatcher points this at the drawing workstation's own per-`Vwk`
/// pseudo-palette before every colour-sensitive op via
/// [`RasterBackend::set_active_palette`]; its lazily-seeded default is the
/// quantisation of the device default (`videl_palette1` /
/// `videl_palette2`), identical to what a fresh workstation seeds, so an
/// in-kernel draw before any op resolves the same colours. Accessed only
/// from the single trap path; `AtomicU32` keeps it `Sync` without `unsafe`.
static ACTIVE_PALETTE: [AtomicU32; NUM_COLORS as usize] =
    [const { AtomicU32::new(0) }; NUM_COLORS as usize];

/// The device-global requested RGB (0..=1000) per pen, packed
/// `r<<20 | g<<10 | b`, returned by `vq_color` and used to seed each
/// workstation's private colour table (`init_wk`). Seeded from
/// [`VIDEL_PALETTE1`] (0..15) + [`VIDEL_PALETTE2`] (16..255); `set_color`
/// (XBIOS / the non-truecolor path) overwrites entries.
static REQ_COL: [AtomicU32; NUM_COLORS as usize] =
    [const { AtomicU32::new(0) }; NUM_COLORS as usize];

/// Set once [`REQ_COL`] / [`ACTIVE_PALETTE`] hold their seeded defaults.
static PAL_INIT: AtomicBool = AtomicBool::new(false);

/// Quantise a VDI colour component (0..=1000, caller-clamped) to 5 bits
/// (0..31). EmuTOS `vdi2fivebits` (`vdi_col.c:588-591`): scale 1000 → 31.
const fn vdi2fivebits(col: u16) -> u16 {
    ((col as u32 * 31 + 500) / 1000) as u16
}

/// Pack three VDI colour components (0..=1000) into the RGB555-in-565
/// pseudo-palette word EmuTOS' `set_color16` builds (`vdi_col.c:601-614`):
/// `(r5<<11)|(g5<<6)|b5`. Bit 5 (the green LSB) stays 0 by construction.
const fn pack555(r: u16, g: u16, b: u16) -> u16 {
    (vdi2fivebits(r) << 11) | (vdi2fivebits(g) << 6) | vdi2fivebits(b)
}

/// Expand a 5-bit colour component (0..31) to 8 bits by bit-replication —
/// the Falcon VIDEL truecolor DAC expansion: `c8 = (c5<<3)|(c5>>2)`.
const fn expand5to8(c5: u16) -> u8 {
    ((c5 << 3) | (c5 >> 2)) as u8
}

/// `OVERLAY_BIT` of the Falcon 16-bit screen word — bit 5, the one bit
/// that is not a colour gun (`vdi/vdi_fill.c:26`). The pseudo-palette never
/// sets it (`set_color16`, `vdi_col.c:601-614`); `v_clrwk`'s
/// `memset(v_bas_ad, 0xff, …)` does (`vdi_control.c:610-618`), and
/// `pixelread` hands it back unmasked (`vdi_fill.c:671-681`).
const OVERLAY_BIT: u16 = 0x0020;

/// Where the device pixel keeps [`OVERLAY_BIT`]: the X byte of XRGB8888,
/// which the display does not show (`hal::framebuffer` module doc). The bit
/// is replicated into all eight X bits, exactly as each 5-bit gun is
/// replicated into its 8-bit byte, so the stored pixel is a pure bitwise
/// expansion of the 16-bit word and every bitwise operation on the 32-bit
/// store — the sixteen `vro_cpyfm` logic ops of [`raster_op`], the `~`
/// of `WM_XOR` — is the same operation on the 16-bit word.
const OVERLAY_X: u32 = 0xFF00_0000;

/// The NewTOS device pixel: expand a 16-bit Falcon screen word
/// (`RRRRRGGGGGOBBBBB`, O = [`OVERLAY_BIT`]) to the 32-bpp store word,
/// 5→8 bits per gun (VIDEL DAC replication) and the overlay bit into the X
/// byte ([`OVERLAY_X`]). Exact inverse of [`device_to_word`] for every
/// 16-bit word, so `0xFFFF` (the cleared screen) and `0xFFDF` (pen-0 white)
/// stay two different pixels, as on a Falcon (V11/V12, 2026-09-21).
fn word_to_device(word: u16) -> u32 {
    let x = if word & OVERLAY_BIT != 0 { OVERLAY_X } else { 0 };
    x | rgb(
        expand5to8((word >> 11) & 0x1f),
        expand5to8((word >> 6) & 0x1f),
        expand5to8(word & 0x1f),
    )
}

/// The inverse of [`word_to_device`]: take the top 5 bits of each gun and
/// the top bit of the X byte back into the 16-bit word. Because the store
/// is 5-bit-quantised per gun and the X byte is one replicated bit, this
/// recovers every word the VDI wrote exactly — including `OVERLAY_BIT`.
fn device_to_word(px: u32) -> u16 {
    let r5 = ((px >> 19) & 0x1f) as u16;
    let g5 = ((px >> 11) & 0x1f) as u16;
    let b5 = ((px >> 3) & 0x1f) as u16;
    let o = ((px >> 26) & OVERLAY_BIT as u32) as u16; // bit 31 → bit 5
    (r5 << 11) | (g5 << 6) | b5 | o
}

/// Squared RGB distance between two packed XRGB colours (for the
/// reverse palette lookup in `read_pixel`).
fn rgb_dist(a: u32, b: u32) -> u32 {
    let dr = ((a >> 16) & 0xFF) as i32 - ((b >> 16) & 0xFF) as i32;
    let dg = ((a >> 8) & 0xFF) as i32 - ((b >> 8) & 0xFF) as i32;
    let db = (a & 0xFF) as i32 - (b & 0xFF) as i32;
    (dr * dr + dg * dg + db * db) as u32
}

/// Seed the device defaults on first use: the requested RGB
/// ([`REQ_COL`], 0..1000) and the 5-bit-quantised active pseudo-palette
/// ([`ACTIVE_PALETTE`]) from EmuTOS `videl_palette1` (pens 0..15) and
/// `videl_palette2` (pens 16..255). The active-palette quantisation
/// mirrors EmuTOS `set_color16` exactly, so it matches what each fresh
/// workstation seeds via `init_wk`.
fn ensure_palette_init() {
    if PAL_INIT.load(Ordering::Relaxed) {
        return;
    }
    let seed = |i: usize, r: u16, g: u16, b: u16| {
        let req = (r as u32) << 20 | (g as u32) << 10 | b as u32;
        REQ_COL[i].store(req, Ordering::Relaxed);
        ACTIVE_PALETTE[i].store(pen_entry(r, g, b), Ordering::Relaxed);
    };
    for (i, &(r, g, b)) in VIDEL_PALETTE1.iter().enumerate() {
        seed(i, r, g, b);
    }
    for (j, &(r, g, b)) in VIDEL_PALETTE2.iter().enumerate() {
        seed(16 + j, r, g, b);
    }
    PAL_INIT.store(true, Ordering::Relaxed);
}

/// The index window `[lo, hi)` of a run of `n` pixels starting at column
/// `x` that lies on a screen `width` pixels wide: `0 <= x + i < width`
/// exactly for `lo <= i < hi` (`lo <= hi <= n`). The row methods' one
/// bounds check per run (GUI07).
#[inline]
fn row_span(x: i16, n: usize, width: i64) -> (usize, usize) {
    let x = x as i64;
    let n = n as i64;
    let lo = (-x).clamp(0, n);
    let hi = (width - x).clamp(lo, n);
    (lo as usize, hi as usize)
}

/// Resolve the active board framebuffer (exactly one per board).
#[cfg(feature = "board-qemu-virt")]
fn active_fb() -> &'static dyn Framebuffer {
    &crate::drivers::qemu_virt::ramfb::FRAMEBUFFER
}
#[cfg(feature = "board-rpi4")]
fn active_fb() -> &'static dyn Framebuffer {
    &crate::drivers::bcm2711::framebuffer::FRAMEBUFFER
}

/// The screen VDI backend (zero-sized; state lives in the framebuffer).
pub struct VdiScreen;

impl VdiScreen {
    #[inline]
    fn pel_to_rgb(pel: Pel) -> u32 {
        ensure_palette_init();
        // Resolve the PEL through the *active* workstation pseudo-palette at
        // the write point (EmuTOS `CUR_WORK->ext->palette`,
        // `vdi_line.c:459-460`), 5-bit guns expanded at 16 planes, the 8-bit
        // pixel as it is at 32. `pel` is a `u8`, so it always indexes the
        // 256-entry array in bounds. A drawn pixel has X = 0x00 at both depths.
        pen_pixel(ACTIVE_PALETTE[pel as usize].load(Ordering::Relaxed))
    }

    /// Clean the cache lines covering the inclusive pixel rectangle
    /// `[x0..=x1] × [y0..=y1]` to the point of coherency, so the display
    /// controller (a separate DMA master beyond the ARM caches) sees the
    /// pixels just written. A no-op if the framebuffer is Non-Cacheable.
    ///
    /// Maintenance is **row-wise**: `y1 - y0 + 1` runs of `(x1 - x0 + 1) * 4`
    /// bytes, one per scan line. Every primitive that calls this writes only
    /// inside `[x0..=x1] × [y0..=y1]` — `fill_rect`, `fill_pattern`,
    /// `draw_glyph_sized`, `blit_mono` and `copy_rect` write the whole box,
    /// `abline` a subset of it — so the rows are exactly the bytes that can
    /// be dirty, and no written byte is left behind.
    ///
    /// It used to clean the single contiguous address span *enclosing* the
    /// rectangle, which for a narrow, tall primitive is the whole scan-line
    /// band: one measured window-frame edge on the Pi 4 at 1920x1080 cleaned
    /// 3 072 008 bytes — 48 001 lines — for 3 208 bytes of pixels, and a
    /// whole desktop drop pushed 313-618 MB through `dc cvac` for an 8.3 MB
    /// screen (`measurements/measurement-2026-09-25-fs04/raw/pi04-FS04.TXT`, GUI06). A
    /// clean of a line that is not dirty costs about two cycles on a
    /// Cortex-A72 (1.32 ns, measured in `measurements/measurement-2026-09-28-gui06`), so
    /// the 40-to-75-fold redundancy is worth removing even though it is not
    /// what made the drop slow. In QEMU's TCG the cost is a different one
    /// (~10.9 ns per operation) — do not size this from an emulator run.
    fn clean(fb: &dyn Framebuffer, x0: u32, y0: u32, x1: u32, y1: u32) {
        if x1 < x0 || y1 < y0 {
            return;
        }
        #[cfg(feature = "raster-prof")] let _prof = crate::raster_prof::clean();
        let stride_bytes = fb.stride_px() as usize * 4;
        let base = fb.pixels() as usize;
        let start = base + y0 as usize * stride_bytes + x0 as usize * 4;
        let row_bytes = (x1 - x0 + 1) as usize * 4;
        let rows = (y1 - y0 + 1) as usize;
        if tos_api::xbios::screen::direct_screen_active() {
            // A process holds a Normal Non-Cacheable EL0 alias of these very
            // pixels (`Physbase`/`Logbase`, ADR-023). Leaving *any* line of
            // the rectangle in this cacheable alias would break the pair: a
            // later partial write to a stale line writes the whole 64-byte
            // line back and would undo the program's own stores. Clean **and
            // invalidate**, so nothing of the framebuffer survives a
            // primitive (ARM ARM, "Mismatched memory attributes").
            // SAFETY: every row lies within the framebuffer's pixel store.
            unsafe {
                crate::arch::aarch64::mmu::clean_invalidate_dcache_rect(
                    start,
                    row_bytes,
                    stride_bytes,
                    rows,
                )
            };
        } else {
            // SAFETY: every row lies within the framebuffer's pixel store.
            unsafe {
                crate::arch::aarch64::mmu::clean_dcache_rect(start, row_bytes, stride_bytes, rows)
            };
        }
    }

    /// Combine one candidate pixel into the framebuffer per the VDI
    /// [`WriteMode`], where `set` is the primitive's source bit
    /// (pattern / dash / glyph) at this pixel: the four modes of EmuTOS'
    /// truecolor VDI driver (`swblit_vertical_line16`/`draw_rect_common`,
    /// `vdi_textblit.c`), as `raster_kernel::fill_pattern` does them (V49).
    /// Bounds are enforced by [`Framebuffer::put_pixel`] and
    /// [`Self::xor_pixel`].
    #[inline]
    fn combine(fb: &dyn Framebuffer, x: u32, y: u32, set: bool, mode: WriteMode, fg: u32, bg: u32) {
        match mode {
            // fg on set bits, bg on clear bits (opaque).
            WriteMode::Replace => fb.put_pixel(x, y, if set { fg } else { bg }),
            // fg on set bits; clear bits untouched.
            WriteMode::Transparent => {
                if set {
                    fb.put_pixel(x, y, fg);
                }
            }
            // Complement the destination on set bits; clear untouched.
            WriteMode::Xor => {
                if set {
                    Self::xor_pixel(fb, x, y);
                }
            }
            // Reverse-transparent: fg on clear bits; set bits untouched.
            WriteMode::RevTransparent => {
                if !set {
                    fb.put_pixel(x, y, fg);
                }
            }
        }
    }

    /// Complement one pixel in place (VDI `WM_XOR`).
    ///
    /// **XOR design decision (chunky-framebuffer reimplementation).** Our
    /// device is a chunky 32-bpp XRGB framebuffer with no stored palette
    /// index, so the planar Atari's index-XOR does not apply directly. We
    /// reimplement the *observable contract* of `WM_XOR`: EmuTOS' own
    /// truecolor VDI driver XORs the **stored screen word** — it writes
    /// `*work = ~temp` (`swblit_rect_common16`, `vdi_line.c:494,501`),
    /// `*addr = ~*addr` (`draw_line16`, `vdi_line.c:1670,1730`) and
    /// `*q = ~*q` (the glyph blitters, `vdi_textblit.c:806,1120`), i.e. it
    /// complements the whole 16-bit destination word — colour guns *and*
    /// `OVERLAY_BIT` — and *ignores the pen*. We do exactly that: complement
    /// all 32 bits of the stored pixel, which is the same operation on the
    /// 16-bit word because the store is a bitwise expansion of it
    /// ([`word_to_device`]): the guns flip, and the X byte flips with the
    /// overlay bit (`0xFFDF` ↔ `0x0020`, `0xFFFF` ↔ `0x0000`).
    ///
    /// This is chosen over a `dest ^= fg_rgb` scheme deliberately:
    /// (1) it is **self-inverse** — two applications restore the original
    /// pixel, the property GEM relies on for rubber-band / drag feedback;
    /// (2) it matches EmuTOS' truecolor driver bit-for-bit on real palette
    /// pixels; and (3) unlike `dest ^ pen`, it is **always visible** for
    /// any pen — a `dest ^ pen` with the common black pen (RGB 0) would be
    /// a no-op and the feedback would vanish.
    #[inline]
    fn xor_pixel(fb: &dyn Framebuffer, x: u32, y: u32) {
        if x >= fb.width() || y >= fb.height() {
            return;
        }
        let off = (y * fb.stride_px() + x) as usize;
        // SAFETY: bounds checked above; one aligned u32 read-modify-write
        // inside the pixel store, on the single IRQ-off VDI trap path.
        unsafe {
            let p = fb.pixels().add(off);
            let v = p.read_volatile();
            p.write_volatile(!v);
        }
    }

    /// [`Self::combine`] at a **store index** — `y * stride_px + x` from the
    /// pixel base, the address arithmetic of EmuTOS `get_start_addr16`
    /// (`vdi/vdi_inline.h:14-17`). The line walk hands out indices, not
    /// coordinates, because a line with clipping off runs on into the next
    /// row (`tos_api::vdi::line::abline`); an index may therefore fall into
    /// the pitch padding past `width`, which is store, never scanned out.
    /// An index outside the logical screen (`height * stride_px` pixels) is
    /// ignored.
    #[inline]
    fn combine_index(fb: &dyn Framebuffer, idx: usize, set: bool, mode: WriteMode, fg: u32, bg: u32) {
        if idx >= fb.height() as usize * fb.stride_px() as usize {
            return;
        }
        // SAFETY: `idx` lies inside the `height * stride_px` pixel store
        // (checked above); one aligned u32 access, on the single IRQ-off VDI
        // trap path.
        unsafe {
            let p = fb.pixels().add(idx);
            match mode {
                WriteMode::Replace => p.write_volatile(if set { fg } else { bg }),
                WriteMode::Transparent if set => p.write_volatile(fg),
                // Complement the stored word, as `xor_pixel` does.
                WriteMode::Xor if set => p.write_volatile(!p.read_volatile()),
                WriteMode::RevTransparent if !set => p.write_volatile(fg),
                _ => {}
            }
        }
    }
}

impl RasterBackend for VdiScreen {
    fn width(&self) -> u16 {
        active_fb().width() as u16
    }

    fn height(&self) -> u16 {
        active_fb().height() as u16
    }

    fn num_colors(&self) -> u16 {
        NUM_COLORS
    }

    fn planes(&self) -> u16 {
        PLANES.load(Ordering::Relaxed)
    }

    fn set_color(&self, index: u16, r: u16, g: u16, b: u16) {
        if index >= NUM_COLORS {
            return;
        }
        ensure_palette_init();
        let (r, g, b) = (r.min(1000), g.min(1000), b.min(1000));
        let req = (r as u32) << 20 | (g as u32) << 10 | b as u32;
        REQ_COL[index as usize].store(req, Ordering::Relaxed);
        // Program the active pseudo-palette (XBIOS `Setcolor` / the
        // non-truecolor CLUT path) at the setting's depth ([`pen_entry`]). The
        // VDI truecolor draw path resets the active palette per-op from the
        // drawing workstation's own table, so this is the immediate colour a
        // non-VDI palette write (XBIOS) leaves until the next VDI op.
        ACTIVE_PALETTE[index as usize].store(pen_entry(r, g, b), Ordering::Relaxed);
    }

    fn query_color(&self, index: u16) -> (u16, u16, u16) {
        if index >= NUM_COLORS {
            return (0, 0, 0);
        }
        ensure_palette_init();
        let req = REQ_COL[index as usize].load(Ordering::Relaxed);
        (((req >> 20) & 0x3FF) as u16, ((req >> 10) & 0x3FF) as u16, (req & 0x3FF) as u16)
    }

    fn set_active_palette(&self, palette: &[u32; 256]) {
        ensure_palette_init();
        for (slot, &p) in ACTIVE_PALETTE.iter().zip(palette.iter()) {
            slot.store(p, Ordering::Relaxed);
        }
    }

    fn pel_to_device16(&self, pel: Pel) -> u16 {
        ensure_palette_init();
        // The active per-workstation pseudo-palette holds one RGB555-in-565
        // word per pen at 16 planes (EmuTOS `CUR_WORK->ext->palette`); `vrt_cpyfm16`
        // writes exactly this word into a memory destination (`vdi_raster.c:1234`).
        // `pel` is a `u8`, so it always indexes the 256-entry array in bounds.
        pen_word16(ACTIVE_PALETTE[pel as usize].load(Ordering::Relaxed))
    }

    fn device_to_rgb565(&self, argb: u32) -> u16 {
        // XRGB8888 → the 16-bit screen word: the top 5 bits of each 8-bit
        // gun, plus `OVERLAY_BIT` from the X byte. Five bits per gun is the
        // *EmuTOS* truecolor colour model, not a reduction of it:
        // `set_color16` packs `(r<<11)|(g<<6)|b` from 5-bit guns and
        // `vq_color16` reads green back as `(rgb>>6)&0x1f`
        // (`vdi_col.c:601-614,802-838`). Bit 5 is `OVERLAY_BIT`
        // (`vdi_fill.c:26`), not a green LSB; the X byte carries it
        // (`OVERLAY_X`), so `v_clrwk`'s `0xFFFF` and pen-0's `0xFFDF` come
        // back as the two different words a Falcon reports (VDI-OVL-001,
        // closed by V11/V12, 2026-09-21).
        device_to_word(argb)
    }

    fn rgb565_to_device(&self, px: u16) -> u32 {
        // 16-bit screen word → XRGB8888, 5→8-bit gun replication plus the
        // overlay bit into the X byte — the same expansion the draw path
        // uses, so a restored pixel equals the drawn one bit-for-bit.
        word_to_device(px)
    }

    fn read_pixel(&self, x: i16, y: i16) -> Pel {
        let fb = active_fb();
        if x < 0 || y < 0 || x as u32 >= fb.width() || y as u32 >= fb.height() {
            return 0;
        }
        ensure_palette_init();
        // SAFETY: (x,y) is within the framebuffer bounds checked above.
        let packed = unsafe {
            fb.pixels()
                .add(y as usize * fb.stride_px() as usize + x as usize)
                .read_volatile()
        } & 0x00FF_FFFF;
        // Reverse-map the XRGB value to the nearest active-palette index —
        // the same per-Vwk pseudo-palette the draw path resolves through, so
        // a pixel this backend drew round-trips exactly.
        let mut best = 0u8;
        let mut best_d = u32::MAX;
        for (i, entry) in ACTIVE_PALETTE.iter().enumerate() {
            let d = rgb_dist(packed, pen_pixel(entry.load(Ordering::Relaxed)) & 0x00FF_FFFF);
            if d < best_d {
                best_d = d;
                best = i as u8;
            }
        }
        best
    }

    fn clear_screen_word(&self, word: u16) {
        // EmuTOS clears the whole screen with a single
        // `memset(v_bas_ad, fill, size)` (`vdi_control.c:599-618`, the memset at
        // :618) — one bulk store over the framebuffer, not a pixel loop. The
        // trait's default reproduces the *result* through `put_device_pixel`,
        // which on this backend is one dynamically-dispatched call, bounds check
        // and stride multiply per pixel — over two million of them at 1920x1080,
        // on the boot path (`v_clrwk` from `initinfo`). The framebuffer HAL
        // already owns a bulk fill, so hand it the whole visible area in one call.
        //
        // Same pixels, same values as the default: `Framebuffer::clear` fills
        // `[0, width) x [0, height)` at `y * stride_px + x` — exactly the
        // addresses `put_device_pixel` would have written — with the identical
        // `rgb565_to_device(word)`, so a cleared screen stays bit-for-bit what
        // this backend's own default would have written. The pitch padding a
        // VideoCore line may carry past `width` is left alone, as the default
        // left it; it is never scanned out.
        //
        // The word arrives with `OVERLAY_BIT` set (`0xFFFF`), and
        // `rgb565_to_device` keeps it in the X byte: the cleared screen is
        // `0xFF_FFFFFF`, a pen-0 fill `0x00_FFFFFF` — the same colour on the
        // display, two different words to `v_get_pixel`, `vro_cpyfm` and
        // `v_contourfill`, as on a Falcon (V11/V12, 2026-09-21).
        let fb = active_fb();
        fb.clear(self.rgb565_to_device(word));
        // Then the flush the default performs, i.e. this backend's normal
        // post-write cache maintenance: clean the visible area to the point of
        // coherency for the display controller (a no-op span if the framebuffer
        // is not up yet).
        let (w, h) = (self.width(), self.height());
        self.flush_rect(0, 0, w.saturating_sub(1) as i16, h.saturating_sub(1) as i16);
    }

    fn fill_rect(&self, x: i16, y: i16, w: i16, h: i16, pel: Pel, clip: ClipRect) {
        let fb = active_fb();
        // Intersect the requested rectangle, the clip rectangle and the
        // screen into one inclusive device rectangle.
        let rect = ClipRect {
            xmn: x.max(clip.xmn),
            ymn: y.max(clip.ymn),
            xmx: ((x as i32 + w as i32 - 1) as i16).min(clip.xmx),
            ymx: ((y as i32 + h as i32 - 1) as i16).min(clip.ymx),
        };
        let Some((x0, y0, x1, y1)) = rect.clamp_to(fb.width() as u16, fb.height() as u16) else {
            return;
        };
        #[cfg(feature = "raster-prof")] let _prof = crate::raster_prof::fill_rect(x0, y0, x1, y1);
        // SAFETY: the clamped rectangle lies in the pixel store (`kernel_area`).
        unsafe { raster_kernel::fill_solid(kernel_surface(fb), kernel_area(x0, y0, x1, y1), Self::pel_to_rgb(pel)) };
        Self::clean(fb, x0 as u32, y0 as u32, x1 as u32, y1 as u32);
    }

    #[allow(clippy::too_many_arguments)]
    fn abline(
        &self,
        x0: i16,
        y0: i16,
        x1: i16,
        y1: i16,
        pel: Pel,
        mode: WriteMode,
        clip: ClipRect,
        mask: u16,
        last: bool,
    ) -> u16 {
        let fb = active_fb();
        #[cfg(feature = "raster-prof")] let _prof = crate::raster_prof::abline();
        let color = Self::pel_to_rgb(pel);
        // Background pen (pen 0) for Replace's dash gaps — EmuTOS
        // `swblit_*16` writes `bgcol = palette[0]` on the dash-off pixels in
        // `WM_REPLACE`.
        let bg = Self::pel_to_rgb(0);
        let stride = fb.stride_px();
        let target = LineTarget { width: fb.width(), height: fb.height(), stride };
        // Which pixels, in which order, with which dash bit, is the shared
        // walk's (`tos_api::vdi::line::abline`, EmuTOS `abline`). Its run
        // form hands them over as one span, one column or single pixels,
        // with the store rows and columns they touched for the cache clean
        // below; `raster_line` combines them into the store, the pixel
        // store, colours and mode resolved once (TASK/V58).
        let seg = (x0, y0, x1, y1);
        // SAFETY: the pixel store holds `height * stride_px` pixels, every
        // index the run form hands out lies in it, and the single IRQ-off
        // VDI trap path is the only writer — `raster_line::abline`'s
        // contract.
        let (mask, touched) =
            unsafe { crate::raster_line::abline(fb.pixels(), &target, seg, mode, clip, mask, last, color, bg) };
        if let Some((c0, r0, c1, r1)) = touched {
            Self::clean(fb, c0, r0, c1, r1);
        }
        mask
    }

    fn fill_pattern(&self, x: i16, y: i16, w: i16, h: i16, fill: PatternFill, clip: ClipRect) {
        if fill.pattern.is_empty() {
            return;
        }
        let fb = active_fb();
        // Intersect the requested rectangle, the clip rectangle and the
        // screen into one inclusive device rectangle.
        let rect = ClipRect {
            xmn: x.max(clip.xmn),
            ymn: y.max(clip.ymn),
            xmx: ((x as i32 + w as i32 - 1) as i16).min(clip.xmx),
            ymx: ((y as i32 + h as i32 - 1) as i16).min(clip.ymx),
        };
        let Some((x0, y0, x1, y1)) = rect.clamp_to(fb.width() as u16, fb.height() as u16) else {
            return;
        };
        #[cfg(feature = "raster-prof")] let _prof = crate::raster_prof::fill_pattern(x0, y0, x1, y1);
        // Pattern rows screen-aligned to the absolute x and y, each pixel
        // combined per `fill.mode` as `Self::combine` does (TASK/V49).
        let (fg, bg) = (Self::pel_to_rgb(fill.fg), Self::pel_to_rgb(fill.bg));
        let kfill = raster_kernel::Fill { pattern: fill.pattern, mode: fill.mode, fg, bg };
        // SAFETY: the clamped rectangle lies in the pixel store (`kernel_area`).
        unsafe { raster_kernel::fill_pattern(kernel_surface(fb), kernel_area(x0, y0, x1, y1), &kfill) };
        Self::clean(fb, x0 as u32, y0 as u32, x1 as u32, y1 as u32);
    }

    #[allow(clippy::too_many_arguments)]
    fn draw_glyph_sized(
        &self,
        x: i16,
        y: i16,
        glyph: &[u8],
        cell_w: i16,
        cell_h: i16,
        fg: Pel,
        mode: WriteMode,
        clip: ClipRect,
    ) {
        let fb = active_fb();
        #[cfg(feature = "raster-prof")] let mut _prof = crate::raster_prof::glyph();
        // Clipping off (`vs_clip(0)`, the VDI text path): EmuTOS' `text_blt`
        // cuts nothing and writes each cell pixel at its store address, so a
        // glyph past a screen edge runs on into the neighbouring row; the
        // shared walk picks the store index, one outside the logical screen
        // is dropped (`tos_api::vdi::line::glyph_unclipped`, TASK/V30). A cell
        // wholly on the screen has nothing to run on, so it takes the box below
        // (the rectangle OFF spells cuts nothing there) without the walk's two
        // divisions per pixel.
        let on_screen = x >= 0
            && y >= 0
            && x as i32 + cell_w as i32 <= fb.width() as i32
            && y as i32 + cell_h as i32 <= fb.height() as i32;
        if clip == ClipRect::OFF && !on_screen {
            let fg_rgb = Self::pel_to_rgb(fg);
            let bg_rgb = Self::pel_to_rgb(0);
            let stride = fb.stride_px();
            let target = LineTarget { width: fb.width(), height: fb.height(), stride };
            let mut touched: Option<(u32, u32, u32, u32)> = None;
            tos_api::vdi::line::glyph_unclipped(&target, x, y, glyph, cell_w, cell_h, |idx, set| {
                Self::combine_index(fb, idx, set, mode, fg_rgb, bg_rgb);
                let (col, row) = ((idx % stride as usize) as u32, (idx / stride as usize) as u32);
                touched = Some(match touched {
                    None => (col, row, col, row),
                    Some((c0, r0, c1, r1)) => (c0.min(col), r0.min(row), c1.max(col), r1.max(row)),
                });
            });
            if let Some((c0, r0, c1, r1)) = touched {
                Self::clean(fb, c0, r0, c1, r1);
            }
            return;
        }
        // The `cell_w`×`cell_h` cell intersected with the clip rectangle and
        // the screen — only pixels inside this inclusive box are touched.
        // (For the 8×16 system font, `cell_w-1 = 7` / `cell_h-1 = 15`, so
        // this reduces exactly to the former fixed-size glyph path.)
        let cell = ClipRect {
            xmn: x.max(clip.xmn),
            ymn: y.max(clip.ymn),
            xmx: ((x as i32 + cell_w as i32 - 1) as i16).min(clip.xmx),
            ymx: ((y as i32 + cell_h as i32 - 1) as i16).min(clip.ymx),
        };
        let Some((x0, y0, x1, y1)) = cell.clamp_to(fb.width() as u16, fb.height() as u16) else {
            return;
        };
        #[cfg(feature = "raster-prof")] _prof.add_area(x0, y0, x1, y1);
        let fg_rgb = Self::pel_to_rgb(fg);
        // Replace's cell-clear background is VDI pen 0 (`bgcol = palette[0]`
        // in EmuTOS `vdi_textblit.c` `WM_REPLACE`).
        let bg_rgb = Self::pel_to_rgb(0);
        // Each row occupies `bytes_per_row = ceil(cell_w/8)` bytes, MSB-first,
        // leftmost byte first (a cell wider than 8 px — text effects such as
        // outline/skew widen the base cell — is a run of bytes per row). The
        // NEON expansion draws the box (TASK/V50); the scalar loop it replaced
        // runs only for what that refuses: a glyph shorter than the box (the
        // loop panics on it, as ever) or one in the screen rows.
        let (surface, bx) = (kernel_surface(fb), (x0, y0, x1, y1));
        // SAFETY: the clamped box lies in the pixel store (`kernel_area`).
        if !unsafe { raster_expand::glyph(surface, x as i32, y as i32, glyph, cell_w as usize, bx, mode, fg_rgb, bg_rgb) } {
            let bpr = (cell_w as usize).div_ceil(8);
            for yy in y0..=y1 {
                let base = (yy - y as i32) as usize * bpr;
                for xx in x0..=x1 {
                    let col = (xx - x as i32) as usize; // 0..cell_w within the cell
                    let set = glyph[base + col / 8] & (0x80u8 >> (col & 7)) != 0;
                    Self::combine(fb, xx as u32, yy as u32, set, mode, fg_rgb, bg_rgb);
                }
            }
        }
        Self::clean(fb, x0 as u32, y0 as u32, x1 as u32, y1 as u32);
    }

    /// The slanted cell of a skewed glyph (TASK/V41). A cell that lies wholly on
    /// the screen and inside the clip rectangle goes through the NEON expansion
    /// with one cache clean for the whole box: the rows `c, c + p, c + 2p, ...`
    /// of a cell whose shift grows by the same `k` every `p` rows lie on a sheared
    /// grid, a store of `p` rows and `k` pixels per row, so `p` expansions draw it
    /// (the 8×16 font's skew mask `0x5555` gives `p = 2`); a cell without such a
    /// `p` goes row by row. Any other cell goes through
    /// [`draw_glyph_sized`](RasterBackend::draw_glyph_sized) a row at a time, which
    /// clips (or, with clipping off, runs on into the next row) as for any glyph.
    #[allow(clippy::too_many_arguments)]
    fn draw_glyph_rows(
        &self,
        x: i16,
        y: i16,
        glyph: &[u8],
        cell_w: i16,
        cell_h: i16,
        shift: &[i16],
        fg: Pel,
        mode: WriteMode,
        clip: ClipRect,
    ) {
        if cell_w <= 0 || cell_h <= 0 {
            return;
        }
        let fb = active_fb();
        let (w, h) = (cell_w as usize, cell_h as usize);
        let bpr = w.div_ceil(8);
        let (lo, hi) = shift[..h].iter().fold((i16::MAX, i16::MIN), |(a, b), &s| (a.min(s), b.max(s)));
        let (x0, x1) = (x as i32 + lo as i32, x as i32 + hi as i32 + w as i32 - 1);
        let (y0, y1) = (y as i32, y as i32 + h as i32 - 1);
        let on_screen = x0 >= 0 && y0 >= 0 && x1 < fb.width() as i32 && y1 < fb.height() as i32;
        let in_clip = clip == ClipRect::OFF
            || (x0 >= clip.xmn as i32 && y0 >= clip.ymn as i32 && x1 <= clip.xmx as i32 && y1 <= clip.ymx as i32);
        if !on_screen || !in_clip || glyph.len() < h * bpr {
            for r in (0..h).rev() {
                let row = glyph.get(r * bpr..(r + 1) * bpr).unwrap_or(&[]);
                self.draw_glyph_sized(x.wrapping_add(shift[r]), y.wrapping_add(r as i16), row, cell_w, 1, fg, mode, clip);
            }
            return;
        }
        let ex = raster_expand::Expand { mode, fg: Self::pel_to_rgb(fg), bg: Self::pel_to_rgb(0) };
        let stride = fb.stride_px() as usize;
        // The period `p`: the shift of row `r + p` minus that of row `r` is one `k`
        // (`<= 0`: the top row leans furthest). `p = h` puts every row on its own.
        let p = [1usize, 2, 4, 8, 16]
            .into_iter()
            .find(|&p| p >= h || (p..h).all(|r| shift[r] - shift[r - p] == shift[p] - shift[0]))
            .unwrap_or(h);
        let k = if p < h { (shift[p] - shift[0]) as isize } else { 0 };
        for c in (0..p.min(h)).rev() {
            let base_px = (y as usize + c) * stride + (x as i32 + shift[c] as i32) as usize;
            // SAFETY: pixel `(x + shift[c], y + c)` lies in the store (the slanted box
            // is on the screen, checked above).
            let base = unsafe { fb.pixels().add(base_px) };
            let surface = raster_kernel::Surface { base, stride_px: (p * stride).wrapping_add_signed(k) };
            let area = raster_kernel::Area { x: 0, y: 0, w, h: (h - c).div_ceil(p) };
            let src = raster_expand::Bits { base: glyph[c * bpr..].as_ptr(), stride_bytes: p * bpr, bit: 0, unit: raster_expand::Unit::Byte };
            // SAFETY: row `j` of the area is cell row `c + j * p` at
            // `(x + shift[c + j * p], y + c + j * p)`, on the screen (checked above);
            // its `bpr` source bytes lie in `glyph` (`glyph.len() >= h * bpr`, checked),
            // a kernel buffer outside the store; the single IRQ-off VDI trap path is the
            // only writer.
            unsafe { raster_expand::expand(surface, area, src, &ex) };
        }
        Self::clean(fb, x0 as u32, y0 as u32, x1 as u32, y1 as u32);
    }

    fn blit_mono(&self, dst: Rect, src: MonoSrc, fg: Pel, bg: Pel, mode: WriteMode, clip: ClipRect) {
        let fb = active_fb();
        // Destination box ∩ clip ∩ screen.
        let box_ = ClipRect {
            xmn: dst.x.max(clip.xmn),
            ymn: dst.y.max(clip.ymn),
            xmx: ((dst.x as i32 + dst.w as i32 - 1) as i16).min(clip.xmx),
            ymx: ((dst.y as i32 + dst.h as i32 - 1) as i16).min(clip.ymx),
        };
        let Some((x0, y0, x1, y1)) = box_.clamp_to(fb.width() as u16, fb.height() as u16) else {
            return;
        };
        #[cfg(feature = "raster-prof")] let _prof = crate::raster_prof::blit_mono(x0, y0, x1, y1);
        let fg_rgb = Self::pel_to_rgb(fg);
        let bg_rgb = Self::pel_to_rgb(bg);
        // The four modes of `combine`, `MD_ERASE` with the background colour on
        // the clear bits (`raster_expand::mono_colors`). The NEON expansion
        // draws the box (TASK/V50); the scalar loop it replaced runs only for
        // what that refuses: a negative source origin, a raster shorter than
        // the box (missing words read as clear bits), a raster in the screen rows.
        let (surface, bx) = (kernel_surface(fb), (x0, y0, x1, y1));
        // SAFETY: the clamped box lies in the pixel store (`kernel_area`).
        if !unsafe { raster_expand::mono(surface, dst.x as i32, dst.y as i32, &src, bx, mode, fg_rgb, bg_rgb) } {
            let (c_fg, c_bg) = raster_expand::mono_colors(mode, fg_rgb, bg_rgb);
            let stride = src.stride_words as usize;
            for dyc in y0..=y1 {
                let sy = src.y as i32 + (dyc - dst.y as i32);
                for dxc in x0..=x1 {
                    let sx = src.x as i32 + (dxc - dst.x as i32);
                    let widx = sy as usize * stride + (sx as usize) / 16;
                    let set = src.bits.word(widx).is_some_and(|w| w & (0x8000u16 >> (sx & 15)) != 0);
                    Self::combine(fb, dxc as u32, dyc as u32, set, mode, c_fg, c_bg);
                }
            }
        }
        Self::clean(fb, x0 as u32, y0 as u32, x1 as u32, y1 as u32);
    }

    fn copy_rect(&self, src: Rect, dx: i16, dy: i16, op: u8, clip: ClipRect) {
        // BM_D_ONLY (op 5): `D' = D` — the destination is untouched, so we
        // do nothing at all (EmuTOS `vro_cpyfm16` "nothing to do"; avoids
        // needlessly re-writing/cleaning the rectangle and any corruption).
        if op & 0x0f == 5 {
            return;
        }
        let fb = active_fb();
        let scr_w = fb.width() as i32;
        let scr_h = fb.height() as i32;
        let (w, h) = (src.w as i32, src.h as i32);
        // The destination write is clipped; the source offset follows it.
        let dbox = ClipRect {
            xmn: dx.max(clip.xmn),
            ymn: dy.max(clip.ymn),
            xmx: ((dx as i32 + w - 1) as i16).min(clip.xmx),
            ymx: ((dy as i32 + h - 1) as i16).min(clip.ymx),
        };
        let Some((tx0, ty0, tx1, ty1)) = dbox.clamp_to(scr_w as u16, scr_h as u16) else {
            return;
        };
        #[cfg(feature = "raster-prof")] let _prof = crate::raster_prof::copy_rect(tx0, ty0, tx1, ty1);
        // The NEON copy (TASK/V51): the per-pixel loop it replaced chose the
        // directions from the start points so overlapping moves don't
        // corrupt, and skipped the pixels whose source lies off the screen;
        // `raster_copy::copy_rect` does both the same way.
        // SAFETY: the clamped box lies on the screen in the pixel store
        // (`kernel_area`), `width <= stride_px`.
        unsafe {
            raster_copy::copy_rect(
                kernel_surface(fb),
                scr_w,
                scr_h,
                src.x as i32,
                src.y as i32,
                dx as i32,
                dy as i32,
                (tx0, ty0, tx1, ty1),
                op,
            )
        };
        Self::clean(fb, tx0 as u32, ty0 as u32, tx1 as u32, ty1 as u32);
    }

    // ── The mouse pointer's cell (TASK/V59) ──
    //
    // Save-under and paint of the pointer, one call per 16x16 cell instead of
    // one dynamically dispatched call per pixel: the rectangle read and write
    // through the NEON row copy (`raster_copy::read_rect` / `write_rect`), the
    // form through two expansions (`raster_expand::sprite`) and one `clean`.

    fn read_device_rect(&self, x: i16, y: i16, w: u16, h: u16, out: &mut [u32]) {
        let fb = active_fb();
        // SAFETY: the store holds the `height` rows of the screen and
        // `width <= stride_px` (`read_rect` reads only on-screen pixels);
        // `out` is a buffer of the caller's, not the store.
        unsafe {
            raster_copy::read_rect(
                kernel_surface(fb),
                fb.width() as i32,
                fb.height() as i32,
                x as i32,
                y as i32,
                w as usize,
                h as usize,
                out,
            )
        };
    }

    fn write_device_rect(&self, x: i16, y: i16, w: u16, h: u16, src: &[u32]) {
        let fb = active_fb();
        // SAFETY: as in `read_device_rect`; `write_rect` writes only
        // on-screen pixels. No flush — the caller cleans once (`flush_rect`).
        unsafe {
            raster_copy::write_rect(
                kernel_surface(fb),
                fb.width() as i32,
                fb.height() as i32,
                x as i32,
                y as i32,
                w as usize,
                h as usize,
                src,
            )
        };
    }

    fn draw_sprite(&self, x: i16, y: i16, mask: &[u16; 16], data: &[u16; 16], fg: Pel, bg: Pel) {
        let fb = active_fb();
        // The cell on the screen — what the 1x1 `fill_rect`s with the whole
        // screen as clip reached before.
        let cell = ClipRect {
            xmn: x,
            ymn: y,
            xmx: (x as i32 + 15).min(i16::MAX as i32) as i16,
            ymx: (y as i32 + 15).min(i16::MAX as i32) as i16,
        };
        let Some((x0, y0, x1, y1)) = cell.clamp_to(fb.width() as u16, fb.height() as u16) else {
            return;
        };
        let (fg_rgb, bg_rgb) = (Self::pel_to_rgb(fg), Self::pel_to_rgb(bg));
        // SAFETY: the clamped box lies on the screen in the pixel store and
        // inside the cell at `(x, y)`; the form rows are the caller's arrays.
        unsafe {
            raster_expand::sprite(kernel_surface(fb), x as i32, y as i32, mask, data, (x0, y0, x1, y1), fg_rgb, bg_rgb)
        };
        Self::clean(fb, x0 as u32, y0 as u32, x1 as u32, y1 as u32);
    }

    fn get_device_pixel(&self, x: i16, y: i16) -> u32 {
        let fb = active_fb();
        if x < 0 || y < 0 || x as u32 >= fb.width() || y as u32 >= fb.height() {
            return 0;
        }
        let off = y as usize * fb.stride_px() as usize + x as usize;
        // SAFETY: (x, y) is within the framebuffer bounds checked above.
        unsafe { fb.pixels().add(off).read_volatile() }
    }

    fn get_device_pixel_wrapped(&self, x: i16, y: i16) -> u32 {
        // EmuTOS' `pixelread` addressing with the framebuffer's own pitch:
        // the store `abline` runs on in (`LineTarget`, decision A), so a
        // pixel a run-on line drew — padding included — reads back here.
        let fb = active_fb();
        let store = LineTarget { width: fb.width(), height: fb.height(), stride: fb.stride_px() };
        match store.index(x as i32, y as i32) {
            // SAFETY: `index` is `Some` only below `height * stride`, the
            // pixel count of the framebuffer's store.
            Some(idx) => unsafe { fb.pixels().add(idx).read_volatile() },
            None => 0,
        }
    }

    fn put_device_pixel(&self, x: i16, y: i16, argb: u32) {
        let fb = active_fb();
        if x < 0 || y < 0 || x as u32 >= fb.width() || y as u32 >= fb.height() {
            return;
        }
        let off = y as usize * fb.stride_px() as usize + x as usize;
        // SAFETY: (x, y) is within the framebuffer bounds checked above.
        // The caller flushes the region afterwards (see `flush_rect`).
        unsafe { fb.pixels().add(off).write_volatile(argb) };
    }

    fn read_row_rgb565(&self, x: i16, y: i16, out: &mut [u16]) {
        // The row form of `device_to_rgb565(get_device_pixel(x + i, y))`
        // (GUI07): the framebuffer is resolved, and base, stride and bounds
        // fetched, once per run instead of once per pixel, and the in-screen
        // part is one tight conversion loop. Off-screen positions read as the
        // conversion of `0`, exactly as `get_device_pixel` returns `0` there.
        let fb = active_fb();
        let off = device_to_word(0);
        let (w, h) = (fb.width() as i64, fb.height() as i64);
        if y < 0 || y as i64 >= h {
            out.fill(off);
            return;
        }
        let (lo, hi) = row_span(x, out.len(), w);
        out[..lo].fill(off);
        out[hi..].fill(off);
        if lo == hi {
            return;
        }
        // SAFETY: row `y` is on the screen and columns `x + lo .. x + hi`
        // lie in `0..width`, so every pixel is inside the pixel store.
        // Plain (non-volatile) loads: the store is Normal memory (WB-cacheable
        // on the Pi since GUI06, RAM behind ramfb on qemu-virt), the VDI trap
        // path is the only writer, and nothing here depends on the access
        // being a single-copy event — this lets the loop vectorise.
        let row = unsafe {
            fb.pixels().add(y as usize * fb.stride_px() as usize + (x as i64 + lo as i64) as usize)
        };
        for (i, o) in out[lo..hi].iter_mut().enumerate() {
            // SAFETY: `i < hi - lo`, inside the row segment checked above.
            *o = device_to_word(unsafe { row.add(i).read() });
        }
    }

    fn write_row_rgb565(&self, x: i16, y: i16, src: &[u16]) {
        // The row form of `put_device_pixel(x + i, y, rgb565_to_device(src[i]))`
        // (GUI07); off-screen positions are ignored, as there. No flush — the
        // caller cleans the region once (`flush_rect`).
        let fb = active_fb();
        let (w, h) = (fb.width() as i64, fb.height() as i64);
        if y < 0 || y as i64 >= h {
            return;
        }
        let (lo, hi) = row_span(x, src.len(), w);
        if lo == hi {
            return;
        }
        // SAFETY: as in `read_row_rgb565` — every pixel `x + lo .. x + hi` of
        // row `y` is inside the pixel store. Plain stores (Normal memory, see
        // there); the cache clean in `flush_rect` is an `asm!` block without
        // `nomem`, so the compiler completes these stores before it.
        let row = unsafe {
            fb.pixels().add(y as usize * fb.stride_px() as usize + (x as i64 + lo as i64) as usize)
        };
        for (i, &word) in src[lo..hi].iter().enumerate() {
            // SAFETY: `i < hi - lo`, inside the row segment checked above.
            unsafe { row.add(i).write(word_to_device(word)) };
        }
    }

    fn flush_rect(&self, x0: i16, y0: i16, x1: i16, y1: i16) {
        let fb = active_fb();
        #[cfg(feature = "raster-prof")] let _prof = crate::raster_prof::flush_rect();
        let (w, h) = (fb.width(), fb.height());
        if w == 0 || h == 0 {
            return;
        }
        let cx0 = x0.max(0) as u32;
        let cy0 = y0.max(0) as u32;
        let cx1 = (x1.max(0) as u32).min(w - 1);
        let cy1 = (y1.max(0) as u32).min(h - 1);
        if cx0 > cx1 || cy0 > cy1 {
            return;
        }
        Self::clean(fb, cx0, cy0, cx1, cy1);
    }
    fn pel_to_device32(&self, pel: Pel) -> u32 {
        Self::pel_to_rgb(pel) // the pen's pixel, a 32-plane memory form's (TASK/V65)
    }
}

/// The 16-entry BitBlt logic-op table, `D' = op(S, D)` on the packed pixel
/// word — defined beside the copy kernel since TASK/V51 (its host tests check
/// the kernel against it), re-exported here for its callers.
pub use crate::raster_copy::raster_op;

/// The installed screen backend, handed to `tos-api` via the host.
pub static VDI_SCREEN: VdiScreen = VdiScreen;

/// Whether a usable framebuffer is up (geometry published). The host
/// returns the backend only when this is true.
pub fn available() -> bool {
    active_fb().width() != 0 && active_fb().height() != 0
}

/// Screen dimensions in pixels (for the VDI self-test).
pub fn dims() -> (u16, u16) {
    (active_fb().width() as u16, active_fb().height() as u16)
}

/// CPU-visible framebuffer base address (for the XBIOS screen group).
pub fn base_addr() -> u64 {
    active_fb().pixels() as u64
}

/// Bytes per scan line of the live framebuffer — the hardware pitch, which
/// may exceed `width * 4` when the display controller pads lines (the
/// VideoCore reports it via the mailbox `get pitch` tag). Feeds
/// [`tos_api::host::ScreenInfo::stride_bytes`].
pub fn stride_bytes() -> u32 {
    active_fb().stride_px() * 4
}

/// Byte size of **one** screen (`stride_bytes * height`).
/// Feeds [`tos_api::host::ScreenInfo::size_bytes`].
pub fn size_bytes() -> u32 {
    stride_bytes().saturating_mul(active_fb().height())
}

/// CPU-visible base of the whole screen memory — page 0 of the allocated
/// buffer, which is where [`mem_bytes`] bytes of screen start. Feeds
/// [`tos_api::host::ScreenInfo::mem_base`].
pub fn mem_base_addr() -> u64 {
    active_fb().mem_base() as u64
}

/// Byte size of the whole screen memory: [`size_bytes`] × the number of
/// screen pages the display holds. This is the span the XBIOS screen group
/// publishes into a process that draws into the screen itself, so a program
/// handed `Logbase()` can reach the page it draws into *and* the page it
/// flips to. Feeds [`tos_api::host::ScreenInfo::mem_bytes`].
pub fn mem_bytes() -> u32 {
    size_bytes().saturating_mul(active_fb().pages())
}

/// CPU-visible base of the screen the display engine is currently scanning
/// out (EmuTOS `physbase()`, read back from the hardware rather than from a
/// shadow). Feeds [`tos_api::host::ScreenInfo::phys_base`].
pub fn scanout_addr() -> u64 {
    active_fb().scanout_base()
}

/// Move the **logical** screen — where drawing goes (EmuTOS `v_bas_ad`) — to
/// the screen page starting at CPU-visible address `va`. `false` if that is
/// not the base of a page of this display's screen memory, in which case
/// nothing moved.
pub fn set_draw_base(va: u64) -> bool {
    active_fb().set_draw_base(va)
}

/// Move the **physical** screen — what the display engine scans out (EmuTOS
/// `setphys`) — to the screen page starting at CPU-visible address `va`.
/// `false` if the hardware cannot show that address, in which case the
/// scan-out is untouched.
pub fn set_scanout_base(va: u64) -> bool {
    active_fb().set_scanout_base(va)
}

/// The pixel store of `fb` as a raster-kernel target (TASK/V49).
#[inline]
fn kernel_surface(fb: &dyn Framebuffer) -> raster_kernel::Surface {
    raster_kernel::Surface { base: fb.pixels(), stride_px: fb.stride_px() as usize }
}

/// The inclusive device rectangle `[x0..=x1] x [y0..=y1]` that
/// [`ClipRect::clamp_to`] returned as a raster-kernel area (TASK/V49).
///
/// `clamp_to` puts all four inside `[0, width) x [0, height)` with
/// `x0 <= x1`, `y0 <= y1`; that rectangle lies in the `height * stride_px`
/// pixel store, and the single IRQ-off VDI trap path is the only writer —
/// the `# Safety` contract of the [`raster_kernel`] fills.
#[inline]
fn kernel_area(x0: i32, y0: i32, x1: i32, y1: i32) -> raster_kernel::Area {
    raster_kernel::Area { x: x0 as usize, y: y0 as usize, w: (x1 - x0 + 1) as usize, h: (y1 - y0 + 1) as usize }
}

/// Set the VDI device depth (`v_planes`, [`PLANES`]) for the rest of the boot
/// (TASK/V62, ADR-038 point 2): `planes` is 16 or 32, decided from the boot
/// arguments by [`crate::bootargs::vdi_planes`]. Called once by
/// `kernel_main_rust` before `init_framebuffer`, so no
/// [`RasterBackend::planes`] answer is read before it. Only the answers follow
/// the setting in V62; the device pixel stays the 16-bit word of ADR-024 until
/// TASK/V63-V67.
pub fn set_planes(planes: u16) {
    debug_assert!(
        planes == crate::bootargs::VDI_PLANES_DEFAULT || planes == crate::bootargs::VDI_PLANES_WIDE
    );
    PLANES.store(planes, Ordering::Relaxed);
}

/// Quantise a VDI colour component (0..=1000, caller-clamped) to 8 bits
/// (0..255): `(c * 255 + 500) / 1000`, the [`vdi2fivebits`] rule with 255
/// for 31 (ADR-038 point 4; `_raster.md` P2). The 32-plane setting only.
const fn vdi2eightbits(col: u16) -> u32 {
    (col as u32 * 255 + 500) / 1000
}

/// The 32-plane pen pixel of three VDI colour components (0..=1000):
/// `0x00RRGGBB`, X = 0 (`_raster.md` P3), as the workstation's
/// `VwkExt::pack_color32` builds it (`tos-api/src/vdi/vwk.rs`).
const fn pack888(r: u16, g: u16, b: u16) -> u32 {
    (vdi2eightbits(r) << 16) | (vdi2eightbits(g) << 8) | vdi2eightbits(b)
}

/// The [`ACTIVE_PALETTE`] entry of three VDI colour components (0..=1000)
/// at the setting's depth: [`pack888`] at 32 planes, [`pack555`] at 16.
fn pen_entry(r: u16, g: u16, b: u16) -> u32 {
    if PLANES.load(Ordering::Relaxed) == crate::bootargs::VDI_PLANES_WIDE {
        pack888(r, g, b)
    } else {
        u32::from(pack555(r, g, b))
    }
}

/// The 16-bit memory-MFDB word of an [`ACTIVE_PALETTE`] entry
/// ([`RasterBackend::pel_to_device16`]): the word itself at 16 planes; at 32
/// the pen pixel's top 5 bits per gun (a 32-plane memory form takes the pen's
/// pixel, [`RasterBackend::pel_to_device32`], TASK/V65).
fn pen_word16(entry: u32) -> u16 {
    if PLANES.load(Ordering::Relaxed) == crate::bootargs::VDI_PLANES_WIDE {
        device_to_word(entry)
    } else {
        entry as u16
    }
}

/// The device pixel of an [`ACTIVE_PALETTE`] entry: at 32 planes the entry
/// itself, the pen's `0x00RRGGBB` (V64); at 16 the word expanded by
/// [`word_to_device`] (X = 0, a pen word never has `OVERLAY_BIT`).
fn pen_pixel(entry: u32) -> u32 {
    if PLANES.load(Ordering::Relaxed) == crate::bootargs::VDI_PLANES_WIDE {
        entry
    } else {
        word_to_device(entry as u16)
    }
}
