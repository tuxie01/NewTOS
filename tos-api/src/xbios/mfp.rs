//! `Mfpint` (0x0D), `Xbtimer` (0x1F) — the MFP vector installers — and
//! `Jdisint` (0x1A), `Jenabint` (0x1B), on a machine without an MFP.
//!
//! Spec: `docs/api/xbios/0d-mfpint.md` (BIOS15), `1a-jdisint.md`, `1b-jenabint.md`
//! (XBIOS16). EmuTOS: `references/emutos/bios/mfp.c:114-130`, `:163-169`.
//!
//! Both install an interrupt handler NewTOS never calls — there is no MFP to
//! raise the interrupt (ADR-031, "trap and CPU vectors via `Setexc`, `Mfpint`,
//! `Xbtimer` … not served, warning"). The call warns once per process
//! ([`hooks::note_running`]) and installs nothing.
//!
//! **The return value** is the oracle's (user decision 2026-10-29, TASK/BIOS15).
//! Both are `void` in EmuTOS; what lands in `d0` is what the compiled code
//! leaves there (disassembly of the pinned build, `obj/mfp.o`; spec
//! "Return value"): the trap glue zeroes `d0` and loads the function number
//! (`references/emutos/bios/vectors.S:1323-1324`); `mfpint` ends in
//! `jenabint`, whose last instruction leaves the **MFP interrupt mask
//! register** it just wrote in `d0` — IMRB (`$FFFFFA15`) for interrupt 0–7,
//! IMRA (`$FFFFFA13`) for 8–15, with the interrupt's bit set — zero-extended;
//! `xbtimer` with a timer outside 0–3 returns after loading `control` into
//! `d0.w`, so `d0` = `control` as an unsigned WORD. Measured on EmuTOS TT and
//! Falcon (tosdump/probes/hkprobe.c, `measurements/measurement-2026-10-29-bios15/`):
//! IMRA = 0x14, IMRB = 0x60 while a program runs, `Mfpint(5)` 0x60,
//! `Mfpint(12)` 0x14, `Xbtimer(2, …)` 0x60, `Xbtimer(4, 0x1234, …)` 0x1234,
//! `Xbtimer(-1, 0x8001, …)` 0x8001.
//!
//! NewTOS keeps the two mask bytes as EmuTOS has them while a program runs
//! ([`IMR_AT_RUN`]); an installer and `Jenabint` set the interrupt's bit, as
//! `jenabint` does, `Jdisint` clears it, so a sequence of calls answers as on
//! EmuTOS. The switches install nothing and do not warn; their `d0`: [`jdisint`],
//! [`jenabint`]. IER, IPR and ISR are not modelled: no `d0` reads them.

use core::sync::atomic::{AtomicU16, Ordering};

use crate::bdos::process::hooks::{note_running, Hook, Via};
use crate::trap::TrapArgs;

/// IMRA (high byte) and IMRB (low byte) of EmuTOS' MFP while a program runs:
/// IMRA bits 2 and 4 (RS-232 transmit buffer empty, receive buffer full —
/// `mfpint(MFP_TBE/MFP_RBF, …)`, `references/emutos/bios/serport.c:1071-1073`),
/// IMRB bits 5 and 6 (timer C, `references/emutos/bios/mfp.c:208`; the IKBD/MIDI
/// ACIA, `mfpint(6, int_acia)`, `references/emutos/bios/aciavecs.S:217-221`).
/// Measured, TT and Falcon (module doc).
pub const IMR_AT_RUN: u16 = 0x1460;

/// The mask image the installers answer from ([`IMR_AT_RUN`] at boot).
static IMR: AtomicU16 = AtomicU16::new(IMR_AT_RUN);

/// MFP interrupt number of `Xbtimer`'s timers A–D — EmuTOS `timer_num[]`
/// (`references/emutos/bios/mfp.c:161`: `MFP_TIMERA` 13, `MFP_TIMERB` 8,
/// `MFP_200HZ` 5, `MFP_TIMERD` 4, `references/emutos/include/biosdefs.h:181-192`).
const XBTIMER_MFP: [u8; 4] = [13, 8, 5, 4];

/// `jenabint(num)`'s `d0`: set interrupt `num`'s mask bit in the image and
/// answer the mask register it lives in, zero-extended.
fn enable(num: u8) -> i64 {
    let bit = 1u16 << (num & 0x0F);
    let imr = IMR.fetch_or(bit, Ordering::Relaxed) | bit;
    if num & 0x0F < 8 {
        i64::from(imr & 0xFF)
    } else {
        i64::from(imr >> 8)
    }
}

/// `Mfpint(num, vector)` (XBIOS 0x0D): EmuTOS writes `vector` to MFP vector
/// `0x40 + (num & 0x0F)` and enables the interrupt. NewTOS warns that the
/// handler is never called (ADR-031) and answers EmuTOS' `d0`.
pub fn mfpint(args: &TrapArgs) -> i64 {
    let num = (args.arg_i16(0) & 0x0F) as u8;
    note_running(Hook::Vector(0x40 + num), args.arg_u64(1), Via::Mfpint);
    enable(num)
}

/// `Xbtimer(timer, control, data, vector)` (XBIOS 0x1F): for timer 0–3
/// EmuTOS programs the timer and then does `mfpint(timer_num[timer],
/// vector)`; for any other `timer` it returns at once with `control` in
/// `d0.w`. NewTOS warns about the handler (ADR-031) and answers EmuTOS' `d0`.
pub fn xbtimer(args: &TrapArgs) -> i64 {
    let timer = args.arg_i16(0);
    let Some(&num) = usize::try_from(timer).ok().and_then(|t| XBTIMER_MFP.get(t)) else {
        return i64::from(args.arg_u16(1));
    };
    note_running(Hook::Vector(0x40 + num), args.arg_u64(3), Via::Xbtimer);
    enable(num)
}

/// `disable_mfp_interrupt(num)`'s `d0`: clear interrupt `num`'s mask bit in
/// the image and answer the mask EmuTOS computes, `~(1 << (num & 7))` as a
/// WORD, zero-extended (the A/B choice does not change it).
fn disable(num: u8) -> i64 {
    IMR.fetch_and(!(1u16 << (num & 0x0F)), Ordering::Relaxed);
    i64::from(!(1u16 << (num & 0x07)))
}

/// `Jdisint(num)` (XBIOS 0x1A): EmuTOS clears interrupt `num & 0x0F` in the
/// MFP's IER and IMR (`references/emutos/bios/mfp.c:39-57`, `:122-125`).
/// NewTOS clears it in the image and answers EmuTOS' `d0`, the WORD mask
/// `disable_mfp_interrupt` computed, not a register: measured `Jdisint(5)`
/// 0xFFDF, `Jdisint(12)` 0xFFEF (`docs/api/xbios/1a-jdisint.md`,
/// `measurements/measurement-2026-11-27-xbios16-probe/RUNINFO.TXT`).
pub fn jdisint(args: &TrapArgs) -> i64 {
    disable((args.arg_i16(0) & 0x0F) as u8)
}

/// `Jenabint(num)` (XBIOS 0x1B): EmuTOS sets interrupt `num & 0x0F` in the
/// MFP's IER and IMR (`references/emutos/bios/mfp.c:59-72`, `:127-130`).
/// NewTOS sets it in the image and answers EmuTOS' `d0`, the mask register
/// after the call, as `Mfpint` (the same tail): measured `Jenabint(5)` 0x60,
/// `Jenabint(12)` 0x14 after the `Jdisint`s (`docs/api/xbios/1b-jenabint.md`).
pub fn jenabint(args: &TrapArgs) -> i64 {
    enable((args.arg_i16(0) & 0x0F) as u8)
}

/// Back to the boot image — host tests only.
#[cfg(test)]
pub(crate) fn reset_for_test() {
    IMR.store(IMR_AT_RUN, Ordering::Relaxed);
}

#[cfg(test)]
mod tests {
    use super::*;

    fn args(regs: [u64; 4]) -> TrapArgs {
        TrapArgs::kernel([regs[0], regs[1], regs[2], regs[3], 0, 0, 0, 0], 0, 14)
    }

    #[test]
    fn answers_as_the_oracle_measured() {
        // One test owns the image (single global, like the hardware).
        reset_for_test();
        assert_eq!(mfpint(&args([5, 0, 0, 0])), 0x60, "M02");
        assert_eq!(mfpint(&args([0x15, 0, 0, 0])), 0x60, "M03: num & 15");
        assert_eq!(mfpint(&args([12, 0, 0, 0])), 0x14, "M04: IMRA");
        assert_eq!(xbtimer(&args([2, 0x50, 192, 0])), 0x60, "M05: timer C = MFP 5");
        assert_eq!(xbtimer(&args([4, 0x1234, 0, 0])), 0x1234, "M06: no timer");
        assert_eq!(xbtimer(&args([0xFFFF, 0x8001, 0, 0])), 0x8001, "M07: WORD, zero-extended");
        // Enabling another interrupt sets its bit, as jenabint does.
        assert_eq!(mfpint(&args([0, 0, 0, 0])), 0x61);
        assert_eq!(xbtimer(&args([0, 0, 0, 0])), 0x34, "timer A = MFP 13: IMRA bit 5");

        // Part J of the XBIOS16 probe, from the boot image (J01 = 0x1460).
        reset_for_test();
        assert_eq!(jdisint(&args([5, 0, 0, 0])), 0xFFDF, "J02: the WORD mask, not IMRB");
        assert_eq!(IMR.load(Ordering::Relaxed), 0x1440, "J02r: IMRB bit 5 off, IMRA kept");
        assert_eq!(jenabint(&args([5, 0, 0, 0])), 0x60, "J03: IMRB after the call");
        assert_eq!(jdisint(&args([12, 0, 0, 0])), 0xFFEF, "J04: num & 7 only");
        assert_eq!(IMR.load(Ordering::Relaxed), 0x0460, "J04r: IMRA bit 4 off, IMRB kept");
        assert_eq!(jenabint(&args([12, 0, 0, 0])), 0x14, "J05: IMRA after the call");
        assert_eq!(IMR.load(Ordering::Relaxed), IMR_AT_RUN, "J06: restored");
        // num & 0x0F, upper bits of the WORD ignored; a disabled interrupt
        // stays off for the next installer read, as on the MFP.
        assert_eq!(jdisint(&args([0xFFF5, 0, 0, 0])), 0xFFDF, "-11 & 15 = 5");
        assert_eq!(jdisint(&args([0x15, 0, 0, 0])), 0xFFDF, "0x15 & 15 = 5, already off");
        assert_eq!(jdisint(&args([6, 0, 0, 0])), 0xFFBF);
        assert_eq!(jenabint(&args([0x16, 0, 0, 0])), 0x40, "6 back, 5 still off");
        assert_eq!(mfpint(&args([5, 0, 0, 0])), 0x60, "Mfpint re-enables 5");
        assert_eq!(jdisint(&args([8, 0, 0, 0])), 0xFFFE, "8: bit 0 of the A side");
        assert_eq!(jdisint(&args([15, 0, 0, 0])), 0xFF7F, "15: bit 7 of the A side");
        assert_eq!(jenabint(&args([15, 0, 0, 0])), 0x94, "IMRA 0x14 | 0x80");
        reset_for_test();
    }
}
