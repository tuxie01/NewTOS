# DESK37 — Behind a running GEM application there is white instead of the desktop background

Status: OBSOLETE (2026-12-21) | Priority: P2 | Reason: owner 2026-12-21 (LEGACY02): overtaken, docs/audits/2026-12-21-legacy02-part-a.md | Target: DESK43

Migrated (owner batch 19, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by 081ef4be5 (feat(desk): desktop background behind an app, drag), named by body

Line 3 before the migration:
Status: **ERLEDIGT** · Prioritaet: **P2** · Typ: Belegter Defekt — Pi-Runde + Hatari-Gegenprobe 2026-09-24

Dependencies: [DESK35](DESK35.md) (done)

## Facts

DESK35 clears the screen before a GEM application starts. It stays
**white** afterwards. EmuTOS shows the **desktop background** there (green with our
`#Q` setting) together with the menu bar.

**Measured, not inferred** (`measurements/measurement-2026-09-24-hatari-appbg/`):
Hatari 2.6.1, Falcon/VGA, EmuTOS 1.4.0+ `etos512us.img`, started through the
`#Z` autorun line (that is, through the desktop start path). Two runs, both with
a green background:

* a minimal m68k GEM program that only opens a window and does **no**
  `v_clrwk` — background green, menu bar `BGWIN.PRG`;
* the real m68k QED — background green, QED's own menu bar.

## The place

Two steps, not one:

```
sh_main   gemshlib.c:715-720   if (gl_shgem) { wm_init(); ratinit();
                               sh_draw(D.s_cmd, TRUE); }      <- clear to white
sh_ldapp  gemshlib.c:633       sh_show(fname);                <- and THEN this
sh_show   gemshlib.c:291-297   sh_draw(lcmd, FALSE)
sh_draw   gemshlib.c:280-288   ted->te_ptext = lcmd;
                               ob_draw(tree, ROOT, MAX_DEPTH)
```

`sh_draw(…, TRUE)` sets `tree[ROOT].ob_spec = CLEAR_SCREEN` (white, `:64`)
and draws **only** the root; `sh_show(fname)` then draws the
**whole** tree with the original `ob_spec` — background pattern and
menu bar, in which the program name stands.

Since DESK35 NewTOS takes the first step and not the second.

**Note for the diagnosis:** `CLEAR_SCREEN`'s comment "white desktop screen"
is true and still misleading — it describes an intermediate state lasting
milliseconds. That is exactly where I got stuck first.

## Work

Rebuild the `FALSE` branch of `sh_show`/`sh_draw` and call it at EmuTOS's place —
in `kernel/src/shell_loop.rs` or `desk::main::desktop_relinquish`, directly
after the clear. First settle where our counterpart of
`rs_trees[DESKTOP]` takes its `ob_spec` from: the desktop keeps the `#Q` colour
in `g_patcol` (DESK09), and at that moment it is just handing over the AES
— so it must be the **AES** side that holds the pattern.

Whether the menu bar shows the program name is part of the same step
(`ted->te_ptext = lcmd`) and is to be measured with it.

Acceptance: start QED from the desktop, background **green**; comparison image
`measurements/measurement-2026-09-24-hatari-appbg/screendumps/emutos-qed-falcon-tc.png`.

## Working rule

[Common rules](README.md) apply.

## Completion

Fixed. `sh_ldapp`'s second step was missing: `sh_show(fname)` (`gemshlib.c:632`),
that is `sh_draw(lcmd, FALSE)` — the **whole** `DESKTOP` tree with the real
`ob_spec`, after `sh_draw(…, TRUE)` has cleared it to white.

**The ticket's open question, answered from the source:** the pattern is held by
the **AES**. Our counterpart of `rs_trees[DESKTOP]` is the three-object tree
`DESKTOP` in [`tos-api/src/aes/init.rs`](../tos-api/src/aes/init.rs) (`:139`,
from `DESKTOP_ROM`, the resource constant `4419` = `0x1143` of
`gem_rsc.c:551-556`); the low byte is replaced by `set_aes_background` at
AES start from the `#Q` line (`geminit.c:635-641,719-728`, for us
`process_inf1_q` + `gem_rsc`). The desktop's `G.g_patcol` (DESK09) is a
second, independent reading of the same line and plays no role here:
`desktop_relinquish` has already unregistered the desktop background tree with
`wind_set(DESKWH, WF_NEWDESK, NULL)`.

**Changed:** `crate::shell_loop::sh_gem_show`
([kernel/src/shell_loop.rs](../kernel/src/shell_loop.rs)), called from
`desk::main::run_gem_app` (the kernel's former `desk` module)
between `desktop_relinquish()` and the loader — exactly `sh_ldapp`'s place
between the `sh_main` block (`:715-720`) and `dos_exec` (`:645`).
`tos_api::aes::shell::sh_show` already existed (the boot path calls it for the
desktop itself); new is only the call at the second place.

**How close to the Hatari comparison image** (`measurements/measurement-2026-09-24-desk37-desk36-desk30/`,
QEMU raspi4b 640x480): structurally congruent. In both images
rows 0..17 are white with the program name in black, row 18 is solid
black, rows 19..479 a 50 % checkerboard of green and white — 320
green and 320 white pixels per row in **both**, and in the same phase,
pixel for pixel (`WGWGWG…` in row 19, `GWGWGW…` in row 20). Only
the two colour words differ, and that is Hatari's
Falcon VGA ramp: there `(0,251,0)`/`(255,251,255)`, here `(0,255,0)`/
`(255,255,255)` — a device parameter, no difference in drawing.

**The menu bar carries the program name**, as EmuTOS's does: `GEMWIN.NAP`
for us against `BGWIN.PRG` there. With QED, QED's own bar overwrites it
at once — in both systems.

**Evidence:** `d37g-after-C-app.png` against
`measurements/measurement-2026-09-24-hatari-appbg/screendumps/emutos-bgwin-falcon-tc.png`,
`d37q-after-D-qed.png` against `emutos-qed-falcon-tc.png`; `d37g-before-C-app.png`
and `d37q-before-D-qed.png` show the defect (everything below the bar white).
Spec: [docs/api/aes/shell-loop.md](../docs/api/aes/shell-loop.md) §9,
section "`sh_show(fname)`, the screen behind a launched GEM program".
Hardware cross-check: point 61 in
[docs/api/desktop/_hw-test-2026-09-17.md](../docs/api/desktop/_hw-test-2026-09-17.md).

## Status history

- 2026-12-21: set to OBSOLETE by `cargo xtask set-status` (was "Status: PARKED (2026-11-11) | Priority: P2 | Reason: legacy, evidence unverified; receipt DESK37-STATUS-DONE.MD exists | Reopen: a per-ticket reading identifies the commit that carries the work and the owner confirms it")
