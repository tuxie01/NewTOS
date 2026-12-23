# CPANEL09 — Control Panel: the new look, a list with icons on the left, white pages on the right

Status: IMPLEMENTED (2026-12-22) | Priority: P2 | Commit: self | Missing: tester run; the owner looks at it on the real Pi 4

Type: developer, then tester. After TASK/CPANEL06.md is landed (same files). Owner request 2026-12-22: the panel works
very well on the real Pi, but does not look good.

## Decided by the owner 2026-12-22

- Model: zControl. Two columns, the entries on the left as a list with separators, the content on the right,
  graphically livelier. No WDIALOG: the panel draws it itself.
- The approved picture is `docs/analysis/cpanel09-look-2026-12-22/display.png` ("exactly like this"). It is a mock-up at
  640x480 in the system font, drawn by `docs/analysis/cpanel09-look-2026-12-22/mockup.py`, whose numbers are the
  measures and colours.
- All choices of a setting stay visible, as a joined bar with the chosen one filled. Pop-up buttons were offered and not
  chosen.

## Work

1. The left list: six rows with icon, name and separator, the active row filled. Click and cursor keys as before.
2. The right page: heading with a line, the settings as joined bars with "Now ..." beside the name, facts, the
   explanation on a pale ground with the setting's name as its title, a footer with status text, Save, Undo, Close.
3. The same look on the other five pages. The icons are the six of the mock-up.
4. Without colours the picture falls back to black and white; `docs/analysis/cpanel09-look-2026-12-22/mono-list.png` shows
   list, icons and frames (its pop-up buttons do not apply). The Atari builds use the same drawing code.
5. Behaviour stays: settings, saving, backups, refusals, alerts, keys, and the rule for a program's start and end.
6. The page is narrower than before, so the explanations are wrapped anew. The wording stays; a text that does not fit
   even then is listed for the lead with a proposal.
7. The raster tables of the design documents follow.

## Acceptance

- All six pages at 640x480 and 1920x1080, at 16 and 32 planes, beside the approved picture: same structure, measures and
  colours; nothing cut, at least 2 free pixels between text and frames.
- The m68k build in Hatari on ST high (640x400, one plane), TT and Falcon true colour: readable, no colour assumed.
- No visible flicker or leftovers when a page, a choice or the active row changes, when the window is covered, moved and
  topped.
- Every setting can still be chosen, saved and read back; the files are the same bytes as before the change.
- The owner looks at it on the real Pi 4.

## Owner's look at the real Pi 4 (2026-12-23)

Seen with the build of 948332efc and approved; answers in TASK/CPANEL07.md.
