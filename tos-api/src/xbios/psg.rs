//! The YM2149 PSG calls at the call level — `Giaccess` (0x1C), `Offgibit`
//! (0x1D), `Ongibit` (0x1E), `Dosound` (0x20) — the 50 Hz script
//! interpreter, and the bell and the key click (TASK/SND06, options A + E).
//!
//! Spec: `docs/api/xbios/_psg-group.md`; ADR-012 amendment 2026-11-27
//! (`docs/MEMORY.md`); EmuTOS `references/emutos/bios/sound.c:69-268`.
//!
//! **A register image, not a chip.** The Pi has no YM2149 and NewTOS does not
//! model one (the `CLAUDE.md` non-goal; nothing at `$FFFF8800`). What a
//! program observes through the four calls is kept here: sixteen register
//! bytes, the `Dosound` script pointer, its delay counter and the ramp value
//! `sndtmp` (`sound.c:49-51`), with the semantics of `sound.c:94-213`. The
//! chip's own share of that behaviour — the reset values, which bits a
//! register keeps, what a write returns, register numbers 16..0x7F in a
//! script — is what the permanent probe `tosdump/probes/psprobe.c` measured
//! on the pinned oracle (Hatari 2.6.1's chip model;
//! `measurements/measurement-2026-11-27-snd06/RUNINFO.TXT`). **No tone is
//! rendered** from the image (amendment point 2): a register or a script is
//! state only, and `_SND` keeps `SND_PSG` clear.
//!
//! **The interpreter** (`sndirq`, `sound.c:163-213`) runs once per 50 Hz step
//! from the kernel's 200 Hz tick ([`tick`]), on the multiples of 4 of
//! `_hz_200` as EmuTOS' Timer C sieve (`references/emutos/bios/vectors.S:521`);
//! a late interrupt credits the steps it missed, up to [`MAX_STEPS_PER_TICK`]
//! (SND06 O7). It reads the program's table **in place** (O1), byte by byte,
//! through the kernel alias of the BDOS pools; a byte outside both pools ends
//! the script, and one step reads at most [`STEP_READ_MAX`] bytes (O2).
//!
//! **The bell and the click** ([`bell`], [`keyclick`]) install EmuTOS' two
//! built-in scripts into the interpreter, as `do_bell`/`do_keyclick` do
//! (`sound.c:256-268`; O8), and start a native tone in the sound backend
//! ([`crate::xbios::sound::tone`]). The scripts lie in a page of their own,
//! published read-only to every process (`usermem::expose`, ADR-023), so the
//! pointer `Dosound(-1)` returns while one runs is readable.
//!
//! **Concurrency.** Traps run with IRQs masked, so a call never interleaves
//! with the tick; the tick never waits for the state ([`try_with`]) and
//! credits a step it could not run at the next tick.

use core::cell::UnsafeCell;
use core::sync::atomic::{AtomicBool, AtomicU64, Ordering};

/// `Giaccess` write flag (`references/emutos/bios/sound.h:19`, `GIACCESS_WRITE`).
pub const GIACCESS_WRITE: u16 = 0x80;
/// `conterm` bit 0: the key click is on (`references/emutos/bios/ikbd.c:494-495,845,893-894`;
/// boot value 7, `:1100`). Bit 2, the bell, is `vdi::escape`'s.
pub const CONTERM_KEY_CLICK: u8 = 0x01;
/// The mixer / port-direction register (`references/emutos/bios/psg.h:35`, `PSG_MULTI`).
const PSG_MULTI: usize = 7;
/// Port A (`references/emutos/bios/psg.h:36`, `PSG_PORT_A`).
const PSG_PORT_A: usize = 14;
/// Port direction bits of register 7 (`references/emutos/bios/psg.h:26-28`, `PSG_PORT_MASK`).
const PSG_PORT_MASK: u8 = 0xC0;
/// Tone and noise bits of register 7 (`references/emutos/bios/psg.h:29-31`, `PSG_MIXER_MASK`).
const PSG_MIXER_MASK: u8 = 0x3F;

/// The bits each register keeps, as a later read returns them: measured on
/// the oracle (psprobe part B; registers 1, 3, 5, 13 keep 4 bits, 6, 8, 9, 10
/// keep 5). A write returns the written byte itself.
const KEPT: [u8; 16] = [
    0xFF, 0x0F, 0xFF, 0x0F, 0xFF, 0x0F, 0x1F, 0xFF, 0x1F, 0x1F, 0x1F, 0xFF, 0xFF, 0x0F, 0xFF, 0xFF,
];

/// Port A after boot: `0x07` from `snd_init` (`sound.c:71`, both floppies
/// deselected, side 0), bit 7 clear because `_MCH` is neither TT nor Mega STe
/// (`HAS_LAN_PORT`, `sound.c:65`; SND06 O6), `| 0x20` strobe high from
/// `parport_init` (`references/emutos/bios/parport.c:111-112`). Oracle
/// Falcon-TC: `0x27` (psprobe A01).
pub const PORT_A_BOOT: u8 = 0x27;
/// Register 7 after boot: both ports output (`sound.c:77-79`).
pub const MIXER_BOOT: u8 = 0xC0;

/// Bytes one interpreter step may read (O2): the longest built-in script
/// is 30 bytes; a step of a well-formed script reads at most a few hundred.
/// A step that would read more ends the script (EmuTOS has no bound).
pub const STEP_READ_MAX: usize = 1024;
/// 50 Hz steps one tick runs at most when the interrupt came late (O7):
/// 320 ms of script time; older steps are dropped.
pub const MAX_STEPS_PER_TICK: u64 = 16;

/// The register image and the interpreter's state (`sound.c:49-51`).
#[derive(Clone, Copy, Debug)]
struct Psg {
    regs: [u8; 16],
    /// `sndtable`: the script's next byte, a user address; 0 = idle.
    table: u64,
    /// `snddelay`.
    delay: u8,
    /// `sndtmp`: the 0x80/0x81 ramp value, kept across scripts.
    tmp: u8,
    /// `_hz_200` at the previous [`tick`].
    last_hz: u32,
}

impl Psg {
    /// The state `snd_init` and `parport_init` leave (`sound.c:69-92`); the
    /// registers EmuTOS does not write read 0 on the oracle (psprobe A01).
    const BOOT: Psg = Psg {
        regs: [0, 0, 0, 0, 0, 0, 0, MIXER_BOOT, 0, 0, 0, 0, 0, 0, PORT_A_BOOT, 0],
        table: 0,
        delay: 0,
        tmp: 0,
        last_hz: 0,
    };

    /// A script writes `data` to register `reg` (`sound.c:187-193`): register 7
    /// through the mixer mask, the two port-direction bits kept; a register
    /// number 16..0x7F is dropped (oracle, psprobe F10/F11).
    fn script_write(&mut self, reg: u8, data: u8) {
        let r = usize::from(reg);
        if r >= 16 {
            return;
        }
        let v = if r == PSG_MULTI { (self.regs[r] & PSG_PORT_MASK) | (data & PSG_MIXER_MASK) } else { data };
        self.regs[r] = v & KEPT[r];
    }

    /// One 50 Hz step of the interpreter (`sndirq`, `sound.c:163-213`).
    fn step(&mut self) {
        if self.table == 0 {
            return;
        }
        if self.delay != 0 {
            self.delay -= 1;
            return;
        }
        let mut code = self.table;
        let mut budget = STEP_READ_MAX;
        let mut next = |code: &mut u64| -> Option<u8> {
            budget = budget.checked_sub(1)?;
            let b = script_byte(*code)?;
            *code += 1;
            Some(b)
        };
        let end = 'run: {
            let instr = loop {
                let Some(instr) = next(&mut code) else { break 'run None };
                if instr > 0x80 {
                    break instr;
                }
                let Some(data) = next(&mut code) else { break 'run None };
                if instr == 0x80 {
                    // The start value of a 0x81 ramp (`:181-185`).
                    self.tmp = data;
                } else {
                    self.script_write(instr, data);
                }
            };
            if instr == 0x81 {
                // Register, increment, end value (`:197-204`): one ramp step;
                // the same instruction again next step unless the end value is
                // reached. No mixer mask on this write (oracle, psprobe F09).
                let Some(reg) = next(&mut code) else { break 'run None };
                let Some(inc) = next(&mut code) else { break 'run None };
                self.tmp = self.tmp.wrapping_add(inc);
                if usize::from(reg) < 16 {
                    self.regs[usize::from(reg)] = self.tmp & KEPT[usize::from(reg)];
                }
                let Some(stop) = next(&mut code) else { break 'run None };
                if self.tmp != stop {
                    code -= 4;
                }
                Some(code)
            } else {
                // Any other instruction above 0x80 sets the delay; 0 ends the
                // script (`:205-210`).
                let Some(d) = next(&mut code) else { break 'run None };
                self.delay = d;
                if d == 0 { None } else { Some(code) }
            }
        };
        // A byte that cannot be read, or the read bound, ends the script (O2).
        self.table = end.unwrap_or(0);
    }
}

struct Shared(UnsafeCell<Psg>);
// SAFETY: every access goes through `with`/`try_with`, which hold `BUSY`.
unsafe impl Sync for Shared {}

static STATE: Shared = Shared(UnsafeCell::new(Psg::BOOT));
static BUSY: AtomicBool = AtomicBool::new(false);

/// Run `f` on the state from a trap or EL1 code. Traps run with IRQs masked,
/// so the tick cannot hold the flag there; host-test threads wait for it.
fn with<R>(f: impl FnOnce(&mut Psg) -> R) -> R {
    while BUSY.compare_exchange_weak(false, true, Ordering::Acquire, Ordering::Relaxed).is_err() {
        core::hint::spin_loop();
    }
    // SAFETY: `BUSY` is held; nothing else touches `STATE` until it is
    // released below; `f` never re-enters this module's lock.
    let r = f(unsafe { &mut *STATE.0.get() });
    BUSY.store(false, Ordering::Release);
    r
}

/// [`with`] that gives up when the state is busy (the tick never waits).
fn try_with<R>(f: impl FnOnce(&mut Psg) -> R) -> Option<R> {
    if BUSY.compare_exchange(false, true, Ordering::Acquire, Ordering::Relaxed).is_err() {
        return None;
    }
    // SAFETY: as in `with`.
    let r = f(unsafe { &mut *STATE.0.get() });
    BUSY.store(false, Ordering::Release);
    Some(r)
}

// ─── The built-in scripts ────────────────────────────────────────────────

/// `bellsnd` (`references/emutos/bios/sound.c:215-231`).
const BELLSND: [u8; 30] = [
    0, 0x34, 1, 0, 2, 0, 3, 0, 4, 0, 5, 0, 6, 0, 7, 0xFE, 8, 0x10, 9, 0, 10, 0, 11, 0, 12, 16, 13, 9, 0xFF, 0,
];
/// `keyclicksnd` (`references/emutos/bios/sound.c:233-247`).
const KEYCLICKSND: [u8; 26] = [
    0, 0x3B, 1, 0, 2, 0, 3, 0, 4, 0, 5, 0, 6, 0, 7, 0xFE, 8, 16, 13, 3, 11, 0x80, 12, 1, 0xFF, 0,
];
/// Offsets of the two scripts in [`SCRIPTS`].
const BELL_AT: usize = 0;
const CLICK_AT: usize = 32;

/// The page the two scripts live in — nothing else, because the whole page
/// becomes readable to every process when it is published.
#[repr(C, align(4096))]
struct ScriptPage([u8; 4096]);

const fn script_page() -> ScriptPage {
    let mut p = [0u8; 4096];
    let mut i = 0;
    while i < BELLSND.len() {
        p[BELL_AT + i] = BELLSND[i];
        i += 1;
    }
    let mut i = 0;
    while i < KEYCLICKSND.len() {
        p[CLICK_AT + i] = KEYCLICKSND[i];
        i += 1;
    }
    ScriptPage(p)
}

static SCRIPTS: ScriptPage = script_page();

/// The user address [`SCRIPTS`] is published at ([`scripts_user_va`]), 0
/// before. A publication is permanent.
static SCRIPTS_USER_VA: AtomicU64 = AtomicU64::new(0);

/// The user address of [`SCRIPTS`], publishing the page read-only to every
/// process at VA = PA (`usermem::expose`, ADR-023) at the first bell or click
/// once the shared user tables exist — `standin::ready`, set where the kernel
/// publishes the stand-in PDs at boot, before the first program. EmuTOS'
/// `snd_init` installs `do_bell`/`do_keyclick` at boot (`sound.c:89-91`);
/// their scripts are ROM data a program can read, which this publication
/// gives the pointer `Dosound(-1)` returns. `None` before that point (a key
/// pressed during the boot) or when the publication fails (the user tables
/// are full): then a bell or click installs no script and only the native
/// tone sounds, as a pointer no program could read would be worse.
fn scripts_user_va() -> Option<u64> {
    let va = SCRIPTS_USER_VA.load(Ordering::Relaxed);
    if va != 0 {
        return Some(va);
    }
    let kva = SCRIPTS.0.as_ptr();
    #[cfg(all(target_arch = "aarch64", target_os = "none"))]
    let published = if crate::bdos::process::standin::ready() {
        // SAFETY: a trap or EL1 kernel code on the single CPU (the BDOS lock;
        // the key decoder and the console never run in an interrupt), after
        // the pools and the user tables were set up (`standin::ready`); the
        // page is a `'static`, page-aligned kernel object that holds nothing
        // but the two scripts and is never freed or written.
        unsafe {
            crate::bdos::process::usermem::expose(0, kva, core::mem::size_of::<ScriptPage>(), tos_types::ProtMode::Pr)
        }
    } else {
        None
    };
    // On the host user memory is host memory: nothing to publish.
    #[cfg(not(all(target_arch = "aarch64", target_os = "none")))]
    let published = Some(crate::bdos::process::kva_to_user_va(kva as u64));
    if let Some(va) = published {
        SCRIPTS_USER_VA.store(va, Ordering::Relaxed);
    }
    published
}

/// The script byte at user address `at`: from the built-in page when `at`
/// lies in its publication, else through the kernel alias of the BDOS pools
/// (`usermem::pool_kva`; pool memory stays mapped when a block is freed, so
/// the read never faults). `None` outside both: the script ends (O2).
fn script_byte(at: u64) -> Option<u8> {
    let base = SCRIPTS_USER_VA.load(Ordering::Relaxed);
    if base != 0 && at >= base && at - base < SCRIPTS.0.len() as u64 {
        return Some(SCRIPTS.0[(at - base) as usize]);
    }
    let kva = crate::bdos::process::usermem::pool_kva(at, 1)?;
    // SAFETY: `kva` is the kernel alias of a pool byte, mapped from boot on.
    Some(unsafe { (kva as *const u8).read_volatile() })
}

// ─── The four calls ──────────────────────────────────────────────────────

/// `Giaccess(data, reg)` (0x1C, `sound.c:94-113`): select register `reg &
/// 0xF`; with `reg & 0x80` store the low byte of `data`; return the register
/// read back, zero-extended. Bits 4..6 of `reg` and the high byte of `data`
/// are ignored. A write returns the written byte itself; a later read
/// returns only the bits the register keeps ([`KEPT`]; oracle, psprobe B/C).
pub fn giaccess(data: u16, reg: u16) -> i64 {
    let r = usize::from(reg & 0xF);
    with(|p| {
        if reg & GIACCESS_WRITE != 0 {
            let v = data as u8;
            p.regs[r] = v & KEPT[r];
            i64::from(v)
        } else {
            i64::from(p.regs[r])
        }
    })
}

/// `Offgibit(mask)` (0x1D, `sound.c:130-143`): port A `&= mask` — the
/// argument is the bits to **keep**; only its low byte matters. `void`.
/// The bits drive nothing on the Pi (amendment point 5).
pub fn offgibit(mask: u16) -> i64 {
    with(|p| p.regs[PSG_PORT_A] = (u16::from(p.regs[PSG_PORT_A]) & mask) as u8);
    0
}

/// `Ongibit(mask)` (0x1E, `sound.c:115-128`): port A `|= mask`, low byte.
/// `void`. The bits drive nothing on the Pi (amendment point 5).
pub fn ongibit(mask: u16) -> i64 {
    with(|p| p.regs[PSG_PORT_A] = (u16::from(p.regs[PSG_PORT_A]) | mask) as u8);
    0
}

/// Is a `Dosound` argument the query (SND06 O3)? Negative as a 64-bit value,
/// or `0xFFFFFFFF` (a 32-bit `-1` zero-extended, the rule of `Keytbl`). The
/// oracle's `(LONG)table < 0` (`sound.c:150`) also makes
/// `0x80000000..=0xFFFFFFFE` a query; NewTOS installs them as pointers (a
/// documented difference, `docs/DEVIATIONS.md`).
fn is_query(v: u64) -> bool {
    (v as i64) < 0 || v == 0xFFFF_FFFF
}

/// `Dosound(table)` (0x20, `sound.c:145-160`): the previous script position;
/// unless the argument is the query, the new script is installed (`NULL`
/// stops one) and starts at the next 50 Hz step. No validity check of the
/// pointer: a script outside the pools ends at its first byte (O2).
pub fn dosound(table: u64) -> i64 {
    with(|p| {
        let old = p.table;
        if !is_query(table) {
            p.table = table;
            p.delay = 0;
        }
        old as i64
    })
}

// ─── The 50 Hz step, the bell and the click ──────────────────────────────

/// Number of 50 Hz steps — multiples of 4 of the 200 Hz counter — in the
/// half-open interval `(last, now]`, wrap-safe (`2^32` is a multiple of 4).
/// The same count as the key repeat's sieve (`kernel/src/key_repeat.rs`).
fn sieve_steps(last: u32, now: u32) -> u64 {
    (u64::from(last % 4) + u64::from(now.wrapping_sub(last))) / 4
}

/// The 200 Hz tick (the kernel's timer interrupt, IRQs masked, every board):
/// run the interpreter once per 50 Hz step `_hz_200` crossed since the last
/// tick, at most [`MAX_STEPS_PER_TICK`] (O7). Never waits: when the state is
/// busy the steps are credited at the next tick.
pub fn tick(now_hz: u32) {
    let _ = try_with(|p| {
        let steps = sieve_steps(p.last_hz, now_hz).min(MAX_STEPS_PER_TICK);
        p.last_hz = now_hz;
        for _ in 0..steps {
            p.step();
        }
    });
}

/// Install built-in script `at` as `dosound` does (`sound.c:152-153`): it
/// replaces a running script, the delay is cleared.
fn install(at: usize) {
    if let Some(base) = scripts_user_va() {
        with(|p| {
            p.table = base + at as u64;
            p.delay = 0;
        });
    }
}

/// EmuTOS `bell()` with its default `bell_hook` `do_bell` (`sound.c:251-261`):
/// `bellsnd` into the interpreter, plus the native bell tone (O8). The caller
/// has tested `conterm` bit 2 (`vt52.c:213-218`). A program's own
/// `bell_hook` (`$5AC`) is not called (ADR-031; amendment point 7).
pub fn bell() {
    install(BELL_AT);
    crate::xbios::sound::tone(crate::xbios::sound::Tone::Bell);
}

/// EmuTOS `keyclick` with its default `kcl_hook` `do_keyclick`
/// (`references/emutos/bios/vectors.S:1430-1437`, `sound.c:263-268`): the
/// scancode is ignored; `keyclicksnd` into the interpreter, plus the native
/// click tone (O8). The caller has tested `conterm` bit 0
/// (`references/emutos/bios/ikbd.c:493-496,844-847,893-895`).
pub fn keyclick() {
    install(CLICK_AT);
    crate::xbios::sound::tone(crate::xbios::sound::Tone::Click);
}

/// Back to the boot state — host tests only.
#[cfg(test)]
pub(crate) fn reset_for_test() {
    with(|p| *p = Psg::BOOT);
}

#[cfg(test)]
mod tests;
