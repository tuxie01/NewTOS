# SND06 — receipt (developer): the PSG calls at the call level, the bell and the key click as native tones

Role: developer
Agent: developer-snd06 (Opus, agent a251c51533d55c690)

Date 2026-11-27. Branch `snd06` from `main` @ `1e5c626b7`, in the harness worktree
`.claude/worktrees/agent-a251c51533d55c690` (the isolation of this run refused `git worktree add` to
`target-agents/agent-a251c51533d55c690/wt`; scratch, logs and the baseline copy are under
the agent's directory in target-agents, gitignored). Spec `docs/api/xbios/_psg-group.md` (decisions §1a, probe §9), analysis
`docs/analysis/snd06-spec-2026-11-27.md`, `docs/api/xbios/_dmasound-group.md`; EmuTOS read:
`references/emutos/bios/sound.c:40-268` (whole), `bios/psg.h:20-37`, `bios/ikbd.c:451-528,835-910`.

## Order of work (handover: oracle first)

1. Wrote the permanent probe `tosdump/probes/psprobe.c` (parts A-F of spec §9; part G not driven), its NewTOS build
   script and run script, the `make` targets, and the `PSPROBE.PRG` entry of `tools/hatari-oracle.sh`.
2. Ran it on the pinned oracle, TT and Falcon-TC, **before** writing the register image. Every H statement it
   decides came out as the spec hypothesised; no oracle line contradicts a decided statement (so no stop).
   One probe bug found and fixed on the way: argument evaluation order (gcc evaluates right to left), part C now
   sequences each call and read in two statements.
3. Implemented A + E against the measured values, then ran the probe on NewTOS and the four retest tables.

## What changed

Code:

- `tos-api/src/xbios/psg.rs` (new): the register image `Psg` (sixteen bytes, `sndtable`, `snddelay`, `sndtmp`),
  boot values of the oracle (Falcon-TC, port A `0x27`, O6), the kept-bit table measured by psprobe B, the four calls
  (`giaccess`, `offgibit`, `ongibit`, `dosound` with the O3 query rule `is_query`), the interpreter step (`sndirq`:
  `0x80`/`0x81` ramps, delays, register-7 mixer mask, register numbers 16..0x7F dropped, in-place read through
  `usermem::pool_kva` or the built-in page, end on an unreadable byte or past `STEP_READ_MAX` = 1 024 bytes, O1/O2),
  `tick(now_hz)` (multiples of 4 of `_hz_200`, late steps credited up to `MAX_STEPS_PER_TICK` = 16, O7; never
  waits: `try_with`), the built-in `bellsnd`/`keyclicksnd` in a page of their own published read-only at the
  first bell/click after `standin::ready` (`scripts_user_va`), `bell()`/`keyclick()` (script into the interpreter
  plus native tone, O8), `CONTERM_KEY_CLICK`.
- `tos-api/src/xbios/psg/tests.rs` (new): 21 host tests, each value the Falcon-TC oracle's log line.
- `tos-api/src/xbios/system.rs:108@giaccess`: the four stubs replaced by `&TrapArgs` wrappers (WORD arguments, the
  `Dosound` pointer as 64 bit) in the same 30 lines, so no anchor into the file moves.
- `tos-api/src/xbios/mod.rs:130@GIACCESS`: the four arms pass `args`; `pub mod psg;` beside `pub mod sound;`.
- `tos-api/src/xbios/sound.rs:869@tone`: `Tone` (`Bell`, `Click`), `Voice` (square wave, linear decay from
  `TONE_LEVEL` = 8192; bell 1 000 Hz / 250 ms, click 2 000 Hz / 8 ms), `tone()`. `produce` now yields samples, `fill`
  sums the tone with saturation into both channels (O4, also over DMA sound, no attenuation); `tick_locked` starts
  the transport for a pending tone, places a new tone at the first rewritable slot (one voice, a new tone replaces
  the old), keeps an absolute slot counter `abs_played` so a ring rewrite writes the same tone samples; the idle
  rule counts a toned slot as not silent. `tos-api/src/xbios/sound/tests.rs`: 5 tone tests, the test lock made crate-visible for the
  PSG tests.
- `kernel/src/drivers/gic.rs:230@psg`: `psg::tick(hz_200())` in the tick branch, every board.
- `tos-api/src/vdi/escape.rs:706@bell`: calls `psg::bell()`.
- `kernel/src/ikbd.rs:277@click_on_make` (non-modifier make and CapsLock make, before the key is queued) and the
  repeat in `poll_repeat` (`click_if_enabled`); the two helpers at the end of the file. Two comment blocks
  reflowed by one line each so the line count before `set_shift_state` stays as at `HEAD` (the BIOS22 researcher's
  `docs/api/bios/` cites into this file stay valid).
- `tos-api/src/bios/tick.rs`: module doc — `sndirq` now runs from the kernel's interrupt.
- `kernel/src/selftest_xbios.rs:113@check`: `Giaccess(0,14)` expects `0x27` (was 0).
- Probe: `tosdump/probes/psprobe.c`, `tosdump/probes/run-psprobe.sh`, `tosdump/build-psprobe-newtos.sh`,
  `tosdump/Makefile` (`psprobe-m68k`, `psprobe-newtos`), `tools/hatari-oracle.sh` (`PSPROBE.PRG`, sharing the
  `SVPROBE.PRG` case line, so no anchor moves).

Docs: `docs/MEMORY.md` ADR-012 amendment 2026-11-27 entered verbatim from the ticket after the 2026-11-18
amendment; the ADR-031 row `bell_hook`/`kcl_hook` reason changed as its point 7 says; `docs/analysis/deps/mapping.tsv`
the `ADR-…@docs/MEMORY.md` line cites shifted by +31 (ADR-017, -024, -029, -030, -031 rows), the rows `bell`,
`do_bell`, `do_keyclick`, `dosound`, `giaccess`, `offgibit`, `ongibit`, `snd_init`, `sndirq`, `keyclick` now
mapped to `psg.rs`, new rows `do_key_repeat`/`kbd_int` → `click_if_enabled`, `int_timerc` → `psg::tick`;
`docs/api/xbios/_psg-group.md` H → M with the probe's line ids, §8 as implemented, §9 result, STOP-1 closed;
`docs/DEVIATIONS.md` new section "XBIOS PSG calls, bell and key click" (10 rows); `docs/COMPATIBILITY.md` D4
rewritten, new block "XBIOS PSG calls …" (conforms / differs / not served / NewTOS's own);
`docs/HARDWARE-PROFILE.md` three stale "Dosound no-op" statements; `docs/api/xbios/_dmasound-group.md` the two
stale PSG paragraphs and the anchors that `sound.rs` moved. Run directory
`measurements/measurement-2026-11-27-snd06/RUNINFO.TXT` (oracle logs committed as the reference).

## Spec sections satisfied

`_psg-group.md` §3.1-§3.5 (the four calls, the interpreter, the timing), §4 (boot values), §5 (bell/click into the
interpreter), §7.1-§7.3 (trigger points, gating, native tone rules 1-5), §8 (localization), §9 (probe and its
acceptance classes), decisions O1-O8.

## Build, clippy, tests (real output)

- `cargo xtask build --board qemu-virt` and `--board rpi4` (debug, both after touching `kernel/src/lib.rs` and
  `tos-api/src/lib.rs`): OK, 159 warnings each. Baseline: the same commands' `cargo build` on a `git archive` copy
  of `1e5c626b7`: 159 each; the warning locations per file are identical (diff empty). **Delta 0.**
  `--board rpi4 --release`: OK (kernel8.img `54ea681d…`).
- clippy (`-p kernel` per board, `-p tos-api --all-targets`): 196 / 196 / 118, baseline 196 / 196 / 118, locations
  identical. **New 0** (four findings of the first version — `is_multiple_of`, a constant assert, a needless range
  loop, a type-complexity — fixed).
- `cargo xtask test` (full): exit 0; summed over all test binaries 2625 passed, 0 failed, 7 ignored.
- `cargo xtask deps --check-mapping`: 2000 rows, all resolve. `cargo xtask doc-check --staged`: 0 broken by this
  commit (the remaining failures are the legacy `sdk/` paths of `COMPATIBILITY.md`, ignored as legacy).

## Measured (run directory)

`measurements/measurement-2026-11-27-snd06/RUNINFO.TXT`: canary OK on both profiles; NewTOS's `PSPROBE.LOG` equals
the Falcon-TC oracle's except line F19 (the O3 difference); against TT also the register-14 lines (O6). Tables:
`bios-r1` 128 EQUAL on both profiles, 129 EQUAL on Falcon-TC (TT differs by bit 7, O6), 132 EQUAL; no case newly
differs in `bios-r1`, `bios-core-r1` (against the BIOS21 tester run), `xbios-chardev-r1`, `xbios-system-r1` (their
differences are Rsconf, Bconmap, Bcostat, NVMaccess: no PSG or bell case). Smoke: the probe run booted to the
desktop and the probe exited with rc 0.

## Tester handoff

- **Probe:** `tosdump/probes/run-psprobe.sh newtos <out> <kernel8.img>` against the committed
  `measurements/measurement-2026-11-27-snd06/oracle-falcontc/PSPROBE.LOG`: expected equal except F19; against
  `measurements/measurement-2026-11-27-snd06/oracle-tt/PSPROBE.LOG` also A01, C04, D01-D08, E03, F11, Z01 (port A bit 7). The oracle side can be rerun with
  `run-psprobe.sh emutos tt|falcontc <out>`.
- **Tables** (QEMU raspi4b, `cargo xtask tosdump bios`): `bios-r1.tsv` (128, 132 EQUAL both; 129 EQUAL falcontc,
  DIFF tt), `bios-core-r1.tsv`, `xbios-chardev-r1.tsv`, `xbios-system-r1.tsv` — the differing case lists in
  RUNINFO result 3 are the expectation.
- **Host tests:** `cargo xtask test` (the 21 `xbios::psg::tests` and the 5 new `xbios::sound::tests` tone tests).
- **Selftest:** `kernel/src/selftest_xbios.rs:113@check` now expects `0x27` for `Giaccess(0,14)`.
- **Programs:** APITEST, QED and TeraDesk start and leave (not run by me). Typing in QED: every key and repeat now
  runs the click script; on QEMU silent (no backend).
- **Real Pi 4 only:** the bell (`Bconout(2,7)`, e.g. an AES click beside a dialog's objects) and the key click on
  the jack; their pitch/length/level are NewTOS's own (`docs/DEVIATIONS.md`); also with a DMA frame playing (the
  tone is summed). `conterm` bit 0 / bit 2 cleared must silence them.

## Proposed `docs/STATUS.md` line

2026-11-27 — SND06 implemented: the PSG calls Giaccess/Offgibit/Ongibit/Dosound answer from a call-level register
image with the 50 Hz Dosound interpreter (oracle-measured by the new permanent probe psprobe, equal to Falcon-TC but
the O3 line), the bell and the key click run through it and play a native tone in the sound backend; ADR-012
amendment 2026-11-27 entered. Awaiting the tester and the owner's ear on the real Pi.

## Out-of-scope observations

- `docs/api/bios/_state.md` still lists `dosound` as a gap of the 50 Hz sieve (BIOS22 researcher's area, not touched).
- `docs/api/xbios/_dispatcher.md` §3 and `docs/api/xbios/_state.md` may still describe the PSG group as "no PSG, 0";
  not read further.
- `references/emutos/include/config.h:1791` ties `CONF_WITH_EASTER_EGG` to `CONF_WITH_YM2149` (from the spec).
- Dated analyses (`docs/analysis/snd06-*.md`) cite the removed stubs at `system.rs:108@giaccess`; history, left as is
  (the anchor still resolves to the wrapper).
- `TASK/SND06.md` line 20 describes the state before the change (`system.rs:101@YM2149`); left as the ticket's text.
