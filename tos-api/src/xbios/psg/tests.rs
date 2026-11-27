//! Host tests of the call-level PSG (TASK/SND06): every value is the pinned
//! oracle's, profile Falcon-TC, as `tosdump/probes/psprobe.c` measured it
//! (`measurements/measurement-2026-11-27-snd06/oracle-falcontc/PSPROBE.LOG`;
//! the line ids A01 … F20 of that log are named at each assertion).

use super::*;

/// The sound backend's test lock: it serialises this module's tests with
/// the sound tests (a bell starts a tone there) and resets both states.
fn lock(sound_available: bool) -> std::sync::MutexGuard<'static, ()> {
    let g = crate::xbios::sound::tests::lock(sound_available);
    reset_for_test();
    g
}

fn rd(r: u16) -> u8 {
    giaccess(0, r) as u8
}

const QUERY: u64 = u64::MAX; // Dosound(-1) as the LP64 binding passes it

/// Run `n` 50 Hz steps through the tick (`_hz_200` in steps of 4).
fn steps(n: u32) {
    let now = with(|p| p.last_hz);
    for i in 1..=n {
        tick(now + 4 * i);
    }
}

/// Install `script` and follow register `reg` and the pointer step by step:
/// entry `k` is the state after step `k + 1`, the pointer as an offset into
/// the script (`None` = NULL).
fn trace(script: &[u8], reg: u16, n: u32) -> Vec<(u8, Option<u64>)> {
    let base = script.as_ptr() as u64;
    assert_eq!(dosound(base), 0);
    (0..n)
        .map(|_| {
            steps(1);
            let p = dosound(QUERY) as u64;
            (rd(reg), (p != 0).then(|| p - base))
        })
        .collect()
}

// ─── Part A: the boot state ──────────────────────────────────────────────

#[test]
fn boot_registers_and_pointer_as_the_oracle() {
    let _g = lock(false);
    // A01 (falcontc): all 0 but register 7 (0xC0) and port A (0x27, O6).
    let regs: Vec<u8> = (0..16).map(rd).collect();
    assert_eq!(regs, [0, 0, 0, 0, 0, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x27, 0]);
    // A02: the idle pointer is NULL.
    assert_eq!(dosound(QUERY), 0);
}

// ─── Part B: what a write returns and what a register keeps ──────────────

#[test]
fn a_write_returns_the_byte_a_later_read_the_kept_bits() {
    let _g = lock(false);
    // B00-B15: the masks of the later read; the write returns the byte.
    let kept: [u8; 16] = [0xFF, 0x0F, 0xFF, 0x0F, 0xFF, 0x0F, 0x1F, 0xFF, 0x1F, 0x1F, 0x1F, 0xFF, 0xFF, 0x0F, 0xFF, 0xFF];
    for r in (0..16u16).filter(|&r| r != 14) {
        for v in [0xFFu16, 0x55, 0xAA, 0x00] {
            assert_eq!(giaccess(v, r | 0x80), i64::from(v), "write r{r} {v:02x}");
            assert_eq!(rd(r), v as u8 & kept[r as usize], "read r{r} after {v:02x}");
        }
    }
}

#[test]
fn giaccess_ignores_the_data_high_byte_and_reg_bits_4_to_6() {
    let _g = lock(false);
    // C01: Giaccess(0xFF12, 0x80) = 0x12, register 0 reads 0x12.
    assert_eq!(giaccess(0xFF12, 0x80), 0x12);
    assert_eq!(rd(0), 0x12);
    // C02: 0x90 writes register 0; C03: 0xF2 writes register 2.
    assert_eq!(giaccess(0x0021, 0x90), 0x21);
    assert_eq!(rd(0), 0x21);
    assert_eq!(giaccess(0x0043, 0xF2), 0x43);
    assert_eq!(rd(2), 0x43);
    // C04: 0x17 and 0x47 read register 7, 0x7E port A, 0x30 register 0.
    assert_eq!(giaccess(0, 0x17), 0xC0);
    assert_eq!(giaccess(0, 0x47), 0xC0);
    assert_eq!(giaccess(0, 0x7E), 0x27);
    assert_eq!(giaccess(0, 0x30), 0x21);
    // C05: without the write bit nothing is stored.
    assert_eq!(giaccess(0x005A, 0x00), 0x21);
    assert_eq!(rd(0), 0x21);
}

// ─── Part D: port A ──────────────────────────────────────────────────────

#[test]
fn ongibit_ors_offgibit_ands_the_low_byte() {
    let _g = lock(false);
    // (on = Ongibit / off = Offgibit, mask, port A after), D01-D07.
    let seq = [
        (true, 0, 0x27),
        (false, 0xFFFF, 0x27),
        (true, 0x40, 0x67),
        (false, !0x40, 0x27),
        (true, 0x0140, 0x67),
        (false, 0x00BF, 0x27),
        (false, 0xFF27, 0x27),
    ];
    for (i, (on, m, want)) in seq.into_iter().enumerate() {
        let r = if on { ongibit(m) } else { offgibit(m) };
        assert_eq!(r, 0, "void");
        assert_eq!(rd(14), want, "D0{}", i + 1);
    }
}

// ─── Part F: the interpreter ─────────────────────────────────────────────

#[test]
fn a_delay_of_n_runs_the_next_commands_n_plus_one_steps_later() {
    let _g = lock(false);
    // F01: delay 0 ends the script after the first write.
    let s = [0u8, 0x5A, 0xFF, 0, 0, 0xA5, 0xFF, 0];
    assert_eq!(trace(&s, 0, 3), [(0x5A, None), (0x5A, None), (0x5A, None)]);
    // F02-F04: delay n, the second write n + 1 steps after the first, then NULL.
    for n in [1u8, 2, 5] {
        steps(2);
        giaccess(0, 0x80);
        let s = [0u8, 0x5A, 0xFF, n, 0, 0xA5, 0xFF, 0];
        let t = trace(&s, 0, u32::from(n) + 3);
        for (k, e) in t.iter().enumerate().take(usize::from(n) + 1) {
            assert_eq!(*e, (0x5A, Some(4)), "n={n} step {k}");
        }
        assert_eq!(t[usize::from(n) + 1], (0xA5, None), "n={n}");
    }
}

#[test]
fn several_writes_and_a_delay_in_one_step() {
    let _g = lock(false);
    // F05: s0 01/+4, s4 03/+10, s6 04/null.
    let s = [0u8, 0x01, 0xFF, 3, 0, 0x02, 0, 0x03, 0xFE, 1, 0, 0x04, 0xFF, 0];
    let t = trace(&s, 0, 8);
    assert_eq!(t[0], (0x01, Some(4)));
    assert_eq!(t[3], (0x01, Some(4)));
    assert_eq!(t[4], (0x03, Some(10)));
    assert_eq!(t[5], (0x03, Some(10)));
    assert_eq!(t[6], (0x04, None));
}

#[test]
fn the_ramp_wraps_at_8_bits_and_goes_on_after_its_end_value() {
    let _g = lock(false);
    // F06: f8/+2, 00/+2, 08/+2, 10/+6, 10/+8, (delay), 99/null.
    let s = [0x80u8, 0xF0, 0x81, 0, 8, 0x10, 0xFF, 1, 0, 0x99, 0xFF, 0];
    let t = trace(&s, 0, 7);
    assert_eq!(
        t,
        [
            (0xF8, Some(2)),
            (0x00, Some(2)),
            (0x08, Some(2)),
            (0x10, Some(6)),
            (0x10, Some(8)),
            (0x10, Some(8)),
            (0x99, None)
        ]
    );
}

#[test]
fn a_ramp_that_never_reaches_its_end_repeats_and_sndtmp_survives_the_script() {
    let _g = lock(false);
    // F07: increment 0, end unreachable: 05/+2 for ever.
    let s = [0x80u8, 0x05, 0x81, 0, 0, 0x06, 0xFF, 0];
    assert!(trace(&s, 0, 20).iter().all(|&e| e == (0x05, Some(2))));
    assert_eq!(dosound(0), s.as_ptr() as i64 + 2, "F07 end=+2");
    // F08: a 0x81 without a 0x80 starts from the last sndtmp (5).
    giaccess(0, 0x80);
    let s = [0x81u8, 0, 1, 0x08, 0xFF, 0];
    let t = trace(&s, 0, 4);
    assert_eq!(t, [(0x06, Some(0)), (0x07, Some(0)), (0x08, Some(4)), (0x08, None)]);
}

#[test]
fn a_ramp_on_register_7_has_no_mixer_mask() {
    let _g = lock(false);
    // F09: 3f/+2, 40/+6, 40/null — the port bits are overwritten.
    let s = [0x80u8, 0x3E, 0x81, 7, 1, 0x40, 0xFF, 0];
    assert_eq!(trace(&s, 7, 3), [(0x3F, Some(2)), (0x40, Some(6)), (0x40, None)]);
}

#[test]
fn script_register_numbers_16_to_0x7f_are_dropped() {
    let _g = lock(false);
    giaccess(0x11, 0x80);
    // F10/F11: only the marker in register 2 lands.
    let s = [0x10u8, 0x5A, 0x7F, 0xA5, 0x1F, 0x3C, 2, 0x77, 0xFF, 0];
    assert_eq!(trace(&s, 2, 1), [(0x77, None)]);
    let regs: Vec<u8> = (0..16).map(rd).collect();
    assert_eq!(regs, [0x11, 0, 0x77, 0, 0, 0, 0, 0xC0, 0, 0, 0, 0, 0, 0, 0x27, 0]);
}

#[test]
fn a_script_writes_register_7_through_the_mixer_mask() {
    let _g = lock(false);
    // F12/F13: 0x00 onto 0xC0 keeps the port bits.
    assert_eq!(trace(&[7, 0x00, 0xFF, 0], 7, 1), [(0xC0, None)]);
    // F14/F15: 0xFF onto 0x00 sets only the tone and noise bits.
    giaccess(0x00, 0x87);
    assert_eq!(trace(&[7, 0xFF, 0xFF, 0], 7, 1), [(0x3F, None)]);
}

#[test]
fn dosound_queries_installs_and_stops() {
    let _g = lock(false);
    let s = [0u8, 0x11, 0xFF, 40, 0, 0x22, 0xFF, 0];
    let base = s.as_ptr() as u64;
    // F16: NULL before, the query (-1, -2) gives the table.
    assert_eq!(dosound(base), 0);
    assert_eq!(dosound(QUERY) as u64, base);
    assert_eq!(dosound((-2i64) as u64) as u64, base);
    steps(2);
    assert_eq!(dosound(QUERY) as u64, base + 4);
    assert_eq!(rd(0), 0x11);
    // Dosound(NULL) returns the position and stops the script.
    assert_eq!(dosound(0) as u64, base + 4);
    assert_eq!(dosound(QUERY), 0);
    // F17: nothing runs after NULL.
    steps(2);
    assert_eq!(rd(0), 0x11);
    // O3: a 32-bit -1 zero-extended is the query too.
    assert_eq!(dosound(0xFFFF_FFFF), 0);
    assert_eq!(dosound(QUERY), 0);
}

#[test]
fn o3_a_pointer_above_2_gib_is_installed_unlike_the_oracle() {
    let _g = lock(false);
    // F19 is the documented difference: the oracle's `(LONG)` test makes
    // 0x80000000 a query; NewTOS installs it. Not stepped here: on the host
    // every address outside the pools is host memory.
    assert!(is_query(QUERY));
    assert!(is_query(0xFFFF_FFFF));
    assert!(is_query((-2i64) as u64));
    assert!(!is_query(0x8000_0000));
    assert!(!is_query(0xFFFF_FFFE));
    assert!(!is_query(0));
    let s = [0u8; 4];
    dosound(s.as_ptr() as u64);
    assert_eq!(dosound(0x8000_0000) as u64, s.as_ptr() as u64);
    assert_eq!(dosound(QUERY) as u64, 0x8000_0000);
    dosound(0);
}

#[test]
fn the_table_is_read_in_place() {
    let _g = lock(false);
    // F20: an edit of the table after the call is seen.
    let mut s = [0u8, 0x11, 0xFF, 3, 0, 0x22, 0xFF, 0];
    let base = s.as_mut_ptr();
    assert_eq!(dosound(base as u64), 0);
    steps(1);
    assert_eq!(rd(0), 0x11);
    // SAFETY: `s` outlives the script; the interpreter reads it in place.
    unsafe { base.add(5).write_volatile(0x33) };
    steps(3);
    assert_eq!(rd(0), 0x11, "the delay of 3");
    steps(1);
    assert_eq!(rd(0), 0x33);
    assert_eq!(dosound(QUERY), 0);
}

#[test]
fn one_step_reads_at_most_the_bound_then_the_script_ends() {
    let _g = lock(false);
    // O2: an unterminated run of register writes ends at the read bound.
    let s = vec![0u8; 2 * STEP_READ_MAX];
    dosound(s.as_ptr() as u64);
    steps(1);
    assert_eq!(dosound(QUERY), 0);
}

// ─── The tick ────────────────────────────────────────────────────────────

#[test]
fn steps_run_on_the_multiples_of_4_of_hz_200() {
    let _g = lock(false);
    let s = [0u8, 0x5A, 0xFF, 0];
    dosound(s.as_ptr() as u64);
    for hz in 1..4 {
        tick(hz);
        assert_eq!(rd(0), 0, "no step at {hz}");
    }
    tick(4);
    assert_eq!(rd(0), 0x5A);
}

#[test]
fn a_late_tick_credits_the_missed_steps_up_to_the_bound() {
    let _g = lock(false);
    // 30 steps of delay, then a write: one tick 40 steps late runs 16 (O7).
    let s = [0xFFu8, 29, 0, 0x5A, 0xFF, 0];
    dosound(s.as_ptr() as u64);
    tick(4 * 40);
    assert_eq!(rd(0), 0, "16 steps: still in the delay");
    tick(4 * 40 + 4 * 14);
    assert_eq!(rd(0), 0, "30 steps");
    tick(4 * 40 + 4 * 15);
    assert_eq!(rd(0), 0x5A, "the 31st step writes");
}

// ─── Part E: the bell and the click ──────────────────────────────────────

#[test]
fn the_bell_installs_bellsnd_and_cuts_a_running_script() {
    let _g = lock(false);
    // On the host the publication is the identity.
    let page = scripts_user_va().unwrap();
    // E07: a program's script runs.
    let s = [0u8, 0x11, 0xFF, 50, 0, 0x22, 0xFF, 0];
    dosound(s.as_ptr() as u64);
    steps(1);
    assert_eq!(rd(0), 0x11);
    bell();
    // E02: right after the bell the pointer is the bell script's.
    assert_eq!(dosound(QUERY) as u64, page + BELL_AT as u64);
    steps(3);
    // E03 (falcontc), E04.
    let regs: Vec<u8> = (0..16).map(rd).collect();
    assert_eq!(regs, [0x34, 0, 0, 0, 0, 0, 0, 0xFE, 0x10, 0, 0, 0, 0x10, 0x09, 0x27, 0]);
    assert_eq!(dosound(QUERY), 0);
    // E08/E09: the program's script is gone.
    steps(55);
    assert_eq!(rd(0), 0x34);
}

#[test]
fn the_click_installs_keyclicksnd() {
    let _g = lock(false);
    let page = scripts_user_va().unwrap();
    keyclick();
    assert_eq!(dosound(QUERY) as u64, page + CLICK_AT as u64);
    steps(1);
    let regs: Vec<u8> = (0..16).map(rd).collect();
    // `keyclicksnd` (`sound.c:233-247`); registers 9 and 10 not written.
    assert_eq!(regs, [0x3B, 0, 0, 0, 0, 0, 0, 0xFE, 0x10, 0, 0, 0x80, 0x01, 0x03, 0x27, 0]);
    assert_eq!(dosound(QUERY), 0);
}

#[test]
fn the_bell_and_the_click_start_the_native_tone_with_a_backend() {
    let _g = lock(true);
    bell();
    assert_eq!(crate::xbios::sound::tests::pending_tone(), Some(crate::xbios::sound::Tone::Bell));
    keyclick();
    assert_eq!(crate::xbios::sound::tests::pending_tone(), Some(crate::xbios::sound::Tone::Click));
}

#[test]
fn without_a_backend_no_tone_is_queued() {
    let _g = lock(false);
    bell();
    assert_eq!(crate::xbios::sound::tests::pending_tone(), None);
}
