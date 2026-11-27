//! BIOS22 — the `bcon*_vec` tables (`$51E`-`$59D`), served per process.
//!
//! Spec: `docs/api/bios/_bcon-vec-contract.md` (sections 9-14, decided by the
//! owner 2026-11-27); ADR-031 amendment 2026-11-27 (`docs/MEMORY.md`).
//! EmuTOS: `bios/chardev.c:30-45` (boot contents), `bios/serport.c:997-1001`
//! (slot 1), `bios/bios.c:914-1010,1143-1162` (dispatch),
//! `bdos/console.c:143-582` and `bdos/bdosmain.c:604-640` (the GEMDOS calls
//! that pass the cells).
//!
//! What runs on the host: the cells the loader writes and their equality
//! classes (B01), the stubs and their `Ssystem(2024)` entry (9.8), the class T
//! decision of the BIOS trap (B02, B08, Bcostat's swap), the class G state
//! machines of the GEMDOS console calls — stopped at a patched cell, resumed
//! with the routine's result (B04-B07) — the release at process exit, and the
//! class K warning (9.7). The EL0 upcall itself (trap frame, super state,
//! `Psigreturn`) is kernel code and measured by the probe
//! `tosdump/probes/bvprobe.c` (section 12).

use std::sync::atomic::Ordering;
use std::sync::{Mutex, MutexGuard, Once};

use tos_api::bdos::process::hooks::{self, Kind, NativeCaller};
use tos_api::bdos::process::{set_current, Disposition, State, PROCESS_TABLE};
use tos_api::bios::bconvec::{
    self, default_routine, default_value, Request, Routine, SlotCall, Step, Table, NUM_CHAR_VECS,
    S_NEWTOS_BCONVEC,
};
use tos_api::host::Host;
use tos_api::trap::{TrapArgs, TrapClass};
use tos_api::uaccess::Space;
use tos_types::BasePage;

// ─── rig ─────────────────────────────────────────────────────────────────

static LOCK: Mutex<()> = Mutex::new(());

fn lock() -> MutexGuard<'static, ()> {
    LOCK.lock().unwrap_or_else(|e| e.into_inner())
}

/// Bytes the console wrote.
static ECHOED: Mutex<Vec<u8>> = Mutex::new(Vec::new());

struct ConHost;

impl Host for ConHost {
    fn console_write_byte(&self, byte: u8) {
        ECHOED.lock().unwrap().push(byte);
    }
}

static HOST: Once = Once::new();

const SLOT: usize = 9;

/// A running process in `SLOT` with its page 0 as the loader leaves the
/// tables, the CON/AUX/PRN standard handles, and nothing posted.
struct Proc(Box<[u64; 32]>);

impl Proc {
    fn start() -> Proc {
        HOST.call_once(|| {
            let slot: &'static &'static dyn Host = Box::leak(Box::new(&ConHost as &'static dyn Host));
            tos_api::host::install_host(slot);
        });
        ECHOED.lock().unwrap().clear();
        let _ = bconvec::take_request();
        tos_api::gemdos::console::stdhdl_init_console();
        bconvec::write_cells(page0());
        let p = Proc(Box::new([0; 32]));
        // SAFETY: the box is 256 bytes, a whole basepage.
        unsafe { (*p.kva()).p_uft = tos_api::bdos::process::standin::DEFAULT_HANDLE };
        for (i, q) in PROCESS_TABLE.iter().enumerate() {
            if i != SLOT && q.basepage_kva.load(Ordering::Acquire) == p.kva() {
                q.basepage_kva.store(core::ptr::null_mut(), Ordering::Release);
            }
        }
        bconvec::release_slot(SLOT);
        PROCESS_TABLE[SLOT].upcall_depth.store(0, Ordering::Release);
        PROCESS_TABLE[SLOT].set_state(State::Running);
        PROCESS_TABLE[SLOT].basepage_kva.store(p.kva(), Ordering::Release);
        hooks::release_slot(SLOT);
        while hooks::pop().is_some() {}
        set_current(p.kva());
        p
    }
    fn kva(&self) -> *mut BasePage {
        self.0.as_ptr() as *mut BasePage
    }
    /// What a program does in super state: write a cell.
    fn patch(&self, t: Table, handle: usize, v: u32) {
        let at = t.cell_addr(handle);
        page0()[at..at + 4].copy_from_slice(&v.to_le_bytes());
    }
}

impl Drop for Proc {
    fn drop(&mut self) {
        bconvec::release_slot(SLOT);
        set_current(core::ptr::null_mut());
        PROCESS_TABLE[SLOT].basepage_kva.store(core::ptr::null_mut(), Ordering::Release);
        PROCESS_TABLE[SLOT].set_state(State::Free);
    }
}

fn page0() -> &'static mut [u8; 4096] {
    // SAFETY: the tests run one at a time under `lock()`; nothing else in this
    // binary touches `SLOT`'s page 0.
    unsafe { tos_api::bdos::process::mmu::page0_bytes(SLOT) }.expect("page 0")
}

fn rd(at: usize) -> u32 {
    u32::from_le_bytes(page0()[at..at + 4].try_into().unwrap())
}

fn call(class: TrapClass, func: u16, regs: [u64; 8], space: Space) -> i64 {
    let args = TrapArgs { regs, func: func as u64, svc_imm: class as u16, space };
    match class {
        TrapClass::Bios => tos_api::bios::dispatch(&args),
        TrapClass::Gemdos => i64::from(tos_api::gemdos::dispatch(&args)),
        _ => unreachable!(),
    }
}

fn bios(func: u16, a0: u64, a1: u64) -> i64 {
    call(TrapClass::Bios, func, [a0, a1, 0, 0, 0, 0, 0, 0], Space::User)
}

fn gemdos(func: u16, a0: u64, a1: u64, a2: u64) -> i64 {
    call(TrapClass::Gemdos, func, [a0, a1, a2, 0, 0, 0, 0, 0], Space::User)
}

/// A routine address a program patched in (never called on the host).
const R: u32 = 0x0012_3450;

fn console(va: u32, dev: u64, what: u64) -> Option<Request> {
    Some(Request::Console(SlotCall { va: u64::from(va), args: [dev, what] }))
}

/// The suspended call of `SLOT` at depth 0, resumed with `x0`.
fn resume(x0: u64) -> Step {
    bconvec::resume(SLOT, 0, x0)
}

// ─── the cells (B01, 9.1) ────────────────────────────────────────────────

#[test]
fn b01_the_loader_writes_one_stub_per_emutos_routine() {
    let _g = lock();
    let _p = Proc::start();
    let mut cells = Vec::new();
    for t in Table::ALL {
        for h in 0..NUM_CHAR_VECS {
            let v = rd(t.cell_addr(h));
            assert_ne!(v, 0, "{t:?}[{h}]");
            assert_eq!(v, default_value(t, h));
            cells.push((t, h, v));
        }
    }
    // `char_dummy` x12, `charout_dummy` x2, every other value once.
    let count = |v: u32| cells.iter().filter(|c| c.2 == v).count();
    assert_eq!(count(Routine::CharDummy.stub_va() as u32), 12);
    assert_eq!(count(Routine::CharoutDummy.stub_va() as u32), 2);
    for (t, h, v) in &cells {
        let r = default_routine(*t, *h);
        if r != Routine::CharDummy && r != Routine::CharoutDummy {
            assert_eq!(count(*v), 1, "{t:?}[{h}]");
        }
    }
    // Slot 1 of each table equals no other cell; the IKBD/MIDI swap of
    // `bcostat_vec` (`chardev.c:40`).
    for t in Table::ALL {
        assert_eq!(count(rd(t.cell_addr(1))), 1);
    }
    assert_eq!(rd(Table::Bcostat.cell_addr(3)), Routine::Bcostat4.stub_va() as u32);
    assert_eq!(rd(Table::Bcostat.cell_addr(4)), Routine::Bcostat3.stub_va() as u32);
    // The cell after the tables, `_longframe` ($59E), is not written.
    assert_eq!(Table::Bconout.cell_addr(8), 0x59E);
}

#[test]
fn the_stubs_call_ssystem_2024_with_their_id() {
    let _g = lock();
    // SAFETY: under `lock()`.
    let page = unsafe { tos_api::bdos::process::mmu::stub_page_bytes() };
    bconvec::write_stubs(page);
    for r in Routine::ALL {
        let at = (r.stub_va() - tos_api::bdos::process::mmu::STUB_PAGE_VA) as usize;
        let w = |i: usize| u32::from_le_bytes(page[at + 4 * i..at + 4 * i + 4].try_into().unwrap());
        assert_eq!(w(0), 0xAA01_03E3, "mov x3, x1");
        assert_eq!(w(1), 0xAA00_03E2, "mov x2, x0");
        assert_eq!(w(2), 0xD280_0001 | ((r as u32) << 5), "mov x1, #id");
        assert_eq!(w(3), 0xD280_0000 | (u32::from(S_NEWTOS_BCONVEC) << 5), "mov x0, #2024");
        assert_eq!(w(4), 0xD280_2A88, "mov x8, #0x154");
        assert_eq!(w(5), 0xD400_0021, "svc #1");
        assert_eq!(w(6), 0xD65F_03C0, "ret");
    }
}

/// 9.8: the stub reaches the routine's native behaviour directly — here the
/// raw console (`bconout5`, written, result 1), CON status (`bcostat2`, -1),
/// the dummies (0), and the swapped status routines.
#[test]
fn ssystem_2024_runs_the_native_routine_without_reading_a_cell() {
    let _g = lock();
    let p = Proc::start();
    // Even with the cells patched, the stub's entry consults none.
    p.patch(Table::Bconout, 2, R);
    // `Ssystem(2024, id, handle, what)`, as the stub issues it.
    let ss = |id: Routine, dev: u64, what: u64| {
        call(TrapClass::Gemdos, 0x154, [u64::from(S_NEWTOS_BCONVEC), id as u64, dev, what, 0, 0, 0, 0], Space::User)
    };
    assert_eq!(ss(Routine::Bconout2, 2, 0x41), 1);
    assert_eq!(ECHOED.lock().unwrap().as_slice(), b"A");
    assert_eq!(bconvec::take_request(), None, "no cell is called");
    assert_eq!(ss(Routine::Bcostat2, 2, 0), -1);
    assert_eq!(ss(Routine::CharDummy, 0, 0), 0);
    assert_eq!(ss(Routine::CharoutDummy, 6, 0x41), 0);
    assert_eq!(ss(Routine::Bcostat0, 0, 0), 0, "absent printer");
    assert_eq!(ss(Routine::Bcostat4, 3, 0), -1, "IKBD output ready");
    assert_eq!(ss(Routine::Bcostat3, 4, 0), -1, "MIDI output ready");
    assert_eq!(ss(Routine::Bconout0, 0, 0x41), 0, "absent printer refuses");
    assert_eq!(
        call(TrapClass::Gemdos, 0x154, [u64::from(S_NEWTOS_BCONVEC), 20, 0, 0, 0, 0, 0, 0], Space::User),
        i64::from(tos_types::error::EINVFN)
    );
}

// ─── class T, the BIOS trap (B02, B08) ───────────────────────────────────

#[test]
fn b02_a_patched_bconout_cell_is_called_instead_of_the_native_path() {
    let _g = lock();
    let p = Proc::start();
    // Unpatched: native.
    assert_eq!(bios(0x03, 5, 0x41), 1);
    assert_eq!(bconvec::take_request(), None);
    assert_eq!(ECHOED.lock().unwrap().len(), 0, "raw CON draws, it does not echo to the host console");
    // Patched: the routine, x0 = handle, x1 = the WORD `what`, unmasked.
    p.patch(Table::Bconout, 5, R);
    assert_eq!(bios(0x03, 5, 0x0141), 0, "placeholder");
    assert_eq!(
        bconvec::take_request(),
        Some(Request::Trap(SlotCall { va: u64::from(R), args: [5, 0x0141] }))
    );
    // An EL1 caller never reaches the cell.
    assert_eq!(call(TrapClass::Bios, 0x03, [5, 0x41, 0, 0, 0, 0, 0, 0], Space::Kernel), 1);
    assert_eq!(bconvec::take_request(), None);
}

#[test]
fn class_t_status_and_input_cells_get_no_arguments() {
    let _g = lock();
    let p = Proc::start();
    p.patch(Table::Bconstat, 2, R);
    p.patch(Table::Bconin, 2, R + 0x10);
    p.patch(Table::Bcostat, 3, R + 0x20);
    assert_eq!(bios(0x01, 2, 0), 0);
    assert_eq!(bconvec::take_request(), Some(Request::Trap(SlotCall { va: u64::from(R), args: [0, 0] })));
    assert_eq!(bios(0x02, 2, 0), 0);
    assert_eq!(bconvec::take_request(), Some(Request::Trap(SlotCall { va: u64::from(R + 0x10), args: [0, 0] })));
    // `Bcostat(3)` reads cell 3 (the swap is in the cells' contents).
    assert_eq!(bios(0x08, 3, 0), 0);
    assert_eq!(bconvec::take_request(), Some(Request::Trap(SlotCall { va: u64::from(R + 0x20), args: [0, 0] })));
    assert_eq!(bios(0x08, 4, 0), -1, "cell 4 unpatched: the MIDI entry's status");
    assert_eq!(bconvec::take_request(), None);
}

/// B08 / 9.6: handles 6 and 7 take the `Bconmap` branch; a negative handle
/// answers 0. Their cells are never read.
#[test]
fn b08_cells_6_and_7_are_never_called() {
    let _g = lock();
    let p = Proc::start();
    for t in Table::ALL {
        p.patch(t, 6, R);
        p.patch(t, 7, R);
    }
    assert_eq!(bios(0x01, 6, 0), 0, "AUX entry: no input");
    assert_eq!(bios(0x03, 6, 0x41), 1, "AUX entry accepts");
    assert_eq!(bios(0x03, 7, 0x41), 0);
    assert_eq!(bios(0x08, 7, 0), 0);
    assert_eq!(bios(0x03, 0xFFFF, 0x41), 0);
    assert_eq!(bconvec::take_request(), None);
}

// ─── class G, the GEMDOS console calls (B04-B07) ─────────────────────────

/// B04: `Cconws("ab")` with a patched `bconout_vec[2]` stops at each byte; the
/// routine is called with `(2, 'a')` then `(2, 'b')`, nothing else from
/// `Cconws` (`bconstat_vec[2]` is unpatched: `conbrk` passes it natively).
#[test]
fn b04_cconws_calls_the_patched_cell_per_byte() {
    let _g = lock();
    let p = Proc::start();
    p.patch(Table::Bconout, 2, R);
    let s = b"ab\0";
    assert_eq!(gemdos(0x09, s.as_ptr() as u64, 0, 0), 0, "placeholder");
    assert_eq!(bconvec::take_request(), console(R, 2, 0x61));
    assert!(bconvec::is_suspended(SLOT, 0));
    assert_eq!(resume(1), Step::Suspended(console(R, 2, 0x62).unwrap()));
    assert_eq!(resume(1), Step::Done(2), "the count of bytes");
    assert!(!bconvec::is_suspended(SLOT, 0));
    assert!(ECHOED.lock().unwrap().is_empty(), "the routine did not chain: nothing written natively");
}

/// B04 second half and B05: `Cconout('c')`, `Cconout(0x0164)` — the whole WORD
/// reaches the routine (`bdos/console.c:263-283`); `Cconout` returns 1.
#[test]
fn b05_cconout_passes_the_whole_word() {
    let _g = lock();
    let p = Proc::start();
    p.patch(Table::Bconout, 2, R);
    assert_eq!(gemdos(0x02, 0x63, 0, 0), 0);
    assert_eq!(bconvec::take_request(), console(R, 2, 0x63));
    assert_eq!(resume(0), Step::Done(1));
    assert_eq!(gemdos(0x02, 0x0164, 0, 0), 0);
    assert_eq!(bconvec::take_request(), console(R, 2, 0x0164));
    assert_eq!(resume(0), Step::Done(1));
}

/// A TAB is expanded to spaces, each a routine call; the column still counts.
#[test]
fn cconout_tab_is_expanded_through_the_routine() {
    let _g = lock();
    let p = Proc::start();
    p.patch(Table::Bconout, 2, R);
    assert_eq!(gemdos(0x02, 0x09, 0, 0), 0);
    let mut spaces = 0;
    let mut req = bconvec::take_request();
    loop {
        assert_eq!(req, console(R, 2, 0x20));
        spaces += 1;
        match resume(1) {
            Step::Done(v) => {
                assert_eq!(v, 1);
                break;
            }
            Step::Suspended(r) => req = Some(r),
        }
    }
    assert_eq!(spaces, 8, "column 0 to 8");
}

/// B06: `Fwrite(-3)` to the printer stops at the first routine result 0
/// (`bdos/bdosmain.c:631-634`).
#[test]
fn b06_fwrite_to_a_device_stops_at_the_first_zero() {
    let _g = lock();
    let p = Proc::start();
    p.patch(Table::Bconout, 0, R);
    let buf = b"abc";
    // Fwrite(handle -3 = PRN, 3, buf): handle 3 is stdprn = -3 by default.
    assert_eq!(gemdos(0x40, 3, 3, buf.as_ptr() as u64), 0);
    assert_eq!(bconvec::take_request(), console(R, 0, 0x61));
    assert_eq!(resume(1), Step::Suspended(console(R, 0, 0x62).unwrap()));
    assert_eq!(resume(1), Step::Suspended(console(R, 0, 0x63).unwrap()));
    assert_eq!(resume(1), Step::Done(3));
    assert_eq!(gemdos(0x40, 3, 3, buf.as_ptr() as u64), 0);
    assert_eq!(bconvec::take_request(), console(R, 0, 0x61));
    assert_eq!(resume(0), Step::Done(0), "refused: the count so far");
}

/// B07: the status calls answer the routine's LONG.
#[test]
fn b07_the_status_calls_return_the_routine_value() {
    let _g = lock();
    let p = Proc::start();
    p.patch(Table::Bcostat, 0, R);
    p.patch(Table::Bconstat, 2, R + 0x10);
    assert_eq!(gemdos(0x11, 0, 0, 0), 0, "Cprnos");
    assert_eq!(bconvec::take_request(), console(R, 0, 0), "no arguments for a status cell");
    assert_eq!(resume(5), Step::Done(5));
    assert_eq!(gemdos(0x0B, 0, 0, 0), 0, "Cconis");
    assert_eq!(bconvec::take_request(), Some(Request::Console(SlotCall { va: u64::from(R + 0x10), args: [0, 0] })));
    assert_eq!(resume(0xFFFF_FFFF), Step::Done(-1), "low 32 bits, sign-extended");
}

/// `Cauxout`/`Cprnout` return the routine's LONG (`bdos/console.c:331-343`).
#[test]
fn cprnout_returns_the_routine_value() {
    let _g = lock();
    let p = Proc::start();
    p.patch(Table::Bconout, 0, R);
    assert_eq!(gemdos(0x05, 0x0141, 0, 0), 0);
    assert_eq!(bconvec::take_request(), console(R, 0, 0x0141));
    assert_eq!(resume(0x8000_0001), Step::Done(0x8000_0001_u32 as i32));
}

/// A process with a patched cell elsewhere still writes natively through an
/// unpatched one: the served call never stops.
#[test]
fn unpatched_cells_of_a_served_call_stay_native() {
    let _g = lock();
    let p = Proc::start();
    p.patch(Table::Bconout, 0, R);
    let s = b"xy\0";
    assert_eq!(gemdos(0x09, s.as_ptr() as u64, 0, 0), 2);
    assert_eq!(bconvec::take_request(), None);
    assert_eq!(ECHOED.lock().unwrap().as_slice(), b"xy");
}

/// An EL1 caller (the kernel's own `svc`) never reaches a cell.
#[test]
fn an_el1_caller_is_native() {
    let _g = lock();
    let p = Proc::start();
    p.patch(Table::Bconout, 2, R);
    let s = b"k\0";
    assert_eq!(call(TrapClass::Gemdos, 0x09, [s.as_ptr() as u64, 0, 0, 0, 0, 0, 0, 0], Space::Kernel), 1);
    assert_eq!(bconvec::take_request(), None);
    assert_eq!(ECHOED.lock().unwrap().as_slice(), b"k");
}

/// The process ends while a call is suspended: the call is dropped.
#[test]
fn process_exit_drops_a_suspended_call() {
    let _g = lock();
    let p = Proc::start();
    p.patch(Table::Bconout, 2, R);
    let s = b"ab\0";
    assert_eq!(gemdos(0x09, s.as_ptr() as u64, 0, 0), 0);
    let _ = bconvec::take_request();
    assert!(bconvec::is_suspended(SLOT, 0));
    bconvec::release_slot(SLOT);
    assert!(!bconvec::is_suspended(SLOT, 0));
}

/// A call made inside a routine (one upcall deep) is kept at its own depth.
#[test]
fn a_nested_call_is_kept_at_its_depth() {
    let _g = lock();
    let p = Proc::start();
    p.patch(Table::Bconout, 2, R);
    let s = b"ab\0";
    assert_eq!(gemdos(0x09, s.as_ptr() as u64, 0, 0), 0);
    let _ = bconvec::take_request();
    // The kernel delivered the routine: depth 1. The routine calls Cconout.
    PROCESS_TABLE[SLOT].upcall_depth.store(1, Ordering::Release);
    assert_eq!(gemdos(0x02, 0x7A, 0, 0), 0);
    assert_eq!(bconvec::take_request(), console(R, 2, 0x7A));
    assert!(bconvec::is_suspended(SLOT, 0) && bconvec::is_suspended(SLOT, 1));
    assert_eq!(bconvec::resume(SLOT, 1, 1), Step::Done(1));
    // Its Psigreturn, then the outer routine's.
    PROCESS_TABLE[SLOT].upcall_depth.store(0, Ordering::Release);
    assert_eq!(resume(1), Step::Suspended(console(R, 2, 0x62).unwrap()));
    assert_eq!(resume(1), Step::Done(2));
}

// ─── class K (9.7) ───────────────────────────────────────────────────────

#[test]
fn a_class_k_caller_warns_once_per_table_and_process() {
    let _g = lock();
    let p = Proc::start();
    bconvec::note_native(Table::Bconout, 2, NativeCaller::FormBell);
    assert!(hooks::pop().is_none(), "unpatched: no warning");
    p.patch(Table::Bconout, 2, R);
    bconvec::note_native(Table::Bconout, 2, NativeCaller::FormBell);
    bconvec::note_native(Table::Bconout, 2, NativeCaller::VdiEscape);
    let w = hooks::pop().expect("one warning");
    assert_eq!(w.slot, SLOT);
    assert_eq!(w.kind, Kind::PassedNatively(Table::Bconout, NativeCaller::FormBell));
    assert_eq!(w.value, u64::from(R));
    let text = w.to_string();
    assert!(text.contains("bconout_vec") && text.contains("form-dialog bell"), "{text}");
    assert!(hooks::pop().is_none(), "once per table and process");
    // Another table has its own key.
    p.patch(Table::Bconstat, 2, R);
    bconvec::note_native(Table::Bconstat, 2, NativeCaller::VdiKeyPoll);
    let w = hooks::pop().expect("the bconstat_vec warning");
    assert_eq!(w.kind, Kind::PassedNatively(Table::Bconstat, NativeCaller::VdiKeyPoll));
    assert_eq!(bconvec::take_request(), None, "a class K caller posts nothing");
}

#[test]
fn the_dispositions_round_trip() {
    for d in [
        Disposition::BconReturn { prev_super: false },
        Disposition::BconReturn { prev_super: true },
        Disposition::ConsoleResume { prev_super: false },
        Disposition::ConsoleResume { prev_super: true },
    ] {
        assert_eq!(Disposition::decode(d.encode()), d);
    }
}
