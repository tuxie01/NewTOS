# DESK36 — While dragging, the target under the pointer is not highlighted

Status: DONE (2026-12-21) | Priority: P2 | Commit: 846ba999b | Receipt: DESK36-STATUS-DONE-2.MD

Migrated (owner batch 19, 2026-11-11, to PARKED), evidence: was IMPLEMENTED with a placeholder commit, NOT VERIFIED: no cited file of the ticket/receipt is touched by 081ef4be5 (feat(desk): desktop background behind an app, drag), named by body

Line 3 before the migration:
Status: **ERLEDIGT** · Prioritaet: **P2** · Typ: Belegter Defekt — Pi-Runde 2026-09-24

Dependencies: —

## Facts

If a file is dragged over another icon (program, folder, trash,
drive), the target is **not** inverted. The logic behind it is right — the
drop lands on the right target (checked on the Pi with `CMDLINE.NCP`) —,
but the user does not see while dragging what he is hitting.

EmuTOS does this in the drag loop itself, `gr_drgplns`
(`references/emutos/desk/deskact.c:251-360`). Over the whole
movement it carries a state `curr_wh`/`curr_root`/`curr_sel`:

```c
*pdobj = gr_obfind(tree, root, l_mx, l_my);      /* :309  what lies under the pointer */

if ((*pdobj == root) || (*pdobj == NIL)) {        /* :313  nothing under it any more */
    if (curr_sel) { act_chg(curr_wh, curr_root, curr_sel, pc, FALSE, TRUE); ... }
}
if (*pdobj != curr_sel) {                         /* :325  target changed */
    if (curr_sel) { act_chg(..., FALSE, TRUE); ... }
}
obj = tree + *pdobj;
if (!(obj->ob_state & SELECTED)) {                /* :335 */
    pa = i_find(dst_wh, *pdobj, NULL, &isapp);
    if (pa) {
        if ((pa->a_type == AT_ISFILE) && !isapp)  /* :340  "don't highlight plain files" */
            continue;
        curr_sel = *pdobj;
        act_chg(curr_wh, curr_root, curr_sel, pc, TRUE, TRUE);
    }
}
...
if (curr_sel)                                     /* :353  take it back on release */
    act_chg(curr_wh, curr_root, curr_sel, pc, FALSE, TRUE);
```

Three rules sit in it that a naive rebuild misses:

1. **A plain file is not highlighted** — only folders,
   drives, trash, printer and *installed applications* (`isapp`).
2. When the target changes, the old one is **first taken back**, then the
   new one set; an object that is already `SELECTED` is not touched at all.
3. On release the highlight is **always** taken back, even if
   the drop fails.

`desk::act` (the kernel's former `desk` module) has `act_chg`, but no counterpart to
`gr_drgplns`' state keeping: the pointer moves over the icons without
any of them changing its state.

## Work

Rebuild `gr_drgplns`' loop. First establish from the source where our
drag loop lies and whether it runs per movement at all or only evaluates
on release — that decides whether this is an addition or a rebuild.
`i_find` exists since DESK19 as `dir::i_find_win`.

Acceptance: drag a file over a program, a folder, the trash and a plain
file. The first three must invert, the fourth not; on
leaving the highlight goes back, on release as well.

## Working rule

[Common rules](README.md) apply.

## Completion

Fixed, and it was a **rebuild**, not an addition.

**Where our drag loop lay.** Not in the desktop: `act_bdown` called the **AES**
`graf_dragbox` (71), and that runs the loop itself
([tos-api/src/aes/graf.rs](../tos-api/src/aes/graf.rs) `:221-260`), draws
a single box and returns only the end position. So no
`act_chg` can ever be called: the loop ran in the AES, and the AES knows
no `ANODE`s. (By EmuTOS's own account `graf_dragbox` was wrong here anyway
— [gembind.md:85](../docs/api/desktop/gembind.md) records that the
desktop binding does not even contain it, `aesbind.h:103-105`.)

**Now rebuilt**, in `desk::main` (the kernel's former `desk` module; today
[programs/desktop/src/main.rs](../programs/desktop/src/main.rs))
beside `gr_obfind`/`act_bdown`: `gr_drgplns`, `gr_bwait`, `gr_isdown`,
`gr_plns`, `gr_extent`, `gr_obalign`, `rc_constrain`, `act_chg_draw`. The
pure halves in `desk::act` (today [act.rs](../programs/desktop/src/act.rs)): `gr_accobs` and
`DeskState::obj_extent`. The outline lists `G.g_xyicon`/`G.g_xytext` are built by
`app_start` (`desk::app`, today [app.rs](../programs/desktop/src/app.rs), `deskapp.c:988-1011`).
`i_find`'s desktop arm came in as `dir::i_find_atype` (`desksupp.c:1746-1767`);
`graf_dragbox` has disappeared from the aesbind, because it has no caller any more.

**The three rules, measured one by one** —
`measurements/measurement-2026-09-24-desk37-desk36-desk30/method/d36.actions`, one gesture:

| Image | Target | Highlight |
|---|---|---|
| `d36-after-C-prog.png` | `QED.NAP`, installed application | **yes** |
| `d36-after-D-folder.png` | folder `SUB` | **yes** |
| `d36-after-E-file.png` | `README.TXT`, plain file | **no** |
| `d36-after-F-trash.png` | trash | **yes** |
| `d36-after-G-back.png` | the dragged icon itself (already `SELECTED`) | untouched |
| `d36-after-H-released.png` | after release | taken back everywhere |

The `d36-before-*` counterparts show the box and no highlight.
The XOR erase is exact: `d36-after-H-released.png` differs from
`d36-after-B-win1.png` (before dragging) only in the info line and in the cell
of the source icon — rectangle `(58,70)-(383,211)`; on the background pattern and
on every other icon it is the same pixel for pixel.

## Named deviation

**The desktop got its own VDI workstation** —
`desk::vdibind` (the kernel's former `desk` module; its successor is
[programs/desktop/src/gsx.rs](../programs/desktop/src/gsx.rs)).
`gr_plns` draws the outline with `gsx_pline` → `gsx_xline`, that is
`vsl_udsty` + `v_pline` per segment in `MD_XOR`
(`references/emutos/aes/gemgraf.c:140-182`), and does so on the workstation
that EmuTOS's desktop **shares** with the AES — it may, because the ROM desktop
is linked into the AES. Our desktop reaches the system only through traps, and
our AES has no VDI workstation to share: it paints directly through the
raster backend, `v_opnwk` is never called, handle 1 is not open. So
the desktop opens its **own** virtual one, like every NewTOS GEM application:
`graf_handle` (AES 77) → `v_opnvwk`, plus `vsl_type(7)` + `vsl_udsty(0xffff)`,
which in EmuTOS belongs to the setup of the AES workstation
(`gsx_start`, `aes/gemgraf.c:420-422`). `gr_bwait` sets clip and
write mode anew in **every** pass — exactly what EmuTOS's own
comment at `references/emutos/desk/deskact.c:211-214` asks for.

Two more, smaller ones: `gsx_attr`'s `gl_mode`/`gl_lcolor` cache
(`aes/gemgraf.c:205-240`) is not rebuilt (it saves VDI calls and leaves the
workstation in the same state), and `ins_shortcut`'s double icon search —
see [DESK30](DESK30.md) — does not concern this loop.

**Not rebuilt, because our `gr_obfind` cannot produce it:** EmuTOS
reads `tree[-1]` for `*pdobj == NIL` and `curr_sel == 0`
(`deskact.c:334-335`); our `gr_obfind` returns `root` at this point, the
case is covered by the first query.

**Cross-check on hardware:** point 62 in
[docs/api/desktop/_hw-test-2026-09-17.md](../docs/api/desktop/_hw-test-2026-09-17.md)
— above all step 4 (no trail when dragging slowly) and step 5 (several
files at once), both more telling with a real mouse than with
the injector. Spec:
[docs/api/desktop/deskact.md](../docs/api/desktop/deskact.md), section
"`gr_drgplns` — the drag loop, and the target highlight".

## Recorded 2026-12-21 (LEGACY02)

Line 3 set to `IMPLEMENTED` on `081ef4be5` by the owner decision of 2026-12-21 in [LEGACY02](LEGACY02.md);
bookkeeping only, no code change. Audit row DESK36 of `docs/audits/2026-12-21-legacy02-part-a.md`: DONE AT MAIN
(read). Evidence: `programs/desktop/src/main.rs:402@gr_drgplns` with `i_find_atype`; QEMU run
`measurements/measurement-2026-09-24-desk37-desk36-desk30/` (the three rules, one image each). The highlight with a
real mouse stays on the real-Pi list.
