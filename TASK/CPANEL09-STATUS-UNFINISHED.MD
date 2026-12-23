# CPANEL09 — receipt (developer): Control Panel, the new look

Role: developer
Agent: agent-a16acd97cfaa7e4dd

Date 2026-12-22. Branch `cpanel09` from `main` @ `ee92ce6cf`. Spec: `TASK/CPANEL09.md`; `docs/analysis/cpanel09-look-2026-12-22/`;
`docs/analysis/control-panel-design-2026-12-22.md` sections 3 to 7 and 9; `docs/api/vdi/`. SDK C and documents only: no Rust file, no kernel
change, no WDIALOG.

## For the lead: points to confirm

1. **The window is 18 pixels higher than the picture where there are settings** (work area 399 instead of 381). The footer has room
   for 24 characters left of Save. "Not saved yet." and "Saved." fit there as in the picture; the sentences that belong to them do
   not. They stand unshortened in a grey line of their own above the footer. Proposal if the picture's height is to
   be kept: drop that line and show only "Not saved yet.", "Saved." and "Saving is off." The sentences that would be lost:
   "Takes effect at the next cold start.", the names of the backup files, "No C:\CMDLINE.TXT yet: the defaults apply.", and why saving is off.
2. **"Now 16-plane high colour"** instead of the picture's "Now 16-plane": it fits, so it is not shortened.
3. **"Screen memory" stays on the Display page**, the picture does not have it. The help box begins 8 pixels lower because of it.
4. **One new text**, for a NewTOS screen below 640x480: the known alert with "640 x 480". The settings no longer fit into 400 lines.
5. **Screens with a palette (TT, 16 or 256 colours) are black and white**, not only ST high: their palette belongs to all programs and
   can hold anything.

## Changes

- `sdk/cpanel/core/draw.c`, `sdk/cpanel/core/draw.h`: `cp_build` and `cp_update` make a list of boxes, texts and icons instead of an AES object tree; `cp_hit`, `cp_area`.
- `sdk/cpanel/core/paint.c` (new): paints that list with the VDI. A virtual workstation is open only while painting, because an
  accessory's memory belongs to the running program. With direct colour one pen of this workstation takes each colour; no
  palette is changed.
- `sdk/cpanel/core/panel.c`: a page change paints the two rows and the page, a choice only its parts; low window for 640x400.
- `sdk/cpanel/core/model.c`, `sdk/cpanel/core/model.h`: the status in two parts, `cp_status` and `cp_status_detail`.
- `sdk/cpanel/core/page.h`, `sdk/cpanel/pages/`: an icon per page (rectangles, both colour and black and white), `CP_PAGE_ABI` 2, texts wrapped anew.
- `sdk/cpanel/tests/cpanel-host.c`, `sdk/cpanel/tests/startfile-host.c`, `sdk/run-host-tests.sh`, `sdk/cpanel/Makefile`. `sdk/cpanel/core/text.c` needed no change.
- Documents: raster, window, status table of the design; shifted cites in `docs/analysis/cpanel02-resolution-design-2026-12-22.md`, `docs/api/aes/accessories.md`.

## Texts

Wrapped anew, wording unchanged (checked by script against the old lines), now at most 52 characters: the explanations of all ten
settings and the first sentence of the Display page. Lines: CPU clock 8, Colour depth 9, Resolution 7, Memory protection 9, Address-space
IDs 8, SD card mode 8, Block cache 7, Cache share 8, Mouse while busy 10, Serial console 8. **All fit**; the limit is 10 lines, 8 on
the SD card page.

Changed form: "Now: x" is "Now x", and the headings are no longer in capitals (both as in the picture); the status is split (point 1).
Does not fit in the picture's place: only the status sentences of point 1.

## Beside the approved picture (QEMU, page Display, 1280x720 chosen, explanation of the colour depth)

| Part | 640x480 and 1920x1080, 16 and 32 planes |
|---|---|
| list with the six icons | no pixel differs (16 planes: at most 4 of 255 per channel, 5-bit colours) |
| footer with status and three buttons | no pixel differs, but 18 pixels lower |
| heading, names, both bars | equal, except that the line under the heading is 1 pixel shorter, flush with the help box |
| values | the text of point 2, and the running size |
| below | point 3; the explanation has its full text, the picture a shortened one |

Drawn by the AES, not by the panel: title bar, closer and the desktop. The picture's flat grey title bar is there the usual pattern.
On the SD card page the three settings stand 44 pixels apart instead of 48, so that 8 lines of explanation fit. A
greyed-out choice is light grey text (the VDI's light effect does nothing with 16-bit colour, `docs/api/vdi/output/_text.md`).

## Checks

- `make -C sdk/cpanel clean newtos m68k m5475`: 0 warnings (`-Wall -Wextra`). ColdFire is a build check only, never run.
- `sdk/run-host-tests.sh`: 41 passed, 0 failed, 0 skipped; `cpanel-host` 54116 checks. New there: 2 free pixels on every page with every explanation;
  what a choice changes lies in what is painted again (fails with 40 errors when the detail line is left out).
- `cargo xtask build --release`: `qemu-virt` OK, `rpi4` OK. Clippy and `cargo xtask test` not run: no Rust file touched, 0 new.
- `cargo xtask doc-check` on the design documents: 0 failures; `docs/api/aes/accessories.md` has one old failure (a missing `sdk/windom` path).
- host_clang: Apple clang version 21.0.0 (clang-2100.5.3.3).

QEMU raspi4b, scripted mouse, 0 exceptions, screendumps looked at:

| Run | Seen |
|---|---|
| `pages16`, `pages32` (640x480), `big`, `big32` (1920x1080) | six pages, ten explanations; the work area is the same in all four except the values that differ by nature (free memory, size, planes) |
| `pages16`, `pages32` | a size chosen, Undo, another page and back: every pixel as at first; size, colour depth and cache saved in turn, the last through the closing question; reopened with the saved value |
| `old` (accessory of `ee92ce6cf`) | the same three saves: `CONFIG.TXT`, `CONFIG.BAK`, `CMDLINE.TXT`, `CMDLINE.BAK` byte for byte the same after each |
| `life` | moved, covered, topped, closed, reopened at the moved place, nothing left behind |
| `dmg` (`CMDLINE.TXT` damaged) | choices and Save grey, a click changes nothing |

Hatari, pinned ROM: TT 640x480 (moved, covered, topped, cursor keys), Falcon true colour (in colour), ST high 640x400 on a 68000 (the low
window fits; closed, reopened), ST 640x200 (the alert). Not seen: flicker, screendumps cannot show it. The changed part is
cleared to white and drawn again, without a buffer.

A defect found and fixed on the way: after a choice the old status sentence was half left over; the host check above is for it.

## Tester handoff

- Scripts in directory m, under `target-agents/agent-a16acd97cfaa7e4dd` (gitignored): `newtos.sh` (cards, injector, six drives), `run-hat.sh`, `cmp.py` (beside the
  picture), `same.py`. Work area at 640x480: 5,61; at 1920x1080: 645,361. Click points: `act.py`, relative to it.
- Expected: the tables above. Not driven: QED and TeraDesk beside the panel, a program's start and end (`check_window` is unchanged),
  the refusals of `CONFIG.TXT`, a saved value for the seven other settings (host test only), 640x400 with settings.
- Real Pi 4 only: the owner's look; flicker on a monitor.
- The injector worktree `inj` is removed; its kernels are in directory bin, `arm.sh` needs a new one (`git worktree add --detach`). `optional_missing none` in all manifests. sha256: `CPANEL.NAC`
  688bd6b9f3997997c90e5f02997a826f8a179bedca17152b5195749814de4258; m68k `CPANEL.ACC`
  ac2e2295b5ab085aba57397f39dd843a57f00ebcefdce25a81f889d46883c0ee; m5475
  c8303924fa86b0b09cb9cf5c1f11a32785a164b4dabe39f10646b7f5d5879c0e.

## Proposed STATUS line

2026-12-22: Control Panel, new look (CPANEL09): list with icons on the left, white page with joined bars on the right, after the owner's
picture, drawn with the VDI; black and white on screens without direct colour. Saved files unchanged. Real Pi open.

## Out-of-scope observations

- `docs/api/aes/accessories.md` cites `sdk/windom/windom-1.21.3/src/menu_execcmd.c`, which is not in the tree.
