# DESK35 — When a GEM application starts, the desktop windows stay on screen and freeze

Status: OBSOLETE (2026-12-21) | Priority: P1 | Reason: owner 2026-12-21 (LEGACY02): overtaken, docs/audits/2026-12-21-legacy02-part-a.md | Target: DESK43

Migrated (owner batch 16, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by c0906fe4f (fix(desk): a folder navigates its window, a GEM ap), named by body

Line 3 before the migration:
Status: **IMPLEMENTIERT — HW OFFEN** · Prioritaet: **P1** · Typ: Belegter Defekt — Pi-Runde 2026-09-24

Dependencies: [DESK06](DESK06.md) (done), [DESK14](DESK14.md) §4 (deferred)

## Facts

On the real Pi 4 the open desktop windows stay on the screen when QED or
TeraDesk starts. Everything can be clicked, but
nothing reacts — they are drawn pixels without a running event loop.

That contradicts the project decision "a launched application owns
the **whole** screen" and looks like a hung system.

EmuTOS's place is `sh_main` (`references/emutos/aes/gemshlib.c:710-720`),
**before** every program run:

```c
sh_chdef(psh);
sh_chgrf(psh);
if (gl_shgem)
{
    wm_init();                  /* reset the window table */
    ratinit();
    sh_draw(D.s_cmd, TRUE);     /* clear the screen */
}
rc = sh_ldapp(psh);             /* only now does the program run */
```

DESK06 built the nested run and **deliberately left out** `wm_init()` + `sh_draw(…,
TRUE)` (gap G2), because the desktop redraws afterwards anyway
— that was true for the **console**, whose text screen covers
everything. For a GEM application it is not true: it draws only into its
own rectangles, and the rest of the screen stays.

## Boundary — what this ticket is NOT

Not the complete desktop restart path. That is [DESK14](DESK14.md) §4
and stays deferred. This is about the two steps **before** the
program run that EmuTOS would need in the nested case too.

## Work

First settle from the source what `wm_init` and `sh_draw` would each do in our
nested run (DESK06's reason for leaving them out
is in `kernel/src/shell_loop.rs` and is to be checked, not
adopted) — in particular whether the AES window table afterwards still carries the
state the returning desktop expects, or whether
`cnx_put`/`cnx_get` must step in for it. Then clear the screen before the start
and restore it after the return.

Acceptance on the Pi: two windows open, start QED → **no** window residue
visible, QED owns the screen; quit QED → desktop with its two
windows back. The same with TeraDesk.

## Working rule

[Common rules](README.md) apply.

## Completion

**Implemented, shown in QEMU, Pi acceptance open.** Receipt:
[DESK35-STATUS-DONE.MD](DESK35-STATUS-DONE.MD).

**What DESK06's reason was worth — checked, not adopted.** It stands
in `kernel/src/shell_loop.rs` at `sh_run_pending_console` and read: both
steps prepared a desktop that is about to be rebuilt, so they would
destroy exactly the state that is drawn afterwards here. From the
source it turns out: for the **console** leaving them out is not
merely defensible, it is EmuTOS's own decision. The three statements
stand in `if (gl_shgem)` (`gemshlib.c:715-720`), and the console run has just
set `gl_shgem` to FALSE in `sh_chgrf` (`:713`) — EmuTOS
skips the block there itself. It can afford that: the text screen
covers everything, and the windows the desktop leaves behind in the AES table
are cleared by the **next** graphics pass. For a
GEM application `gl_shgem` stays TRUE, EmuTOS takes all three steps, and it
must take them. DESK06's reason was therefore right for the console and
wrong for the GEM path — it is now named there instead of
inherited.

**What `wm_init` does, and what steps in for it.**
`tos_api::aes::window::wm_init` is `wm_new` + desktop window reset: every
window handle is closed and deleted, `gl_newdesk` set to NULL.
Afterwards the AES window table carries **nothing** of what the
returning desktop expects — its `WNODE`s hold dead handles. That is
exactly EmuTOS's situation too, and exactly why its restarted
`deskmain` reopens the windows from the context store (`cnx_get`,
`deskmain.c:2055`). `cnx_put`/`cnx_get` (DESK09) are therefore no
alternative here but the precondition: `desktop_relinquish` calls `cnx_put()`
(as before, `deskmain.c:2154`), `desktop_resume` now calls `cnx_get()`.
Gap G2 is thus closed.

`sh_draw(D.s_cmd, TRUE)`, by contrast, is harmless for the state — it only paints
(`CLEAR_SCREEN` over the ROOT of the built-in DESKTOP tree,
`gemshlib.c:64,269-289`).

**Boundary kept:** no desktop restart path. `crate::desk::run`
still does not return, `desk::global::init` stays one-time, DESK14 §4
stays deferred. Built were only the two steps **before** the
program run (`crate::shell_loop::sh_gem_enter`), their counterpart after it
(`sh_gem_leave` = `wm_new`, `gemshlib.c:676-677`) and the
part of the `deskmain` prologue that `cnx_get` needs.

**Acceptance (QEMU raspi4b, `measurements/measurement-2026-09-24-desk34-desk35/`, §3/§4):**
two windows open, then started. `d35q-after-E-qed.png` — QED owns the
screen, no window residue; `d35q-before-E-qed.png` — the defect: QED's
menu bar over the frozen desktop. `d35-after-E-back.png` — after the
program ends the desktop is back with **both** windows in their old places.
TeraDesk was not driven (no self-quit in the script) and stands
with QED as check point 60 in `docs/api/desktop/_hw-test-2026-09-17.md`.

Named deviations: `docs/api/aes/shell-loop.md`, section
"the `gl_shgem` block for a GEM program launched by the built-in desktop
(DESK35)".

## Status history

- 2026-12-21: set to OBSOLETE by `cargo xtask set-status` (was "Status: PARKED (2026-11-11) | Priority: P1 | Reason: legacy, evidence unverified; receipt DESK35-STATUS-DONE.MD exists | Reopen: a per-ticket reading identifies the commit that carries the work and the owner confirms it")
