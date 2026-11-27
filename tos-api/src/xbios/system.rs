//! XBIOS system group (Phase 11): `Random` / `Vsync`.
//! Mirrors EmuTOS `bios/xbios.c` (`random`) and `bios/screen.c` (`vsync`).
//! `Kbdvbase` lives in [`super::kbdvecs`] (KEYS02).
//!
//! Spec: `docs/api/xbios/{11-random,25-vsync}.md`.

use core::sync::atomic::{AtomicU16, AtomicU32, Ordering};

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
// Thin adapter over the PL011 UART0 (no MFP 68901 / ACIA on the Pi). The
// packed old-register return has no hardware source and is synthesised from
// software shadows (`docs/api/xbios/0f-rsconf.md` §Pi binding). The shadow
// defaults are EmuTOS's power-up values (`bios/serport.c:89,1039`): baud
// B9600 = index 1, UCR 0x88, RSR 1, TSR 1, flow NONE.

static RS_BAUD: AtomicU16 = AtomicU16::new(1); // B9600 (DEFAULT_BAUDRATE)
static RS_FLOW: AtomicU16 = AtomicU16::new(0); // FLOW_CTRL_NONE
static RS_UCR: AtomicU16 = AtomicU16::new(0x88);
static RS_RSR: AtomicU16 = AtomicU16::new(0x01);
static RS_TSR: AtomicU16 = AtomicU16::new(0x01);

/// `Rsconf` (0x0F) — configure the RS-232 port.
///
/// `x0` = `speed`, `x1` = `ctrl`, `x2` = `ucr`, `x3` = `rsr`, `x4` = `tsr`,
/// `x5` = `scr`. Contract (EmuTOS `rsconf_mfp`, `bios/serport.c:217-249`,
/// `docs/api/xbios/0f-rsconf.md`):
/// - `speed == -2` → **query**: return the current baud code, change nothing.
/// - `speed` in `0..=15` sets the baud index; `-1` keeps it.
/// - `ctrl` in `0..=3` sets the flow-control mode; `-1` keeps it.
/// - `ucr`/`rsr`/`tsr` each applied only when `>= 0` (stored masked to a
///   byte); `scr` is accepted but neither stored nor returned (EmuTOS omits
///   it, `:229`).
/// - otherwise return the **old** packed `(ucr << 24) | (rsr << 16) |
///   (tsr << 8)` (low byte 0), zero-extended into `x0`.
pub fn rsconf(args: &TrapArgs) -> i64 {
    let speed = args.arg_i16(0);
    let ctrl = args.arg_i16(1);
    let ucr = args.arg_i16(2);
    let rsr = args.arg_i16(3);
    let tsr = args.arg_i16(4);
    // arg5 = scr: ignored (excluded from the return, `serport.c:229`).

    if speed == -2 {
        return RS_BAUD.load(Ordering::Relaxed) as i64;
    }

    let old = ((RS_UCR.load(Ordering::Relaxed) as u32) << 24)
        | ((RS_RSR.load(Ordering::Relaxed) as u32) << 16)
        | ((RS_TSR.load(Ordering::Relaxed) as u32) << 8);

    if (0..=15).contains(&speed) {
        RS_BAUD.store(speed as u16, Ordering::Relaxed);
    }
    if (0..=3).contains(&ctrl) {
        RS_FLOW.store(ctrl as u16, Ordering::Relaxed);
    }
    if ucr >= 0 {
        RS_UCR.store((ucr as u16) & 0xFF, Ordering::Relaxed);
    }
    if rsr >= 0 {
        RS_RSR.store((rsr as u16) & 0xFF, Ordering::Relaxed);
    }
    if tsr >= 0 {
        RS_TSR.store((tsr as u16) & 0xFF, Ordering::Relaxed);
    }
    // ULONG return, zero-extended into x0.
    old as i64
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
