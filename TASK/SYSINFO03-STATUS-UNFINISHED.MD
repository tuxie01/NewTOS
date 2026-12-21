# SYSINFO03 — receipt (developer): System Info offers the VDI colour depth

Role: developer
Agent: developer-a58bcdac295834635

Date 2026-12-22. Branch `sysinfo03` from `main` @ `d291a8ebf`. Spec: `TASK/SYSINFO03.md`, the token and backup rules
of `TASK/SYSINFO02.md`, `docs/api/vdi/workstation/100-v_opnvwk.md` (section on `vdiplanes`), ADR-038. SDK C only: no
Rust file, no kernel change, no new TOS call.

## Changes

- `sdk/examples/sysacc-cmdline.h`: ninth setting `CL_VDIPLANES` (`cl_defaults`, `cl_managed`, `cl_parse`,
  `cl_token`). Read like `vdi_planes` in the kernel: the first `vdiplanes=` token decides, only 16 and 32 are depths,
  anything else keeps 16. 32 writes `vdiplanes=32`; 16 writes no token. Backup and save sequence unchanged.
- `sdk/examples/sysacc.c`:
  - settings row "VDI colour depth" with the choices "16-plane high colour" and "32-plane true colour";
  - the running depth comes from `ap_planes` (`global[10]`, written by `appl_init`,
    `docs/api/aes/application.md`). It is shown in the "Running now" column and in the read-only row "Colour depth",
    now "32-bit, VDI 16 planes" (was "32-bit truecolour"; 32-bit is the framebuffer);
  - the note reads "Takes effect at the next cold start." (was "Changes take effect after restart.") and moved
    between Save and Cancel; the settings rows are 21 instead of 22 pixels apart. Both are needed so that nine rows
    fit a 640 x 480 screen below the menu bar: the dialog is 449 pixels high (452 before).
- `sdk/examples/tests/sysacc-cmdline-host.c`: 21 parse inputs (absent, 16, 32, invalid values, duplicates,
  look-alikes), 9 merge cases (32 alone and beside other tokens, 16 again, replacement in place) and 2 round trips.

## Checks (developer)

- `sysacc-cmdline-host` (ASan, UBSan, `-Werror`): 134 checks, 0 failed.
- `sdk/run-host-tests.sh`: 33 passed, 0 failed, 5 skipped. Skipped because the prerequisite is not built in this
  worktree: rt-host, ldbl-host, custom-font-host, libshare-host, newtos-cc-host.
- `cargo xtask test` (full): 2658 passed, 0 failed, 7 ignored.
- `cargo xtask build --release`: rpi4 and qemu-virt OK. Clippy was not run: no Rust file changed, so no new warnings.
- `sdk/build.sh sdk/examples/sysacc.c`: no warning; `SYSACC.NAC` sha256
  `085cc27e652d6ecf8f5b7c038f42ee40ffac78621b02d7e2deadfab626a253b6`. Host clang: Apple clang version 21.0.0
  (clang-2100.5.3.3).
- Smoke boot, QEMU raspi4b 640 x 480, `CMDLINE.TXT` with `vdiplanes=32`: a scratch program that includes `sysacc.c`
  and calls `show_dialog()` (or `popup()`), started by `#Z`. Booted without the argument the dialog shows 16 planes
  as running, booted with `vdiplanes=32` it shows 32; the next start shows 32 in both; the drop-down shows both
  choices with 32 checked. Nothing is cut off. NOT exercised: the accessory opened from the Desk menu, a mouse click
  on the drop-down, and Save. The dumps are scratch in the agent's own directory (folder smoke:
  d16, d32, p32) and go when the ticket is landed.

## Tester handoff

- Host: `sdk/run-host-tests.sh` (line `sysacc-cmdline-host`), `cargo xtask test`.
- QEMU raspi4b with a mouse injector (as `measurements/measurement-2026-10-08-sysinfo2/RUNINFO.TXT`), a card with
  `C:\CMDLINE.TXT` holding foreign tokens, e.g. `console=tty1 serial=on quiet`:
  1. Desk menu, System Info, VDI colour depth, "32-plane true colour", Save. The alert names "VDI colour depth:
     32-plane true colour". File: `console=tty1 serial=on quiet vdiplanes=32`; `C:\CMDLINE.BAK` = the old bytes.
  2. Choose "16-plane high colour", Save. File: `console=tty1 serial=on quiet`, no `vdiplanes` token.
  3. Dialog screendump at `-append "serial=on"` and at `-append "serial=on vdiplanes=32"`: "Colour depth" and
     "Running now" show 16 and 32. QEMU takes the arguments from `-append`, not from the file.
- Real Pi 4 only: the owner switches the depth in the accessory and the next cold start uses it.

## Proposed STATUS line

System Info (SYSACC) offers the VDI colour depth, 16 or 32 planes, among the start settings and shows the running
depth; it writes `vdiplanes=32` to `C:\CMDLINE.TXT` and no token for 16 (SYSINFO03).

## Out-of-scope observations

- none
