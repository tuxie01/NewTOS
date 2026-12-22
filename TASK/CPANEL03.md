# CPANEL03 — Control Panel step 1: window, topic column and System page

Status: IMPLEMENTED (2026-12-22) | Priority: P2 | Commit: self | Missing: tester run in QEMU raspi4b (mouse drive in EmuDESK, TeraDesk and QED, child program, screendumps)

Type: developer, then tester. Source: the approved design `docs/analysis/control-panel-design-2026-12-22.md` of TASK/CPANEL01.md.

## Work

1. Design section 10, step CP1: a new directory cpanel under `sdk/` with the core (window, event loop, topic column), the page and platform
   interfaces of section 5, the System page, both platform files and the NewTOS build with gemlib.
2. Only pages that exist are listed; no placeholder page and no button without a function.
3. System Info (`sdk/examples/sysacc.c`) stays as it is.

## Acceptance

- QEMU raspi4b at 640x480: the window opens from EmuDESK, TeraDesk and QED; it can be moved, topped and closed with the
  mouse and is redrawn after being covered; screendumps looked at.
- The window survives the start and the end of a program as design section 4 describes, and the end of a child program;
  the accessory can be opened again after each.
- An AES defect found here is reported with its evidence and becomes its own ticket; it is not worked around.
- `cargo xtask test` and `sdk/run-host-tests.sh` green.
