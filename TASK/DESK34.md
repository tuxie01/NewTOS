# DESK34 — A subdirectory opens a new window instead of navigating in the same one

Status: DONE (2026-12-21) | Priority: P1 | Commit: 846ba999b | Receipt: DESK34-STATUS-DONE-2.MD

Migrated (owner batch 16, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by c0906fe4f (fix(desk): a folder navigates its window, a GEM ap), named by body

Line 3 before the migration:
Status: **IMPLEMENTIERT — HW OFFEN** · Prioritaet: **P1** · Typ: Belegter Defekt — Pi-Runde 2026-09-24

Dependencies: —

## Facts

On the real Pi 4 (card C:–F:, state `f2f55e2e1`, old hash `25396fa`) a double-click on
a **folder in a window** opens a **new** window every time. Expected is
navigation in the same window.

EmuTOS decides this in `do_aopen` (`references/emutos/desk/desksupp.c`):

```c
if (allow_new_win)
{
    graf_mkstate(&junk, &junk, &junk, &keystate);
    if ((keystate & MODE_SCA) == MODE_ALT)
        new_win = TRUE;             /* :1130-1135 */
}

if (new_win)
{
    pw = win_alloc(curr);           /* :1141-1149 */
    ...
}
else
{
    pn_close(&pw->w_pnode);         /* :1151-1154  <- the same node is reused */
}
do_diropen(pw, new_win, curr, app_path, &t, TRUE);
```

So there is a **new** window in three cases only: when opening from the
desktop surface (drive icon — a caller of its own, `:1067`, passes
`TRUE`), for a desktop shortcut (`WN_DESKTOP`, `:1112-1127`,
`CONF_WITH_DESKTOP_SHORTCUTS`) and when **Alt alone** is held while
opening. Otherwise `pn_close` + reuse.

## Work

Rebuild `do_aopen`'s case distinction in `desk::main` (the kernel's former `desk` module) —
`allow_new_win`, the `graf_mkstate` query of the shift keys and the
`pn_close` branch. First establish from the source which of our callers
sets which value today; the drive path must still get a new
window.

Acceptance: open a folder in a window → the same window frame, new
path in the title; open a drive icon → new window; Alt+double-click on
a folder → new window. The Alt check needs a real keyboard.

## Working rule

[Common rules](README.md) apply.

## Completion

**Implemented, shown in QEMU, Pi acceptance open.** Receipt:
[DESK34-STATUS-DONE.MD](DESK34-STATUS-DONE.MD).

`do_fopen`'s case distinction now stands in `desk::main` as
a function of its own `do_fopen(handle, spec, title, allow_new_win)`
(`desksupp.c:1089-1160`): `graf_mkstate` reads the shift-key state at the
moment of opening, `(keystate & MODE_SCA) == MODE_ALT` is the only
`new_win` producer this caller has, and the `else` branch is
`pn_close` + `do_diropen(pw, FALSE, …)` = `navigate_window` — the same
function *Close folder* already uses, because EmuTOS calls the same body
there (`w_setpath`, `deskfun.c:817-824`).

Which caller sets which value today, established from the source: both
NewTOS callers of `open_item` (double-click and *File → Open*) are EmuTOS's
`do_open`, and `do_open` passes `TRUE` (`desksupp.c:1259`; the double-click
runs through `do_filemenu(OPENITEM)`, `deskmain.c:988`). The drive path
does not go through this function at all — `do_dopen` (`:1041-1069`) is a
caller of its own and calls `win_alloc` unconditionally; `open_root_window` stayed
unchanged. The third EmuTOS case (`WN_DESKTOP`,
`CONF_WITH_DESKTOP_SHORTCUTS`, `:1112-1127`) is not reachable for us,
because there is no `AT_ISFOLD` desktop `ANODE` (DESK30).

**Acceptance (QEMU raspi4b, `measurements/measurement-2026-09-24-desk34-desk35/`, §2):**
folder `SUB` opened in the `C:\` window -> window slot 0 / AES handle 1
stay, `p_spec` changes from `C:\*.*` to `C:\SUB\*.*`, title `C:\SUB\`
(`d34-after-C-folder.png`); the same gesture on the HEAD state opened a
second window (`d34-before-C-folder.png`). Drive icon afterwards ->
new window, slot 1 / handle 2 (`d34-after-D-drive.png`). **Alt+double-click
needs a real keyboard** and stands as check point 59 in
`docs/api/desktop/_hw-test-2026-09-17.md`.

Named deviations: `docs/api/desktop/deskmain.md`, section
"opening a folder navigates the window (DESK34)".

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `c0906fe4f` (reshaped into `do_diropen` by `c438fbd51`, DESK50) by the owner decision
of 2026-12-21 in [LEGACY02](LEGACY02.md); bookkeeping only, no code change. Audit row DESK34 of
`docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN (read). Evidence:
`programs/desktop/src/main.rs:3487@do_fopen`: a new window only for the desktop arm or Alt alone, else `pn_close` +
the same window; QEMU run `measurements/measurement-2026-09-24-desk34-desk35/` section 2. Alt+double-click stays on
the real-Pi list (point 59).
