//! The character-device tables `bconstat_vec`, `bconin_vec`, `bcostat_vec`
//! and `bconout_vec` (`$51E`-`$59D`, 4 x 8 LONGs), served per process
//! (TASK/BIOS22).
//!
//! Spec: `docs/api/bios/_bcon-vec-contract.md` (sections 9-14 are the decided
//! contract); ADR-031 amendment 2026-11-27 (`docs/MEMORY.md`); rules S10/S11
//! of `docs/api/_super-state.md`.
//!
//! EmuTOS dispatches `Bconstat`/`Bconin`/`Bcostat`/`Bconout` through the four
//! tables (`references/emutos/bios/bios.c:914-934,958-977,991-1010,1143-1162`):
//! a program redirects a device by patching a cell. NewTOS keeps them in each
//! process's own page 0:
//!
//! * **The cells** ([`write_cells`], contract 9.1): the loader writes the
//!   address of an executable stub per cell, one stub per distinct EmuTOS
//!   routine ([`Routine`], 20 stubs in the stub page, [`write_stubs`]), so two
//!   cells hold equal values exactly where EmuTOS's do
//!   (`references/emutos/bios/chardev.c:30-45`, slot 1
//!   `references/emutos/bios/serport.c:997-1001`). A stub calls
//!   `Ssystem(S_NEWTOS_BCONVEC, id, dev, what)` ([`s_newtos_bconvec`]), which
//!   runs that routine's native behaviour on its device entry
//!   ([`chardev::slot_entry`]) without consulting any cell (9.8): a program
//!   that chains to the value it read reaches the native path, and a chain
//!   never recurses.
//! * **Patched or not** (S10): a call compares the running process's cell
//!   (32 bits) with its default stub; it never dereferences the value. Only
//!   handles 0..5 read a cell, as on EmuTOS, where handles from 6 on take the
//!   `Bconmap` branch first and a negative handle answers 0
//!   (`references/emutos/bios/bios.c:923-933`; contract 9.6).
//! * **Class T, the BIOS trap** ([`trap`]): a patched cell is called instead
//!   of the native dispatch, as an EL0 upcall in super state with `x0` =
//!   handle, `x1` = the WORD `what` for `Bconout` (9.3). The kernel delivers
//!   it ([`take_request`], [`Request::Trap`]); the result is the low 32 bits
//!   of the routine's `x0`, sign-extended (`Disposition::BconReturn`).
//! * **Class G, the GEMDOS console and device calls** (9.2, R1 A): on EmuTOS
//!   they reach the cells through `trap #13`, in the middle of their own
//!   work (`references/emutos/bdos/console.c:143-582`,
//!   `bdos/bdosmain.c:604-640`). Each such call is written once, as an
//!   `async fn` in `crate::gemdos::console` over a [`Ctx`]: the compiler makes
//!   it a resumable state machine. When the process has no patched cell the
//!   call runs to its end at once on the kernel stack, the native path
//!   ([`run`]). Otherwise the state machine lives on the heap; at a patched
//!   cell it stops, saves its state per process and upcall depth, and the
//!   kernel delivers the routine ([`Request::Console`],
//!   `Disposition::ConsoleResume`); its `Psigreturn` re-enters the call where
//!   it stopped ([`resume`]). A read that has to give way to the process's
//!   `kbdvec` hook stops the same way ([`Request::GiveWay`]) instead of
//!   restarting the call, so the routines it has called already are not
//!   called again.
//! * **Class K** (9.2, R2 (a)): kernel callers inside AES or VDI code — the
//!   form-dialog bell, the VDI VT52 writer and `v_curtext`, the VDI key
//!   polls — stay native and warn once per table and process when they pass
//!   a patched cell ([`note_native`], `hooks::Kind::PassedNatively`; 9.7).
//!   Serving them is TASK/BIOS24.
//! * **Per process** (Q4 A, 9.4): a patch lives in the patcher's page 0 only
//!   and is called only for the patcher's own calls (`docs/DEVIATIONS.md`).
//!
//! `Midiws` and the kernel's own diagnostics never pass a cell, as on EmuTOS
//! (`references/emutos/bios/midi.c:104-110`, `bios/kprint.c:55-96`).

use alloc::boxed::Box;
use core::cell::UnsafeCell;
use core::future::Future;
use core::pin::Pin;
use core::sync::atomic::{AtomicBool, AtomicU64, AtomicU8, Ordering};
use core::task::{Context, Poll, Waker};

use tos_types::error::EINVFN;
use tos_types::Long;

use crate::bdos::process::hooks::{self, NativeCaller};
use crate::bdos::process::loader::{write_stub_code, RESET_STUB_AREA_SIZE, RESET_STUB_AREA_VA, USER_VA_BASE};
use crate::bdos::process::mmu::{self, PAGE_SIZE, STUB_PAGE_VA};
use crate::bdos::process::{current, slot_for, MAX_PROCESSES, MAX_UPCALL_NEST, PROCESS_TABLE};
use crate::bios::chardev;
use crate::trap::TrapArgs;
use crate::uaccess::Space;

// ─── The tables ──────────────────────────────────────────────────────────

/// Cells per table (`NUM_CHAR_VECS`, `references/emutos/bios/chardev.c:28`).
pub const NUM_CHAR_VECS: usize = 8;

/// The highest handle whose cell a call reads. Handles from
/// `BCONMAP_START_HANDLE` (6) on take the `Bconmap` branch before the tables,
/// so cells 6 and 7 are never read (`references/emutos/bios/bios.c:923-933`;
/// contract 9.6, R5).
pub const LAST_CELL_HANDLE: u16 = 5;

/// One of the four tables.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Table {
    /// `bconstat_vec`, `$51E` (`references/emutos/tosvars.ld:101`).
    Bconstat,
    /// `bconin_vec`, `$53E` (`tosvars.ld:102`).
    Bconin,
    /// `bcostat_vec`, `$55E` (`tosvars.ld:103`).
    Bcostat,
    /// `bconout_vec`, `$57E` (`tosvars.ld:104`).
    Bconout,
}

impl Table {
    /// The four tables in address order.
    pub const ALL: [Table; 4] = [Table::Bconstat, Table::Bconin, Table::Bcostat, Table::Bconout];

    /// The m68k address of the table's first cell.
    pub const fn addr(self) -> usize {
        match self {
            Table::Bconstat => 0x51E,
            Table::Bconin => 0x53E,
            Table::Bcostat => 0x55E,
            Table::Bconout => 0x57E,
        }
    }

    /// The address of cell `handle` (0..7).
    pub const fn cell_addr(self, handle: usize) -> usize {
        self.addr() + 4 * handle
    }

    /// The table's name in a warning.
    pub const fn name(self) -> &'static str {
        match self {
            Table::Bconstat => "bconstat_vec",
            Table::Bconin => "bconin_vec",
            Table::Bcostat => "bcostat_vec",
            Table::Bconout => "bconout_vec",
        }
    }

    /// Position in [`Table::ALL`] (also the table's warning key, 9.7).
    pub const fn index(self) -> usize {
        self as usize
    }
}

/// The distinct EmuTOS routines the four tables hold at boot (contract 9.1),
/// one stub each. The discriminant is the stub id the stub passes to
/// [`s_newtos_bconvec`].
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
#[repr(u8)]
pub enum Routine {
    /// `char_dummy` (`references/emutos/bios/chardev.c:50-52`): returns 0.
    CharDummy = 0,
    /// `charout_dummy` (`chardev.c:55-58`): returns 0.
    CharoutDummy,
    /// `bconin0`: device 0 (PRN) input.
    Bconin0,
    /// `bcostat0`: device 0 output status.
    Bcostat0,
    /// `bconout0`: device 0 output.
    Bconout0,
    /// `bconstat1`: slot 1, the AUX entry's input status (Q6).
    Bconstat1,
    /// `bconin1`: the AUX entry's input.
    Bconin1,
    /// `bcostat1`: the AUX entry's output status.
    Bcostat1,
    /// `bconout1`: the AUX entry's output.
    Bconout1,
    /// `bconstat2`: CON input status.
    Bconstat2,
    /// `bconin2`: CON input.
    Bconin2,
    /// `bcostat2`: CON output status.
    Bcostat2,
    /// `bconout2`: CON output.
    Bconout2,
    /// `bconstat3`: MIDI input status.
    Bconstat3,
    /// `bconin3`: MIDI input.
    Bconin3,
    /// `bconout3`: MIDI output.
    Bconout3,
    /// `bcostat4`: the IKBD entry's output status, in `bcostat_vec[3]`.
    Bcostat4,
    /// `bcostat3`: the MIDI entry's output status, in `bcostat_vec[4]`.
    Bcostat3,
    /// `bconout4`: IKBD output.
    Bconout4,
    /// `bconout5`: raw-CON output.
    Bconout5,
}

/// Number of [`Routine`]s (16 of the tables plus the four of slot 1).
pub const NUM_ROUTINES: usize = 20;

impl Routine {
    /// Every routine, in stub-id order.
    pub const ALL: [Routine; NUM_ROUTINES] = [
        Routine::CharDummy,
        Routine::CharoutDummy,
        Routine::Bconin0,
        Routine::Bcostat0,
        Routine::Bconout0,
        Routine::Bconstat1,
        Routine::Bconin1,
        Routine::Bcostat1,
        Routine::Bconout1,
        Routine::Bconstat2,
        Routine::Bconin2,
        Routine::Bcostat2,
        Routine::Bconout2,
        Routine::Bconstat3,
        Routine::Bconin3,
        Routine::Bconout3,
        Routine::Bcostat4,
        Routine::Bcostat3,
        Routine::Bconout4,
        Routine::Bconout5,
    ];

    /// EL0 VA of the routine's stub — the value its cells hold. Below 4 GiB
    /// (a cell is a 32-bit LONG).
    pub const fn stub_va(self) -> u64 {
        USER_VA_BASE + BCONVEC_STUB_AREA_VA + STUB_STRIDE * self as u64
    }

    fn from_id(id: u64) -> Option<Routine> {
        Self::ALL.get(usize::try_from(id).ok()?).copied()
    }

    /// The routine's native behaviour (contract 9.8): the device entry named
    /// in the table of 9.1 ([`chardev::slot_entry`]), reached directly — no
    /// `Bconmap` branch, no cell. `what` is the `Bconout` WORD, sent as its
    /// low byte as the native `Bconout` does.
    fn native(self, what: u16) -> Long {
        use Routine as R;
        match self {
            R::CharDummy | R::CharoutDummy => 0,
            R::Bconin0 => entry_bconin(chardev::DEV_PRN),
            R::Bcostat0 => entry(chardev::DEV_PRN, |d| d.bcostat()),
            R::Bconout0 => entry(chardev::DEV_PRN, |d| d.bconout(what as u8)),
            R::Bconstat1 => entry(chardev::DEV_AUX, |d| d.bconstat()),
            R::Bconin1 => entry_bconin(chardev::DEV_AUX),
            R::Bcostat1 => entry(chardev::DEV_AUX, |d| d.bcostat()),
            R::Bconout1 => entry(chardev::DEV_AUX, |d| d.bconout(what as u8)),
            R::Bconstat2 => entry(chardev::DEV_CON, |d| d.bconstat()),
            R::Bconin2 => entry_bconin(chardev::DEV_CON),
            R::Bcostat2 => entry(chardev::DEV_CON, |d| d.bcostat()),
            R::Bconout2 => entry(chardev::DEV_CON, |d| d.bconout(what as u8)),
            R::Bconstat3 => entry(chardev::DEV_MIDI, |d| d.bconstat()),
            R::Bconin3 => entry_bconin(chardev::DEV_MIDI),
            R::Bconout3 => entry(chardev::DEV_MIDI, |d| d.bconout(what as u8)),
            R::Bcostat4 => entry(chardev::DEV_IKBD, |d| d.bcostat()),
            R::Bcostat3 => entry(chardev::DEV_MIDI, |d| d.bcostat()),
            R::Bconout4 => entry(chardev::DEV_IKBD, |d| d.bconout(what as u8)),
            R::Bconout5 => entry(chardev::DEV_RAWCON, |d| d.bconout(what as u8)),
        }
    }
}

/// `f` on the device entry of table slot `dev`.
fn entry(dev: u16, f: impl FnOnce(&dyn chardev::CharDevice) -> Long) -> Long {
    chardev::slot_entry(dev).map_or(0, f)
}

/// A stub's `bconin`: the entry's blocking read, which gives way to the
/// running process's `kbdvec` hook as the trap's does
/// (`chardev::bconin_handle`): the stub's `svc` restarts after the hook ran.
/// Nothing is consumed before the byte arrives, so the restart has no side
/// effect (contract 9.8 and open point 8: the stub's `svc` is an ordinary
/// trap, also inside a slot upcall).
fn entry_bconin(dev: u16) -> Long {
    match chardev::slot_entry(dev) {
        Some(d) => match d.bconin_restartable() {
            Some(v) => v,
            None => {
                crate::xbios::kbdvecs::request_restart();
                0
            }
        },
        None => 0,
    }
}

/// The boot contents of the four tables (`bconstat_init` .. `bconout_init`,
/// `references/emutos/bios/chardev.c:30-45`, with slot 1 from
/// `init_bconmap`, `references/emutos/bios/serport.c:997-1001`): the IKBD and
/// MIDI status routines are swapped in `bcostat_vec` (`chardev.c:40`).
const DEFAULTS: [[Routine; NUM_CHAR_VECS]; 4] = {
    use Routine as R;
    [
        [R::CharDummy, R::Bconstat1, R::Bconstat2, R::Bconstat3, R::CharDummy, R::CharDummy, R::CharDummy, R::CharDummy],
        [R::Bconin0, R::Bconin1, R::Bconin2, R::Bconin3, R::CharDummy, R::CharDummy, R::CharDummy, R::CharDummy],
        [R::Bcostat0, R::Bcostat1, R::Bcostat2, R::Bcostat4, R::Bcostat3, R::CharDummy, R::CharDummy, R::CharDummy],
        [R::Bconout0, R::Bconout1, R::Bconout2, R::Bconout3, R::Bconout4, R::Bconout5, R::CharoutDummy, R::CharoutDummy],
    ]
};

/// The routine cell `handle` (0..7) of table `t` holds at load.
pub const fn default_routine(t: Table, handle: usize) -> Routine {
    DEFAULTS[t.index()][handle]
}

/// The value cell `handle` (0..7) of table `t` holds at load.
pub const fn default_value(t: Table, handle: usize) -> u32 {
    default_routine(t, handle).stub_va() as u32
}

// ─── The stubs ───────────────────────────────────────────────────────────

/// EL0 VA of the stub area in the shared stub page (`mmu::STUB_PAGE_VA`),
/// after the reset entry (`loader::RESET_STUB_AREA_VA`, the last area before
/// TASK/BIOS22): one stub per [`Routine`], 32 bytes each.
pub const BCONVEC_STUB_AREA_VA: u64 = STUB_PAGE_VA + 0xA0;

/// Size of the [`BCONVEC_STUB_AREA_VA`] region, in bytes (20 x 32).
pub const BCONVEC_STUB_AREA_SIZE: u64 = 0x280;

const _: () = assert!(BCONVEC_STUB_AREA_VA >= RESET_STUB_AREA_VA + RESET_STUB_AREA_SIZE);
const _: () = assert!(BCONVEC_STUB_AREA_VA + BCONVEC_STUB_AREA_SIZE <= STUB_PAGE_VA + PAGE_SIZE);

/// `Ssystem` mode the stubs issue — the NewTOS-own block 2000-2999
/// (`docs/api/gemdos/154-ssystem.md`; R3: one mode, the stub id as argument).
pub const S_NEWTOS_BCONVEC: u16 = 2024;

/// Bytes per stub in the stub area.
const STUB_STRIDE: u64 = 32;

/// The stub of routine `id`. Entered like any cell routine (AAPCS64: `x0` =
/// handle, `x1` = `what` for a `Bconout` cell), it calls
/// `Ssystem(2024, id, x0, x1)` and returns that result to its caller.
///
/// ```text
///   aa0103e3  mov x3, x1        ; arg3 = what
///   aa0003e2  mov x2, x0        ; arg2 = handle
///   d2800001  mov x1, #id       ; arg1 = stub id (| id << 5)
///   d280fd00  mov x0, #2024     ; mode S_NEWTOS_BCONVEC
///   d2802a88  mov x8, #0x154    ; Ssystem
///   d4000021  svc #1
///   d65f03c0  ret
/// ```
///
/// Encodings checked with clang (`-target aarch64-unknown-none-elf`) +
/// llvm-objdump (`mov x1, #19` = `d2800261`).
const fn stub_code(id: u32) -> [u32; 7] {
    [
        0xAA01_03E3,
        0xAA00_03E2,
        0xD280_0001 | (id << 5),
        0xD280_0000 | ((S_NEWTOS_BCONVEC as u32) << 5),
        0xD280_2A88,
        0xD400_0021,
        0xD65F_03C0,
    ]
}

const _: () = assert!(NUM_ROUTINES as u64 * STUB_STRIDE <= BCONVEC_STUB_AREA_SIZE);
const _: () = assert!(4 * stub_code(0).len() as u64 <= STUB_STRIDE);
const _: () = assert!(Routine::Bconout5.stub_va() <= u32::MAX as u64);
const _: () = assert!(stub_code(0)[3] == 0xD280_FD00);
const _: () = assert!(stub_code(19)[2] == 0xD280_0261);
const _: () = assert!(Routine::Bconout5 as usize == NUM_ROUTINES - 1);

/// Write the 20 stubs into the shared stub page `page` (the kernel alias of
/// the whole page) — once, by `loader::ensure_stub_page`.
pub fn write_stubs(page: &mut [u8]) {
    page[(BCONVEC_STUB_AREA_VA - STUB_PAGE_VA) as usize..][..BCONVEC_STUB_AREA_SIZE as usize].fill(0);
    for r in Routine::ALL {
        write_stub_code(page, r.stub_va() - USER_VA_BASE, &stub_code(r as u32));
    }
}

/// Write the 32 cells of a freshly loaded process's page 0 `page0` (the
/// kernel alias; EmuTOS `chardev_init`, `references/emutos/bios/chardev.c:62-75`,
/// and `init_bconmap`): little-endian LONGs at addresses 2 mod 4.
pub fn write_cells(page0: &mut [u8]) {
    for t in Table::ALL {
        for h in 0..NUM_CHAR_VECS {
            let at = t.cell_addr(h);
            page0[at..at + 4].copy_from_slice(&default_value(t, h).to_le_bytes());
        }
    }
}

/// `S_NEWTOS_BCONVEC` (2024): `arg1` = the stub id, `arg2` = the handle,
/// `arg3` = the `Bconout` WORD. Runs the routine's native behaviour
/// ([`Routine`]); `EINVFN` for an id that names no routine.
pub fn s_newtos_bconvec(args: &TrapArgs) -> Long {
    match Routine::from_id(args.arg_u64(1)) {
        Some(r) => r.native(args.arg_u16(3)),
        None => EINVFN,
    }
}

// ─── The cells of a process ──────────────────────────────────────────────

/// The running process's slot, when a host is installed (EmuTOS' boot gate
/// `CHARDEV_AVAILABLE`, `references/emutos/bios/bios.c:920-921`: before it no
/// cell is read).
fn running() -> Option<usize> {
    crate::host::host()?;
    slot_for(current())
}

/// Cell `handle` of table `t` in process `slot`'s page 0, or `None` for a
/// handle that reads no cell (above [`LAST_CELL_HANDLE`]; a negative WORD is
/// one as well).
fn cell(slot: usize, t: Table, handle: u16) -> Option<u32> {
    if handle > LAST_CELL_HANDLE {
        return None;
    }
    let p0 = mmu::page0_kva(slot)?;
    let at = t.cell_addr(handle as usize);
    // SAFETY: `p0` is the kernel alias of the slot's 4-KiB page 0 and the cell
    // lies inside it (`at + 4 <= 0x59E`). Read as four bytes (no alignment
    // needed: the cells are at 2 mod 4), volatile because the program may
    // rewrite it at any time in super state.
    let b = unsafe { core::ptr::read_volatile(p0.add(at) as *const [u8; 4]) };
    Some(u32::from_le_bytes(b))
}

/// The value of process `slot`'s cell `handle` of table `t` when it is
/// **patched** — not its default stub (S10: a 32-bit compare, never a
/// dereference); `None` when it holds the default or is no cell.
pub fn patched(slot: usize, t: Table, handle: u16) -> Option<u32> {
    let v = cell(slot, t, handle)?;
    (v != default_value(t, handle as usize)).then_some(v)
}

/// Does process `slot` have a patched cell a call can read (handles 0..5)?
fn any_patched(slot: usize) -> bool {
    Table::ALL
        .iter()
        .any(|&t| (0..=LAST_CELL_HANDLE).any(|h| patched(slot, t, h).is_some()))
}

/// A class K call site (contract 9.2): the caller passes cell `handle` of
/// table `t` natively; if the running process patched it, warn once per
/// table and process (9.7).
pub fn note_native(t: Table, handle: u16, caller: NativeCaller) {
    if let Some(slot) = running() {
        if let Some(v) = patched(slot, t, handle) {
            hooks::note_passed_natively(slot, t, u64::from(v), caller);
        }
    }
}

/// The AES form dialog's bell, `Bconout(2, 0x07)` on EmuTOS
/// (`references/emutos/aes/gemfmlib.c:333`), which passes `bconout_vec[2]`:
/// class K (`crate::aes::form`), native, a patched cell warned.
pub fn note_form_bell() {
    note_native(Table::Bconout, chardev::DEV_CON, NativeCaller::FormBell);
}

/// The VDI's VT52 writer of the alpha escapes: EmuTOS `bios_conws` sends each
/// byte through `Bconout(2, c)` (`references/emutos/vdi/vdi_esc.c:39-43`) and
/// so through `bconout_vec[2]`; NewTOS writes the automaton directly
/// (`crate::vdi::escape`): class K, a patched cell warned.
pub fn note_vt52_writer() {
    note_native(Table::Bconout, chardev::DEV_CON, NativeCaller::VdiEscape);
}

/// The VDI locator/string key poll: EmuTOS `Bconstat(2)`, then `Bconin(2)`
/// (`references/emutos/vdi/vdi_mouse.c:210-211`, `vdi/vdi_input.c:219-220`);
/// NewTOS reads the host key ring (`crate::vdi::input`): class K, a patched
/// `bconstat_vec[2]` or `bconin_vec[2]` warned.
pub fn note_key_poll() {
    note_native(Table::Bconstat, chardev::DEV_CON, NativeCaller::VdiKeyPoll);
    note_native(Table::Bconin, chardev::DEV_CON, NativeCaller::VdiKeyPoll);
}

// ─── Requests to the kernel ──────────────────────────────────────────────

/// A patched routine to call: its EL0 VA (the cell, zero-extended) and the
/// arguments for `x0`/`x1` (contract 9.3).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct SlotCall {
    /// The routine (the cell's value).
    pub va: u64,
    /// `x0`, `x1`: handle and `what` for a `Bconout` cell, else 0.
    pub args: [u64; 2],
}

/// What the kernel must do before the current call can go on — posted by the
/// call, taken by the trap handler after the dispatch ([`take_request`]).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Request {
    /// Class T: call the routine in super state; its `Psigreturn` answers the
    /// BIOS call with the low 32 bits of the routine's `x0`, sign-extended
    /// (`Disposition::BconReturn`).
    Trap(SlotCall),
    /// Class G: call the routine in super state; its `Psigreturn` resumes the
    /// suspended call with the routine's `x0` ([`resume`],
    /// `Disposition::ConsoleResume`).
    Console(SlotCall),
    /// Class G: a blocking read gave way to the process's `kbdvec` hook —
    /// deliver the next hook byte (`Disposition::ConsoleResume`), then resume
    /// the suspended call; with nothing to deliver, resume it at once.
    GiveWay,
}

const REQ_NONE: u8 = 0;
const REQ_TRAP: u8 = 1;
const REQ_CONSOLE: u8 = 2;
const REQ_GIVE_WAY: u8 = 3;

/// The posted request (one at a time: the trap handler takes it before the
/// next call can post one; single CPU, trap context).
static REQ_KIND: AtomicU8 = AtomicU8::new(REQ_NONE);
static REQ_VA: AtomicU64 = AtomicU64::new(0);
static REQ_A0: AtomicU64 = AtomicU64::new(0);
static REQ_A1: AtomicU64 = AtomicU64::new(0);
/// The routine's `x0`, for the call [`resume`] polls.
static REPLY: AtomicU64 = AtomicU64::new(0);

fn post(r: Request) {
    let (kind, c) = match r {
        Request::Trap(c) => (REQ_TRAP, c),
        Request::Console(c) => (REQ_CONSOLE, c),
        Request::GiveWay => (REQ_GIVE_WAY, SlotCall { va: 0, args: [0, 0] }),
    };
    REQ_VA.store(c.va, Ordering::Relaxed);
    REQ_A0.store(c.args[0], Ordering::Relaxed);
    REQ_A1.store(c.args[1], Ordering::Relaxed);
    REQ_KIND.store(kind, Ordering::Release);
}

/// Has the call just dispatched posted a request (not taken yet)? For the
/// kernel's argument trace, which then records the call without its
/// placeholder result.
pub fn request_posted() -> bool {
    REQ_KIND.load(Ordering::Acquire) != REQ_NONE
}

/// Take the request the call just dispatched posted, if any. The call's own
/// result is then a placeholder the kernel discards.
pub fn take_request() -> Option<Request> {
    let kind = REQ_KIND.swap(REQ_NONE, Ordering::AcqRel);
    let c = SlotCall {
        va: REQ_VA.load(Ordering::Relaxed),
        args: [REQ_A0.load(Ordering::Relaxed), REQ_A1.load(Ordering::Relaxed)],
    };
    match kind {
        REQ_TRAP => Some(Request::Trap(c)),
        REQ_CONSOLE => Some(Request::Console(c)),
        REQ_GIVE_WAY => Some(Request::GiveWay),
        _ => None,
    }
}

// ─── Class T: the BIOS trap ──────────────────────────────────────────────

/// The BIOS trap of an EL0 program (class T, contract 9.2 first row):
/// `Bconstat` (1), `Bconin` (2), `Bconout` (3), `Bcostat` (8) on a handle
/// whose cell the running process patched post [`Request::Trap`] and return
/// `true`; the dispatcher then answers a placeholder and the native path
/// never runs. `false` for every other call: the native dispatch follows.
/// `Bcostat` reads cell `handle` itself — the IKBD/MIDI swap is in the cells'
/// contents (`references/emutos/bios/bios.c:1161`).
pub fn trap(args: &TrapArgs) -> bool {
    let t = match args.func_id() {
        0x01 => Table::Bconstat,
        0x02 => Table::Bconin,
        0x03 => Table::Bconout,
        0x08 => Table::Bcostat,
        _ => return false,
    };
    if !args.space.is_user() {
        return false;
    }
    let Some(slot) = running() else {
        return false;
    };
    let handle = args.arg_u16(0);
    let Some(va) = patched(slot, t, handle) else {
        return false;
    };
    let a = match t {
        Table::Bconout => [u64::from(handle), u64::from(args.arg_u16(1))],
        _ => [0, 0],
    };
    post(Request::Trap(SlotCall { va: u64::from(va), args: a }));
    true
}

/// The BIOS dispatcher's arm for the four character calls: [`trap`], else
/// the native call `native` (`crate::bios::chardev`). The placeholder `0` of
/// a served call is discarded by the trap handler.
pub fn trap_or(args: &TrapArgs, native: fn(&TrapArgs) -> Long) -> Long {
    if trap(args) { 0 } else { native(args) }
}

// ─── Class G: the resumable console calls ────────────────────────────────

/// How a console call reaches the cells (built by [`run`] / [`run_native`]).
#[derive(Clone, Copy, Debug)]
pub(crate) struct Ctx {
    /// The running process, whose cells are read.
    slot: Option<usize>,
    /// A patched cell is called (the call may stop) — else passed natively.
    served: bool,
    /// The class K caller to warn for when a patched cell is passed natively.
    caller: Option<NativeCaller>,
}

impl Ctx {
    /// The routine to call for cell `handle` of table `t`: `Some` when the
    /// cell is patched and this call serves it; a patched cell passed
    /// natively by a class K caller is warned about here.
    fn served_cell(self, t: Table, handle: u16) -> Option<u64> {
        let slot = self.slot?;
        let v = patched(slot, t, handle)?;
        if self.served {
            return Some(u64::from(v));
        }
        if let Some(c) = self.caller {
            hooks::note_passed_natively(slot, t, u64::from(v), c);
        }
        None
    }

    /// `Bconstat(dev)` (`references/emutos/bios/bios.c:914-934`).
    pub(crate) async fn bconstat(self, dev: u16) -> Long {
        if let Some(va) = self.served_cell(Table::Bconstat, dev) {
            return call(va, [0, 0]).await;
        }
        chardev::bconstat_handle(dev)
    }

    /// `Bconin(dev)` that never gives way to a `kbdvec` hook (the reads of
    /// `conbrk` and `cgets`, which may already have stored keys).
    pub(crate) async fn bconin(self, dev: u16) -> Long {
        if let Some(va) = self.served_cell(Table::Bconin, dev) {
            return call(va, [0, 0]).await;
        }
        chardev::device(dev).map_or(0, |d| d.bconin())
    }

    /// `Bconin(dev)` for a read with no side effect before its byte: `None`
    /// when the native read has to give way to the running process's
    /// `kbdvec` hook and this call is native (the caller requests the restart
    /// of the trap, KEYS02). A served call never restarts: it stops for the
    /// hook ([`Request::GiveWay`]) and reads again afterwards.
    pub(crate) async fn bconin_give_way(self, dev: u16) -> Option<Long> {
        if let Some(va) = self.served_cell(Table::Bconin, dev) {
            return Some(call(va, [0, 0]).await);
        }
        let Some(d) = chardev::device(dev) else {
            return Some(0);
        };
        loop {
            match d.bconin_restartable() {
                Some(v) => return Some(v),
                None if self.served => {
                    Wait::new(Request::GiveWay).await;
                }
                None => return None,
            }
        }
    }

    /// `Bconout(dev, what)` with the whole WORD `what` for a routine
    /// (`references/emutos/bdos/console.c:263-273`); natively its low byte.
    pub(crate) async fn bconout(self, dev: u16, what: u16) -> Long {
        if let Some(va) = self.served_cell(Table::Bconout, dev) {
            return call(va, [u64::from(dev), u64::from(what)]).await;
        }
        chardev::device(dev).map_or(0, |d| d.bconout(what as u8))
    }

    /// `Bcostat(handle)`: cell `handle`, natively with the IKBD/MIDI swap
    /// (`chardev::bcostat_handle`).
    pub(crate) async fn bcostat(self, handle: u16) -> Long {
        if let Some(va) = self.served_cell(Table::Bcostat, handle) {
            return call(va, [0, 0]).await;
        }
        chardev::bcostat_handle(handle)
    }
}

/// Call routine `va` with `args` and answer the low 32 bits of its `x0`,
/// sign-extended (contract 9.3).
async fn call(va: u64, args: [u64; 2]) -> Long {
    Wait::new(Request::Console(SlotCall { va, args })).await as u32 as i32
}

/// The one point where a served call stops: the first poll posts the request
/// and stops; the next poll (by [`resume`]) answers the routine's `x0`.
struct Wait {
    request: Option<Request>,
}

impl Wait {
    fn new(r: Request) -> Wait {
        Wait { request: Some(r) }
    }
}

impl Future for Wait {
    type Output = u64;

    fn poll(mut self: Pin<&mut Self>, _cx: &mut Context<'_>) -> Poll<u64> {
        match self.request.take() {
            Some(r) => {
                post(r);
                Poll::Pending
            }
            None => Poll::Ready(REPLY.load(Ordering::Acquire)),
        }
    }
}

fn poll_once<F: Future + ?Sized>(f: Pin<&mut F>) -> Poll<F::Output> {
    let mut cx = Context::from_waker(Waker::noop());
    f.poll(&mut cx)
}

/// Run a console call a native caller cannot interrupt to its end: every
/// await is ready at once, because a call that is not served never builds a
/// [`Wait`].
pub(crate) fn run_to_end<F: Future>(f: F) -> F::Output {
    let f = core::pin::pin!(f);
    match poll_once(f) {
        Poll::Ready(v) => v,
        // A native `Ctx` passes every cell natively and never builds a
        // `Wait`, the only future that is ever pending.
        Poll::Pending => unreachable!("a native console call stopped"),
    }
}

/// Run a GEMDOS console or device call (class G) built by `make` from the
/// [`Ctx`] it is to use. An EL0 caller (`space`) whose process has a patched
/// cell gets a served call: it may stop at a patched cell — the request is
/// posted, its state kept for [`resume`], and the placeholder `0` returned
/// (the kernel discards it). Otherwise the call is native and runs to its end
/// here, on the kernel stack, as before TASK/BIOS22.
pub(crate) fn run<F>(space: Space, make: impl FnOnce(Ctx) -> F) -> Long
where
    F: Future<Output = Long> + 'static,
{
    let slot = running();
    if let Some(s) = slot.filter(|&s| space.is_user() && any_patched(s)) {
        let mut f: Parked = Box::pin(make(Ctx { slot: Some(s), served: true, caller: None }));
        return match poll_once(f.as_mut()) {
            Poll::Ready(v) => v,
            Poll::Pending => {
                park(s, depth_of(s), f);
                0
            }
        };
    }
    run_to_end(make(Ctx { slot, served: false, caller: None }))
}

/// Run a console call for a class K caller (`v_curtext`'s `Crawio`):
/// native, a patched cell it passes warned once per table and process (9.7).
pub(crate) fn run_native<F>(caller: NativeCaller, make: impl FnOnce(Ctx) -> F) -> Long
where
    F: Future<Output = Long>,
{
    run_to_end(make(Ctx { slot: running(), served: false, caller: Some(caller) }))
}

/// The result of resuming a suspended call.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Step {
    /// The call finished: its result for `x0`.
    Done(Long),
    /// The call stopped again: what the kernel must do next.
    Suspended(Request),
}

/// Resume process `slot`'s call suspended at upcall depth `depth` (the depth
/// its upcall was delivered at, `Psigreturn`'s top level) with the routine's
/// `x0` (ignored after a [`Request::GiveWay`]).
pub fn resume(slot: usize, depth: usize, x0: u64) -> Step {
    let Some(mut f) = take_parked(slot, depth) else {
        // No suspended call at this level: the disposition is only stored
        // for a delivery after `park`, and a dying process loses both
        // together (`release_slot`), so this is not reached.
        return Step::Done(0);
    };
    REPLY.store(x0, Ordering::Release);
    match poll_once(f.as_mut()) {
        Poll::Ready(v) => Step::Done(v),
        Poll::Pending => {
            park(slot, depth, f);
            Step::Suspended(take_request().unwrap_or(Request::GiveWay))
        }
    }
}

/// A suspended call: the compiler's state machine of its `async fn`.
type Parked = Pin<Box<dyn Future<Output = Long>>>;

/// Suspended calls per process and upcall depth.
struct Store {
    busy: AtomicBool,
    cells: UnsafeCell<[[Option<Parked>; MAX_UPCALL_NEST]; MAX_PROCESSES]>,
}

// SAFETY: every access goes through `with_store`, which holds `busy`; in the
// kernel it runs only in trap context on the single CPU, never in an
// interrupt.
unsafe impl Sync for Store {}

static STORE: Store = Store {
    busy: AtomicBool::new(false),
    cells: UnsafeCell::new([const { [const { None }; MAX_UPCALL_NEST] }; MAX_PROCESSES]),
};

fn with_store<R>(f: impl FnOnce(&mut [[Option<Parked>; MAX_UPCALL_NEST]; MAX_PROCESSES]) -> R) -> R {
    while STORE
        .busy
        .compare_exchange_weak(false, true, Ordering::Acquire, Ordering::Relaxed)
        .is_err()
    {
        core::hint::spin_loop();
    }
    // SAFETY: `busy` is held; `f` never re-enters this module's store.
    let r = f(unsafe { &mut *STORE.cells.get() });
    STORE.busy.store(false, Ordering::Release);
    r
}

/// The upcall depth of `slot` now: the level the next delivery pushes.
fn depth_of(slot: usize) -> usize {
    PROCESS_TABLE[slot].upcall_depth.load(Ordering::Acquire) as usize
}

/// Keep `f` for [`resume`] at `depth`. At the nesting limit there is no
/// level: the kernel's delivery ends the process with `Pterm(-998)`
/// (contract 9.5), and the call is dropped here.
fn park(slot: usize, depth: usize, f: Parked) {
    if slot >= MAX_PROCESSES || depth >= MAX_UPCALL_NEST {
        return;
    }
    let old = with_store(|c| c[slot][depth].replace(f));
    drop(old);
}

fn take_parked(slot: usize, depth: usize) -> Option<Parked> {
    if slot >= MAX_PROCESSES || depth >= MAX_UPCALL_NEST {
        return None;
    }
    with_store(|c| c[slot][depth].take())
}

/// Drop every call suspended for `slot` — process exit (`free_slot`): the
/// routines lived in the address space that is going away.
pub fn release_slot(slot: usize) {
    if slot >= MAX_PROCESSES {
        return;
    }
    let calls: [Option<Parked>; MAX_UPCALL_NEST] =
        with_store(|c| core::mem::replace(&mut c[slot], [const { None }; MAX_UPCALL_NEST]));
    drop(calls);
}

/// Is a call suspended for `slot` at `depth`? (host tests)
pub fn is_suspended(slot: usize, depth: usize) -> bool {
    slot < MAX_PROCESSES && depth < MAX_UPCALL_NEST && with_store(|c| c[slot][depth].is_some())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn the_tables_hold_emutos_equality_classes() {
        // `char_dummy` x12 across three tables, `charout_dummy` x2, every
        // other routine once (contract 9.1, case B01).
        let mut count = [0usize; NUM_ROUTINES];
        for t in Table::ALL {
            for h in 0..NUM_CHAR_VECS {
                count[default_routine(t, h) as usize] += 1;
            }
        }
        assert_eq!(count[Routine::CharDummy as usize], 12);
        assert_eq!(count[Routine::CharoutDummy as usize], 2);
        for r in &Routine::ALL[2..] {
            assert_eq!(count[*r as usize], 1, "{r:?}");
        }
        assert_eq!(default_routine(Table::Bcostat, 3), Routine::Bcostat4);
        assert_eq!(default_routine(Table::Bcostat, 4), Routine::Bcostat3);
    }

    #[test]
    fn stubs_are_distinct_and_in_their_area() {
        for (i, r) in Routine::ALL.iter().enumerate() {
            assert_eq!(*r as usize, i);
            assert_eq!(Routine::from_id(i as u64), Some(*r));
            let va = r.stub_va();
            assert!(va >= BCONVEC_STUB_AREA_VA && va + 28 <= BCONVEC_STUB_AREA_VA + BCONVEC_STUB_AREA_SIZE);
            assert_eq!(stub_code(i as u32)[2], 0xD280_0001 | ((i as u32) << 5));
        }
        assert_eq!(Routine::from_id(NUM_ROUTINES as u64), None);
    }

    #[test]
    fn cells_lie_in_their_tables() {
        assert_eq!(Table::Bconout.cell_addr(7) + 4, 0x59E);
        for t in Table::ALL {
            assert_eq!(t.addr() % 4, 2);
        }
    }
}
