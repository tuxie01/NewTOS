//! XBIOS system group (Phase 11): `Random` / `Vsync`.
//! Mirrors EmuTOS `bios/xbios.c` (`random`) and `bios/screen.c` (`vsync`).
//! `Kbdvbase` lives in [`super::kbdvecs`] (KEYS02).
//!
//! Spec: `docs/api/xbios/{11-random,25-vsync}.md`.

use core::sync::atomic::{AtomicU16, AtomicU32, AtomicU8, Ordering};

use crate::bdos::process::hooks::{self, IkbdPath};
use crate::host;
use crate::trap::TrapArgs;

/// `Random` (0x11) — 24-bit pseudo-random via the EmuTOS LCG, EmuTOS
/// `random()` (`bios/xbios.c:421-430`). Every call that finds the state 0
/// (the first call, and any later one after the LCG stepped onto 0) seeds it
/// from the 200 Hz counter `_hz_200` as `(hz_200 << 16) + hz_200`; the
/// kernel counter [`crate::bios::tick::hz_200`] is the value the caller's
/// `$4BA` cell is published from, and it cannot move during the call (the
/// SVC handler runs with IRQs masked). A seed of 0 is kept, as in EmuTOS
/// (no substitution). Then `rseed = rseed * 3141592621 + 1`, result
/// `(rseed >> 8) & 0xFFFFFF`, bits 24-63 zero. One call is
/// [`random_step`]; the state is this function's own static.
/// Spec: `docs/api/xbios/11-random.md` (XBIOS11).
pub fn random() -> i64 {
    static RSEED: AtomicU32 = AtomicU32::new(0);
    let (s, value) = random_step(RSEED.load(Ordering::Relaxed), crate::bios::tick::hz_200());
    RSEED.store(s, Ordering::Relaxed);
    value
}

/// `Vsync` (0x25) — block until the next frame. Spins on the host frame
/// clock (~60 Hz, derived from the hardware timer); ±1 frame accuracy.
pub fn vsync() -> i64 {
    let Some(h) = host::host() else { return 0 };
    let a = h.frame_clock();
    while h.frame_clock() == a {
        core::hint::spin_loop();
    }
    crate::bios::tick::publish_frames_running(); // BIOS20: `Vsync(); x = *_frclock;` sees the new frame, `bios/screen.c:1217-1218`
    0
}

/// `Blitmode` (0x40) — get/set the BLiTTER mode, returning the status
/// word. The Pi/BCM2711 has no Atari BLiTTER, so the contract answer is
/// `0x0000` (bit 1 = "present" clear → absent), for both the `-1` query
/// and any set request — there is nothing to enable. This is a real
/// status value, not an error: a blitter-presence probe correctly sees
/// "absent" and falls back to CPU/VideoCore blits.
///
/// Spec: `docs/api/xbios/40-blitmode.md` §"Pi / BCM2711 binding";
/// `docs/HARDWARE-PROFILE.md` §3.9.
pub fn blitmode() -> i64 {
    0x0000
}

/// `Scrdmp` (0x14) — EmuTOS `scrdmp` (`bios/xbios.c:490-494`): `dump_vec`, then
/// `dumpflg = -1`; `void` (→ 0). `dump_vec` is not called (ADR-031; EmuTOS' default
/// is `just_rts`, the Pi has no printer). `dumpflg` is set in the calling process's
/// page 0, through its kernel alias as `bios::tick` does; no process, no page 0.
/// Spec: `docs/api/xbios/14-scrdmp.md` (VDI-TEXT-011, TASK/V34).
pub fn scrdmp() -> i64 {
    if let Some(page0) = crate::bdos::process::current_page0_kva() {
        let cell = page0.wrapping_add(DUMPFLG_ADDR) as *mut [u8; 2];
        // SAFETY: the running slot's static 4-KiB page 0; `$4EE..$4F0` lies inside it.
        unsafe { cell.write_unaligned((-1i16).to_le_bytes()) };
    }
    0
}

/// `Midiws(cnt, ptr)` (0x0C) — send `cnt + 1` bytes (`cnt` an unsigned
/// WORD, so 1..65536 bytes) from `ptr` to the MIDI port: `Bconout(3, byte)`
/// of the **MIDI entry of the device table** once per byte, results ignored,
/// `void` → 0 — the shape of EmuTOS `midiws()` (`bios/midi.c:104-110`,
/// `bconout3(3, *ptr++)` while `cnt--`).
///
/// The entry is the MIDI port of the reference machine
/// ([`crate::bios::chardev::MidiPort`], BIOS04): each byte is accepted and
/// discarded (no MIDI transmitter on the Pi) and the call returns at once.
/// EmuTOS' `bconout3` first waits for `bcostat3` (`bios/midi.c:86-87`); the
/// entry is always ready, so there is nothing to wait for. A MIDI driver
/// (`TASK/IO01.md`) replaces only the entry. Each byte is read from `ptr` in
/// the caller's space before the device call; an unreadable byte ends the
/// call as a user-pointer fault (ARCH03 3a, [`crate::uaccess::FAULTED`]).
///
/// Spec: `docs/api/xbios/0c-midiws.md` (FS11 / IO01 note).
pub fn midiws(args: &TrapArgs) -> i64 {
    let count = args.arg_u16(0) as u64 + 1;
    let ptr = args.arg_u64(1);
    for i in 0..count {
        let Ok(b) = args.space.get_u8(ptr + i) else {
            return crate::uaccess::FAULTED as i64;
        };
        let _ = crate::bios::chardev::bconout_handle(crate::bios::chardev::DEV_MIDI, b);
    }
    0
}

// ── YM2149 PSG group (0x1C/0x1D/0x1E/0x20) ────────────────────────────────
//
// The Pi/BCM2711 has no Yamaha YM2149, and NewTOS models none. The four
// calls act on the call-level register image of `super::psg` (TASK/SND06,
// ADR-012 amendment 2026-11-27): sixteen register bytes, the `Dosound` script
// pointer and the 50 Hz interpreter, with the oracle's answers; no chip tone
// is rendered. These take the trap's WORD and pointer arguments. Spec:
// `docs/api/xbios/_psg-group.md`.

/// `Giaccess(data, reg)` (0x1C) — the register byte read back, zero-extended.
pub fn giaccess(args: &TrapArgs) -> i64 {
    super::psg::giaccess(args.arg_u16(0), args.arg_u16(1))
}

/// `Offgibit(mask)` (0x1D) — port A `&= mask` (`void` → 0).
pub fn offgibit(args: &TrapArgs) -> i64 {
    super::psg::offgibit(args.arg_u16(0))
}

/// `Ongibit(mask)` (0x1E) — port A `|= mask` (`void` → 0).
pub fn ongibit(args: &TrapArgs) -> i64 {
    super::psg::ongibit(args.arg_u16(0))
}

/// `Dosound(table)` (0x20) — the previous script position; `table` is
/// installed unless it is the query (spec §3.3, SND06 O3).
pub fn dosound(args: &TrapArgs) -> i64 {
    super::psg::dosound(args.arg_u64(0))
}

/// `Ikbdws` (0x19) — write `cnt + 1` bytes to the IKBD controller.
///
/// The Pi has no IKBD 6301 / ACIA data register: the keyboard and mouse
/// arrive as USB-HID reports, so the raw IKBD command string has no wire to
/// reach and no ACIA to poll. As with `Midiws` (no transport → bytes
/// dropped; EmuTOS' `ikbdws` calls `ikbd_writeb` directly, not the BIOS
/// IKBD entry, `bios/ikbd.c:948-955`), this is the contract's documented
/// `void` no-op (→ 0), not the
/// generic function-number catch-all. A full implementation would *parse*
/// the IKBD command bytes and re-apply them to the USB→IKBD translator; that
/// interpreter does not exist (user decision 2026-10-30, TASK/XBIOS04
/// option 1, `docs/COMPATIBILITY.md` "IKBD commands"): no mode changes, no
/// response packets. Never silent (ADR-031): the first IKBD bytes of a
/// process, through here or `Bconout(4)`, write one warning.
pub fn ikbdws() -> i64 {
    hooks::note_ikbd_ignored(IkbdPath::Ikbdws);
    0
}

// ── Kbrate (0x23) — keyboard auto-repeat timing ───────────────────────────

/// Power-up auto-repeat defaults (`include/sysconf.h:68-69`):
/// `KB_INITIAL = 15` (~300 ms), `KB_REPEAT = 2` (~40 ms).
const KB_INITIAL: u16 = 15;
const KB_REPEAT: u16 = 2;

/// Packed auto-repeat shadow: high byte = initial delay, low byte = repeat
/// interval (both in ~20 ms units). Default `(15 << 8) | 2 = 0x0F02`.
static KB_RATE: AtomicU16 = AtomicU16::new((KB_INITIAL << 8) | KB_REPEAT);

/// `Kbrate` (0x23) — get and/or set the keyboard auto-repeat timing.
///
/// `x0` = `initial`, `x1` = `repeat`. Returns the packed **previous** value
/// `(old_initial << 8) | old_repeat` (WORD, sign-extended). Each parameter
/// `< 0` is a query that leaves that field unchanged; a value `>= 0` is
/// stored masked to a byte (`& 0xFF`). Matches EmuTOS `bios/ikbd.c:439`.
///
/// The two byte fields are a pure software shadow — there is no IKBD 6301 on
/// the Pi. This function's own contract (get/set the two settings + the
/// packed old return) is complete and byte-identical to EmuTOS's `kbrate`,
/// which likewise only reads/writes the two globals; the auto-repeat
/// *effect* is produced by the key-repeat handler (`kernel::key_repeat`,
/// driven from `kernel::ikbd::poll_repeat`), which reads the same two fields
/// through [`kb_rate`] (`docs/api/xbios/23-kbrate.md` §Pi binding).
pub fn kbrate(args: &TrapArgs) -> i64 {
    let initial = args.arg_i16(0);
    let repeat = args.arg_i16(1);
    let old = KB_RATE.load(Ordering::Relaxed);
    let mut new = old;
    if initial >= 0 {
        new = (new & 0x00FF) | (((initial as u16) & 0xFF) << 8);
    }
    if repeat >= 0 {
        new = (new & 0xFF00) | ((repeat as u16) & 0xFF);
    }
    if new != old {
        KB_RATE.store(new, Ordering::Relaxed);
    }
    // WORD return, sign-extended into x0.
    old as i16 as i64
}

/// The current auto-repeat timing `(initial, repeat)`, both in 20 ms units —
/// EmuTOS' `kb_initial` / `kb_repeat` (`bios/ikbd.c:425-426`) as last set by
/// [`kbrate`]. Read by the key-repeat handler: `initial` at each key make
/// (`bios/ikbd.c:891`), `repeat` at each repeat (`:527`).
pub fn kb_rate() -> (u8, u8) {
    let v = KB_RATE.load(Ordering::Relaxed);
    ((v >> 8) as u8, v as u8)
}

// ── Setprt (0x21) — desktop printer configuration word ────────────────────

/// Desktop printer configuration word (`bios/parport.c:36,118`). Pure
/// software; default 0 (output via parallel port).
static PRINTER_CONFIG: AtomicU16 = AtomicU16::new(0);

/// `Setprt` (0x21) — set/get the desktop printer configuration word.
///
/// `x0` = `config`. Returns the **previous** config word (WORD,
/// sign-extended); `config == -1` is the query (leaves the word unchanged),
/// any other value is stored. Matches EmuTOS `bios/parport.c:49-57`.
///
/// This is a **pure software** config-word getter/setter — only the separate
/// `prnout` output path touches the actual printer port, so the config word
/// itself is independent of any printer hardware. Honouring the store+return
/// contract (rather than the function-number catch-all) means an
/// `old = Setprt(cfg); …; Setprt(old)` save/restore round-trips correctly,
/// exactly the same shadow convention as `Rsconf`/`Kbrate`/`Cursconf`.
pub fn setprt(args: &TrapArgs) -> i64 {
    let config = args.arg_i16(0);
    let old = PRINTER_CONFIG.load(Ordering::Relaxed);
    if config != -1 {
        PRINTER_CONFIG.store(config as u16, Ordering::Relaxed);
    }
    // WORD return, sign-extended into x0.
    old as i16 as i64
}

// ── Rsconf (0x0F) — RS-232 configuration ──────────────────────────────────
//
// Thin adapter over the PL011 UART0 (no MFP 68901 on the Pi) on the TT/MFP
// profile (XBIOS06, owner 2026-10-30, option (a); `Bconmap` device 6). Baud
// rate and flow control live in the record `Iorec(0)` returns, as on EmuTOS
// ([`super::iorec::with_aux_line`]); the packed return comes from a software
// image of the three MFP registers, starting as `init_serport`'s
// `Rsconf(B9600, 0, 0x88, 1, 1, 0)` leaves the TT's MFP (`bios/serport.c:1066`).
// The Falcon (SCC B) answer is an ACCEPTED difference (`docs/COMPATIBILITY.md`).

static RS_UCR: AtomicU8 = AtomicU8::new(0x88);
static RS_RSR: AtomicU8 = AtomicU8::new(0x01);
static RS_TSR: AtomicU8 = AtomicU8::new(0x01 | TSR_BUFFER_EMPTY);
/// MFP TSR bit 7, "buffer empty": read 1 by the oracle tt after every write
/// (`measurements/measurement-2026-10-30-xbios06-rsprobe/RUNINFO.TXT`, answer 1).
const TSR_BUFFER_EMPTY: u8 = 0x80;

/// `Rsconf` (0x0F): `x0` = `speed`, `x1` = `ctrl`, `x2` = `ucr`, `x3` =
/// `rsr`, `x4` = `tsr`, `x5` = `scr`; EmuTOS `rsconf_mfp`
/// (`bios/serport.c:217-249`, `docs/api/xbios/0f-rsconf.md`). `speed == -2`
/// returns the record's `baudrate` (a `UBYTE`). Else `speed` 0..=15 and
/// `ctrl` 0..=3 go to the record's `baudrate`/`flowctrl`, `ucr`/`rsr >= 0`
/// are stored as their low byte, `tsr >= 0` as `(tsr & 0xFF) | 0x80`, `scr`
/// is dropped (`:229`), and the old `(ucr << 24) | (rsr << 16) | (tsr << 8)`
/// comes back as a `ULONG` sign-extended into `x0` (`tos-api/src/trap.rs:6@TrapArgs`).
pub fn rsconf(args: &TrapArgs) -> i64 {
    super::iorec::with_aux_line(|line| rsconf_on([&RS_UCR, &RS_RSR, &RS_TSR], line, args))
}

/// One `Rsconf` on the register image `[ucr, rsr, tsr]` and device 0's
/// record `line` (IRQs masked by [`super::iorec::with_aux_line`]).
fn rsconf_on(regs: [&AtomicU8; 3], line: &super::iorec::AuxLine, args: &TrapArgs) -> i64 {
    let [ucr_reg, rsr_reg, tsr_reg] = regs;
    let (speed, ctrl) = (args.arg_i16(0), args.arg_i16(1));
    let (ucr, rsr, tsr) = (args.arg_i16(2), args.arg_i16(3), args.arg_i16(4));
    // arg5 = scr: ignored (excluded from the return, `serport.c:229`).
    if speed == -2 {
        return i64::from(line.baudrate());
    }

    let load = |r: &AtomicU8| r.load(Ordering::Relaxed);
    // (ucr << 24) | (rsr << 16) | (tsr << 8), read before any write.
    let old = u32::from_be_bytes([load(ucr_reg), load(rsr_reg), load(tsr_reg), 0]);
    if (0..=15).contains(&speed) {
        line.set_baudrate(speed as u8);
    }
    if (0..=3).contains(&ctrl) {
        line.set_flowctrl(ctrl as u8);
    }
    if ucr >= 0 {
        ucr_reg.store(ucr as u8, Ordering::Relaxed);
    }
    if rsr >= 0 {
        rsr_reg.store(rsr as u8, Ordering::Relaxed);
    }
    if tsr >= 0 {
        tsr_reg.store(tsr as u8 | TSR_BUFFER_EMPTY, Ordering::Relaxed);
    }
    // ULONG return, sign-extended into x0 (the m68k `d0` read as a LONG).
    i64::from(old as i32)
}

/// `dumpflg` (`$4EE`), the screen-dump flag: a `WORD` in the system-variable area
/// of each process's page 0 (`references/emutos/tosvars.ld:87`; the loader seeds
/// `-1`, `bios/bios.c:357`). Written by [`scrdmp`].
pub const DUMPFLG_ADDR: usize = 0x4EE;

/// One `Random` call on the state `rseed` with the 200 Hz counter at `hz`:
/// the new state and the result. A seed that comes out 0 stays 0 (EmuTOS has
/// no substitution): that call gives state 1 and result 0.
fn random_step(rseed: u32, hz: u32) -> (u32, i64) {
    let mut s = rseed;
    if s == 0 {
        // EmuTOS: rseed = hz_200 << 16; rseed += hz_200; (ULONG arithmetic).
        s = (hz << 16).wrapping_add(hz);
    }
    // EmuTOS: rseed = rseed * 3141592621 + 1; return (rseed >> 8) & 0xFFFFFF.
    s = s.wrapping_mul(3_141_592_621).wrapping_add(1);
    (s, i64::from((s >> 8) & 0x00FF_FFFF))
}

#[cfg(test)]
mod tests {
    //! `Random` against `docs/api/xbios/11-random.md`, "Required behaviour"
    //! (XBIOS11): seed from the 200 Hz counter, no zero-seed substitution, a
    //! re-seed on every zero state, the 24-bit result.
    use super::random_step;

    const MUL: u32 = 3_141_592_621;

    /// The EmuTOS step without the seeding: `s * 3141592621 + 1`.
    fn lcg(s: u32) -> u32 {
        s.wrapping_mul(MUL).wrapping_add(1)
    }

    #[test]
    fn zero_state_seeds_from_the_counter() {
        let hz: u32 = 3024;
        let seed = (hz << 16) + hz;
        let (s, r) = random_step(0, hz);
        assert_eq!(s, lcg(seed));
        assert_eq!(r, i64::from((lcg(seed) >> 8) & 0xFF_FFFF));
        // Measured on the oracle (EmuTOS, Hatari TT): hz_200 2573 at the
        // first Random() gave 7d9272
        // (measurements/measurement-2026-10-28-xbios-system-audit/runs/SEED-EMUTOS-tt/XSSEED.LOG).
        assert_eq!(random_step(0, 2573).1, 0x7D_9272);
    }

    #[test]
    fn seed_wraps_in_32_bits() {
        // `hz_200 << 16` drops the high half, `+ hz_200` wraps (ULONG rseed).
        // 0x0001_FFFF << 16 = 0xFFFF_0000; + 0x0001_FFFF = 0x1_0000_FFFF -> 0x0000_FFFF.
        assert_eq!(random_step(0, 0x0001_FFFF).0, lcg(0x0000_FFFF));
    }

    #[test]
    fn zero_seed_is_kept() {
        // hz_200 == 0 gives seed 0; EmuTOS goes on with 0: state 1, result 0.
        assert_eq!(random_step(0, 0), (1, 0));
        // The next call steps from 1, the counter is not read.
        assert_eq!(random_step(1, 0x1234).0, lcg(1));
        assert_eq!(random_step(1, 0x1234).1, i64::from((lcg(1) >> 8) & 0xFF_FFFF));
    }

    #[test]
    fn non_zero_state_ignores_the_counter() {
        let s0 = 0xDEAD_BEEF;
        assert_eq!(random_step(s0, 1), random_step(s0, 0xFFFF_FFFF));
        assert_eq!(random_step(s0, 7).0, lcg(s0));
    }

    #[test]
    fn a_state_stepped_onto_zero_is_reseeded() {
        // The one state p with p * MUL + 1 == 0 (mod 2^32): p = -1 * MUL^-1.
        // MUL is odd, so its inverse exists; Newton: x <- x * (2 - MUL * x).
        let mut inv: u32 = MUL;
        for _ in 0..5 {
            inv = inv.wrapping_mul(2u32.wrapping_sub(MUL.wrapping_mul(inv)));
        }
        assert_eq!(MUL.wrapping_mul(inv), 1);
        let p = u32::MAX.wrapping_mul(inv);
        let (s, r) = random_step(p, 100);
        assert_eq!((s, r), (0, 0), "the LCG steps onto state 0");
        // The next call finds 0 and seeds from the counter of *that* call.
        let hz: u32 = 4321;
        assert_eq!(random_step(s, hz), random_step(0, hz));
        assert_eq!(random_step(s, hz).0, lcg((hz << 16) + hz));
    }

    #[test]
    fn result_is_the_middle_24_bits() {
        let mut s = 0;
        for i in 0..10_000u32 {
            let (n, r) = random_step(s, i);
            assert!((0..=0xFF_FFFF).contains(&r), "bits 24-31 (and 32-63) zero: {r:#x}");
            assert_eq!(r, i64::from((n >> 8) & 0xFF_FFFF));
            s = n;
        }
    }
}

#[cfg(test)]
mod rsconf_tests {
    //! `Rsconf` against `docs/api/xbios/0f-rsconf.md` (XBIOS06 decision):
    //! the oracle tt column of the rsprobe run
    //! (`measurements/measurement-2026-10-30-xbios06-rsprobe/RUNINFO.TXT`),
    //! line by line, on a local register image and a local device-0 record.
    use core::sync::atomic::{AtomicU8, Ordering};

    use super::{rsconf_on, RS_RSR, RS_TSR, RS_UCR};
    use crate::trap::TrapArgs;
    use crate::xbios::iorec::{AuxLine, EXT_IOREC_SIZE, OFF_BAUDRATE, OFF_FLOWCTRL};

    /// A register image `[ucr, rsr, tsr]`.
    type Mfp = [AtomicU8; 3];

    /// A copy of the kernel's image as it starts (no host test calls the
    /// global `rsconf`, so the statics hold their power-up values).
    fn power_up() -> Mfp {
        [&RS_UCR, &RS_RSR, &RS_TSR].map(|r| AtomicU8::new(r.load(Ordering::Relaxed)))
    }

    /// Device 0's record after `init_serport` (`bios/serport.c:86-89`):
    /// the line bytes `1, 0, 0x88, 0xFF, 0xEA` from `baudrate` on.
    #[repr(C, align(8))]
    struct Record([u8; EXT_IOREC_SIZE]);

    fn record() -> Box<Record> {
        let mut r = Box::new(Record([0; EXT_IOREC_SIZE]));
        r.0[OFF_BAUDRATE..OFF_BAUDRATE + 5].copy_from_slice(&[1, 0, 0x88, 0xFF, 0xEA]);
        r
    }

    /// `Rsconf(speed, ctrl, ucr, rsr, tsr, scr)` on `mfp` and `rec`.
    fn call(mfp: &Mfp, rec: &mut Record, a: [i16; 6]) -> i64 {
        let line = AuxLine { base: rec.0.as_mut_ptr() };
        let r = a.map(|v| v as i64 as u64);
        let args = TrapArgs::kernel([r[0], r[1], r[2], r[3], r[4], r[5], 0, 0], 0x0F, 14);
        rsconf_on([&mfp[0], &mfp[1], &mfp[2]], &line, &args)
    }

    /// `Rsconf(-1 x6)`, the probe's `g` column.
    fn g(mfp: &Mfp, rec: &mut Record) -> i64 {
        call(mfp, rec, [-1; 6])
    }

    /// `Rsconf(-2, ..)`, the probe's `q` column.
    fn q(mfp: &Mfp, rec: &mut Record) -> i64 {
        call(mfp, rec, [-2, -1, -1, -1, -1, -1])
    }

    /// The upper half `ffffffff` with the low 32 bits `lo` (bit 31 set).
    const fn neg(lo: u32) -> i64 {
        lo as i32 as i64
    }

    #[test]
    fn power_up_answer_is_the_tt_mfp_image_sign_extended() {
        let (mfp, mut rec) = (power_up(), record());
        assert_eq!(g(&mfp, &mut rec), neg(0x8801_8100), "P00");
        assert_eq!(g(&mfp, &mut rec) as u64, 0xFFFF_FFFF_8801_8100, "bios-r1 105, xbios-chardev-r1 31");
        assert_eq!(q(&mfp, &mut rec), 1, "B9600 from the record");
        assert_eq!(rec.0[OFF_BAUDRATE..OFF_BAUDRATE + 5], [1, 0, 0x88, 0xFF, 0xEA], "-1/-2 write nothing");
    }

    #[test]
    fn a_tsr_write_reads_back_with_bit_7_set() {
        let (mfp, mut rec) = (power_up(), record());
        let t = |tsr: i16| [-1, -1, -1, -1, tsr, -1];
        assert_eq!(call(&mfp, &mut rec, t(0x00)), neg(0x8801_8100), "S19 ret");
        assert_eq!(g(&mfp, &mut rec), neg(0x8801_8000), "S19 g");
        assert_eq!(call(&mfp, &mut rec, t(0x81)), neg(0x8801_8000), "S19r ret");
        assert_eq!(g(&mfp, &mut rec), neg(0x8801_8100), "S19r g");
        assert_eq!(call(&mfp, &mut rec, t(0x08)), neg(0x8801_8100), "S20 ret");
        assert_eq!(g(&mfp, &mut rec), neg(0x8801_8800), "S20 g");
        assert_eq!(call(&mfp, &mut rec, t(0x81)), neg(0x8801_8800), "S20r ret");
        assert_eq!(g(&mfp, &mut rec), neg(0x8801_8100), "S20r g");
        assert_eq!(call(&mfp, &mut rec, t(0xFF)), neg(0x8801_8100), "S21 ret");
        assert_eq!(g(&mfp, &mut rec), neg(0x8801_FF00), "S21 g");
        assert_eq!(call(&mfp, &mut rec, t(0x81)), neg(0x8801_FF00), "S21r ret");
        assert_eq!(g(&mfp, &mut rec), neg(0x8801_8100), "S21r g");
        assert_eq!(call(&mfp, &mut rec, t(0x0108)), neg(0x8801_8100), "only the low byte");
        assert_eq!(g(&mfp, &mut rec), neg(0x8801_8800));
        assert_eq!(rec.0[OFF_BAUDRATE..OFF_BAUDRATE + 5], [1, 0, 0x88, 0xFF, 0xEA], "record untouched");
    }

    #[test]
    fn baud_and_flow_go_to_the_record_in_range_only() {
        let (mfp, mut rec) = (power_up(), record());
        let b = |baud: i16| [baud, -1, -1, -1, -1, -1];
        for (line, baud, ib) in
            [("P01", 0, 0), ("P02", 1, 1), ("P03", 4, 4), ("P04", 15, 15), ("P05", 16, 15), ("P06", -3, 15)]
        {
            assert_eq!(call(&mfp, &mut rec, b(baud)), neg(0x8801_8100), "{line} ret");
            assert_eq!(rec.0[OFF_BAUDRATE], ib, "{line} ib");
            assert_eq!(q(&mfp, &mut rec), i64::from(ib), "{line} q");
        }
        let f = |flow: i16| [-1, flow, -1, -1, -1, -1];
        for (line, flow, fc) in
            [("P07", 0, 0), ("P08", 1, 1), ("P09", 2, 2), ("P10", 3, 3), ("P11a", 4, 3), ("P11b", -2, 3)]
        {
            assert_eq!(call(&mfp, &mut rec, f(flow)), neg(0x8801_8100), "{line} ret");
            assert_eq!(rec.0[OFF_FLOWCTRL], fc, "{line} if");
            assert_eq!(rec.0[OFF_BAUDRATE], 15, "{line} ib kept");
        }
        assert_eq!(rec.0[OFF_BAUDRATE + 2..OFF_BAUDRATE + 5], [0x88, 0xFF, 0xEA], "ucr/datamask/wr5 kept");
    }

    #[test]
    fn ucr_writes_keep_the_record_and_sign_follow_bit_31() {
        let (mfp, mut rec) = (power_up(), record());
        assert_eq!(call(&mfp, &mut rec, [4, 2, 0x98, -1, -1, -1]), neg(0x8801_8100), "P12 ret");
        assert_eq!(g(&mfp, &mut rec), neg(0x9801_8100), "P12 g");
        assert_eq!(call(&mfp, &mut rec, [-1, -1, 0x28, -1, -1, -1]), neg(0x9801_8100), "P13 ret");
        assert_eq!(g(&mfp, &mut rec), 0x2801_8100, "P13 g: bit 31 clear, upper half 0");
        assert_eq!(call(&mfp, &mut rec, [-1, -1, 0x48, -1, -1, -1]), 0x2801_8100, "P14 ret");
        assert_eq!(call(&mfp, &mut rec, [-1, -1, 0x68, -1, -1, -1]), 0x4801_8100, "P15 ret");
        assert_eq!(g(&mfp, &mut rec), 0x6801_8100, "P15 g");
        assert_eq!(rec.0[OFF_BAUDRATE..OFF_BAUDRATE + 5], [4, 2, 0x88, 0xFF, 0xEA], "P12-P15 record");
    }

    #[test]
    fn the_query_answers_from_the_record_and_a_restore_writes_it() {
        let (mfp, mut rec) = (power_up(), record());
        call(&mfp, &mut rec, [4, 2, 0x68, -1, -1, -1]);
        rec.0[OFF_BAUDRATE] = 7; // P16: the program's own write
        assert_eq!(q(&mfp, &mut rec), 7, "P16");
        assert_eq!(g(&mfp, &mut rec), 0x6801_8100, "P16 g");
        assert_eq!(call(&mfp, &mut rec, [1, 0, 0x88, 0x01, 0x81, 0]), 0x6801_8100, "P17 ret");
        assert_eq!(g(&mfp, &mut rec), neg(0x8801_8100), "P17 g = Z01");
        assert_eq!(rec.0[OFF_BAUDRATE..OFF_BAUDRATE + 5], [1, 0, 0x88, 0xFF, 0xEA], "P18: no restore needed");
        rec.0[OFF_BAUDRATE] = 0xFF;
        assert_eq!(q(&mfp, &mut rec), 0xFF, "the UBYTE is zero-extended");
    }
}
