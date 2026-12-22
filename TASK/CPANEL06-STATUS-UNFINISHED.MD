# CPANEL06 — receipt (developer): Control Panel step 4, builds for Atari TOS

Role: developer
Agent: agent-ae624df4a95115267

Date 2026-12-22. Branch `cpanel06` from `main` @ `cd016df11`. Spec: `docs/analysis/control-panel-design-2026-12-22.md` sections 3, 4, 5.3,
5.4 and 10 (CP4), choice E7; `docs/api/vdi/workstation/100-v_opnvwk.md`, `docs/api/vdi/workstation/102-vq_extnd.md`;
`docs/analysis/ORACLE.md` sections 1 and 2. SDK C only, no Rust file.

## Changes

- `sdk/cpanel/Makefile`: targets `m68k` (`-m68000`) and `m5475` (`-mcpu=5475`), output `CPANEL.ACC` in `build/m68k` and `build/m5475`. One list of core
  and page sources for all three targets. The compiler comes from `tools/oracle/oracle.env`; `make` for NewTOS does not need it.
- `sdk/cpanel/platform/tos/plat_tos.c`, `plat_info`: resolution and planes from a virtual workstation (`v_opnvwk`, `vq_extnd`). No setting.
- `sdk/cpanel/core/page.h`, `sdk/cpanel/pages/pg_display.c`: new line "Colour depth" (`CP_INFO_PLANES`); NewTOS does not answer it, there it is
  the setting.
- `sdk/cpanel/core/draw.c`, `cp_build`, and the six pages: the last line of a page's help text ("Click a setting's name ..." or "Nothing on
  this page can be changed.") now comes from the core. On an Atari the Display page has no setting to click.
- `sdk/cpanel/core/panel.c`, `open_window`: after opening, the panel asks once whether the AES names it as the window's owner. If not,
  it uses the existing rule for an AES without `WF_OWNER`. Without this, an AES that answers success for the unknown field
  would make the panel lose its window at once.
- `sdk/cpanel/tests/cpanel-host.c`: the two pages of an Atari, the hint on every page. The design has a note on what was built.

No `#if` in core or pages.

## Behaviour on an Atari TOS

- System: AES version, GEMDOS version, free ST-RAM, free alternate RAM. Display: resolution, colour depth. Only `Close`; no Save, no
  Undo, no status line. No kernel line: nothing is invented for it.
- Above 8 planes the line shows only the planes: INTOUT 13 is then 256 whatever the screen shows.
- Below 640x400: the menu entry is there, opening it shows the alert "The Control Panel needs a screen of 640 x 400 or more.", and
  no window opens. The program goes on waiting.

## Checks

- `make -C sdk/cpanel clean newtos m68k m5475`: 0 warnings (`-Wall -Wextra`).
- `sdk/run-host-tests.sh`: 41 passed, 0 failed, 0 skipped.
- `cargo xtask build --release`: `qemu-virt` OK, `rpi4` OK. Clippy not run, no Rust file touched, 0 new. `cargo xtask test` not run: no file of
  `tos-api`, `tos-types` or `tools/xtask` touched.
- host_clang: Apple clang version 21.0.0 (clang-2100.5.3.3).
- **ColdFire is a build check only**: no ColdFire machine or emulator is available here; the m5475 `CPANEL.ACC` was never run.

## Runs in Hatari (pinned ROM and `tools/oracle/hatari.cfg`; all screendumps looked at)

`tools/hatari-oracle.sh` starts only its known dumpers and ends at their log, so it cannot show an accessory. The runs use its
ROM, configuration, empty HOME and dummy video through `hat.py`, which moves EmuTOS's keyboard mouse (Alt and cursor keys,
`references/emutos/bios/ikbd.c:295`) over Hatari's command fifo. `tools/hatari-oracle.sh` itself is unchanged.

| Run | Machine, screen | Seen |
|---|---|---|
| `tt` | TT, 640x480, 4 planes | Desk entry; both pages by mouse and cursor keys; moved; covered by a desktop window, topped, redrawn; closed; reopened at the moved place |
| `tc` | Falcon, 640x480, 16 planes | both pages, "16 planes" |
| `mono` | ST, 68000, 640x400, 1 plane | the window fits; "1 plane, 2 colours"; alternate RAM "none" |
| `stmed`, `stlow` | ST, 640x200 and 320x200 | the alert, no window |
| `qed` | TT, m68k QED running | opened from QED's menu beside it; QED ended with the panel open: window gone; opened again in the desktop |
| `old` | as `qed`, `wind_get(WF_OWNER)` replaced by one that answers success and nothing else | nine screendumps, each byte for byte as `qed` |

A real Atari TOS ROM was not run.

## NewTOS unchanged (QEMU raspi4b, 640x480, 16 planes, scripted mouse)

The input of run `a` of CPANEL05 with the accessory of `cd016df11` and with this one, same kernel: all six pages, nine help texts, nine
changes saved, set back and saved. 41 screendumps each, **all 41 byte for byte the same**; 0 exceptions.

## Tester handoff

- Build order: `docs/sdk/06-image-and-testing.md`, then the `make` line above. Expected: the two tables above.
- Hatari: in directory m, `python3 hat.py <new dir> <CPANEL.ACC> tt.act --machine tt --tos-res ttmed --monitor vga`. Others: `open.act` with
  `--machine falcon --monitor vga` and `STAGE="EMUDESK.INF=tc.inf"`, or with `--machine st --ttram 0 --monitor mono`; `small.act` with
  `--machine st --ttram 0 --monitor rgb --tos-res med` or `low`; `qed.act` with `--auto 'C:\QED\QED.APP'` and QED staged. In `small.act` the desk needs
  40 s to appear, the ST runs in real time.
- NewTOS: `cmp.sh` in directory ntm. Real Pi 4: nothing new in this step.
- Files, gitignored, in directory agent-ae624df4a95115267 under target-agents (4.5 GB; wt 2.0 GB, inj 1.8 GB): m, ntm (scripts), run, nt/run. sha256:
  `CPANEL.NAC` 8212c8ef3c01d9c5b1784dd0f640f3eaed58661ea5ac2d892fc276ee304beee3; m68k `CPANEL.ACC`
  e61f3fdc33ebc57107fac6d889526ec70189f22f2fc85d6997b1de185574ca5b; m5475 `CPANEL.ACC`
  201d78f3afa53fdb9e3305cf78550751213a2eef8387e2a29c7ec2bc81eaf9f8; cards after the run: old.sd
  4a1c5da782749e57f4485dff094c10d09b794321b0d28b1601d2af736c9f91c0, new.sd
  85f4a5e2d533dc7aa7dcdfd6ad5c52757f5ffbea6185bf2541e0592db96dce63.

## Proposed STATUS line

2026-12-22: Control Panel step 4 (CPANEL06): the same sources build `CPANEL.ACC` for 68000 and ColdFire; on the pinned EmuTOS in
Hatari it shows System and Display with facts only; below 640x400 an alert. ColdFire built, never run. NewTOS unchanged.

## Out-of-scope observations

- `docs/analysis/ORACLE.md` section 1 names the cross compiler "MiNT 20240501"; the installed one reports "MiNT 20230908", 7.5.0.
