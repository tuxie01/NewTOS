# CPANEL08 — receipt (developer): the release package ships the Control Panel

Role: developer
Agent: agent-a24cfebfe501279e0, agent-aa1e6471dfe95740a

Date 2026-12-23. Branch `cpanel08` from `main` @ `be29c315a`. Spec: `TASK/CPANEL08.md`;
`docs/analysis/cpanel02-resolution-design-2026-12-22.md` section 2, Q6.

## Texts for 0.8 (2026-12-25)

Second developer run (agent-aa1e6471dfe95740a), branch `cpanel08-texts` from `main` @ `bb68bcd8f`. Work item 2; it settles point 1 of
"For the lead" below. No code changed, so no build, clippy or `cargo xtask test`.

New files `docs/release/v0.8/README.TXT` and `docs/release/v0.8/LIESMICH.TXT`, made from the 0.7.2 texts. Same changes in both:

| Place | Change | Basis |
|---|---|---|
| title, data-loss notice, source tag | 0.8, `v0.8` | owner 2026-12-25 |
| section 2 | the update paragraph proposed below | tester run 2026-12-23, part E |
| section 2, in that paragraph | copying everything also replaces `NEWDESK.INF`, `TERADESK.INF`, `KEYBOARD.KBD`: save them first | tester's addition |
| same place | also `APPS\ZVIEW\ZVIEW.INF`, the second `TERADESK.INF` in `APPS\TERADESK`, and that a deleted `KEYBOARD.KBD` comes back | my addition, from the package's file list |
| section 3 | `ACC\CPANEL.NAC` instead of `ACC\SYSACC.NAC` | proposed below |
| section 4 | the 0.7.2 list is gone; it holds the Control Panel only | proposed below |
| section 5, "No sound" | was false for 0.8: sound at the headphone jack for key click, bell and XBIOS DMA sound; no chip tones; Doom is built without sound | `06d157815`, `68cc81205`, heard on the Pi (`measurements/measurement-2026-12-21-pitest02-pi/RUNINFO.TXT`); `docs/DEVIATIONS.md` |
| section 5, menu clicks (GitHub #19) | removed: the click fix was already in 0.7.2, the issue is closed | TASK/A127.md |

The other limitations stay: GitHub #8 is open, TASK/DOOM01.md and TASK/USB03.md are parked, TASK/RTC01.md is open. Their
behaviour was not tested again.

"Keep your own config.txt" holds: since 0.6.1 only `5726ea521` changed `boot/rpi4/config.txt`, and only a comment.

### Checks

- Encoding and line ends as in 0.7.2: README ASCII, LIESMICH UTF-8 with the dash as its only other character; LF, no tab, no trailing
  blank. No new line is over 78 characters; the longer ones come unchanged from 0.7.2.
- No `TODO-REL` marker, no `0.7.2` left.
- `tools/release/package-release.sh 0.8 <work dir> <any>` stops at `release text .../TESTING.TXT missing`, as expected: the other
  four texts do not exist yet. Its remaining checks need a release build.

### What the release itself must still add

1. **The other news since 0.7.2** in section 4 of both texts. Nothing in the packager notices if they are missing. Candidates from
   `git log v0.7.2..main`; choice and wording are the release ticket's:
   - Sound: DMA sound (SND05), bell and key click (SND06). Section 5 only states the limits.
   - VDI at 32 planes (V62 to V67): section 4 names only the switch. Text effects as in EmuTOS (V41, V39).
   - BIOS and XBIOS closer to EmuTOS: system variables (BIOS20), `bcon*_vec` (BIOS22), `Getmpb(NULL)` (BIOS06), `Rsconf` (XBIOS06),
     `Gettime` (XBIOS09), `Random` (XBIOS11), `Jdisint`/`Jenabint`/`Initmous` (XBIOS16), `Bioskeys` (XBIOS19), `Setcolor`/`Setpalette`
     (XBIOS21), Falcon video queries and `_VDO` (XBIOS22), `Getrez` (XBIOS23).
   - SDK section, removed because "no changes" is not true for 0.8: `S_NEWTOS_SCRPITCH` (PITEST04), libc build check (SDK09), VDIBench
     port (TOOL78), Control Panel sources that also build for 68000 and ColdFire (CPANEL06).
2. **Program changes** go beside the programs, as new files in a folder `apps` in `docs/release/v0.8/`: ZVIEW.TXT (GIF crash and short GIFs, ZVIEW06, GitHub #18) and
   TERADESK.TXT (Video options at 32 planes, V69). Each becomes a `CHANGES.TXT` in the package and must be in
   `NAMES_ADDED`. The 0.7.2 sentence "the included programs are the same" is removed.
3. **The four other texts:** TESTING, TESTANLEITUNG, FEEDBACK, FEEDBACK-EN. The "please try" list of TESTING and TESTANLEITUNG is about
   0.7.2 and needs new content (Control Panel, resolution, sound).
4. **Workspace version** 0.8.0 in `Cargo.toml`; the packager refuses anything that does not show as 0.8.
5. **The call:** `NAMES_REMOVED="KARTE/ACC/SYSACC.NAC"`, `NAMES_ADDED="KARTE/ACC/CPANEL.NAC"` plus the files of point 2.
6. If `boot/rpi4/config.txt` changes before the release, the sentence about keeping one's own file must be checked again.

### Tester handoff

Read both files against the table above and against each other (same content in both languages). `diff` with the 0.7.2 texts must
show nothing beyond the table. No boot and no real Pi needed.

### Proposed STATUS line

2026-12-25 | **README and LIESMICH for 0.8 name the Control Panel ([CPANEL08](../TASK/CPANEL08.md)).** `docs/release/v0.8/` tells users who
update to delete `C:\ACC\SYSACC.NAC` and to save their own settings files first; "No sound" is corrected. The other news, four texts
and the version bump belong to the release (list in the receipt).

## For the lead

1. **The texts are proposed below, not filed.** There is no directory for the next release, and its version number is not
   mine to choose. Work item 2 is met only when the wording stands in `docs/release/v<next>/README.TXT` and `LIESMICH.TXT`.
2. The next release must be called with `NAMES_REMOVED="KARTE/ACC/SYSACC.NAC" NAMES_ADDED="KARTE/ACC/CPANEL.NAC"` (plus its
   own changes). Without them the packager's name check fails, as intended.

## Changes

- `tools/release/package-release.sh`: the step `sysacc` is replaced by `cpanel`, and in the manifest `SYSACC.NAC` by
  `CPANEL.NAC` (folder ACC of KARTE). `sdk/cpanel/Makefile` neither builds nor refreshes the SDK libraries, so the step first calls
  `lib_ensure` for gemlib (which includes libc) and compiler-rt. `make -B`, because the packager refuses a product that this run
  did not rebuild.
- `TASK/CPANEL08.md`: line 3, and the two cites whose symbols are gone.
- `TASK/CPANEL05-STATUS-UNFINISHED.MD`: one observation cited the removed packager line; the pre-commit check requires the cite to
  resolve, so its line number is dropped and this ticket named.

No Rust file, no program source and no published text changed.

## Trial package

Built in a separate clone of `main` @ `be29c315a` with this script as its only change, because the app directories of a worktree are
links into the main tree and the packager would have written there. The app sources and doomgeneric were copied; all SDK
libraries were built from nothing. The version is 0.7.2 only because the workspace and the existing texts say so:
**this ZIP is a trial, not a release.** Every build step of the packager ran.

    NAMES_REMOVED="KARTE/ACC/SYSACC.NAC" NAMES_ADDED="KARTE/ACC/CPANEL.NAC" \
      tools/release/package-release.sh 0.7.2 <agent dir>/pkg <agent dir>/prev/NewTOS-0.7.2.zip

- Previous release: the published `NewTOS-0.7.2.zip` from GitHub, sha256
  06142b32ff8ab70d10a8f676ffb1b7ced58e19d49f175fbb872845e79da6e90b (as recorded at its publication).
- Exit 0, all 10 checks PASS. Packager sha256 dd3a316a9bb00ef10cdc7ae5c141b3815bad9569075a6eb7f0b746fc82c988eb.
- ZIP sha256 3efdecc3a31bd0e694e811f71c230f90dfedbc5e022e0f72cc6c4e5a940b9aca, 6724806 bytes, 70 entries (0.7.2: 70).
- The two ZIP listings, compared with `diff` apart from the packager: one line differs, `SYSACC.NAC` against
  `CPANEL.NAC` in KARTE's folder ACC.
- Counter-check: the same call without the two variables ends with exit 1, `FAIL name list`, the other 9 PASS.
- `CPANEL.NAC` sha256 80ceff4928bcbdcbeac6127897bba361d22a2d2b6d2ced6f67edd6287b5185bb.
- Same names, other contents than in the published 0.7.2: `kernel8.img`, `config.txt` (one comment line), and the programs
  CoreMark, Doom, HypView, QED, TeraDesk, zView and its codecs. This ticket does not touch their sources or build steps; I did
  not look for the cause per program.
- The new step run again with an up-to-date `CPANEL.NAC`: rebuilt, same sha256.

**Why the sha256 is not the one the owner saw** (688bd6b9..., `TASK/CPANEL07.md`): `sdk/` is unchanged between that build's commit
`948332efc` and `be29c315a`. The library archive contains the path of the tree it was built in (an `assert` in mintlib's `realloc.c`). With
the main tree's archives the same sources give another sha256 with an equally long `.text` and `.rodata` shorter by 48 bytes; with
the same archives in another directory they give the same sha256. The accepted file itself no longer exists, so it was
not compared directly.

Files, not committed: `target-agents/agent-a24cfebfe501279e0/clone` (2.3 GB) and `target-agents/agent-a24cfebfe501279e0/pkg` (37 MB,
with `CHECKS.TXT`, `FILES.TSV`, `names-*.txt` and the build logs).

## Build, clippy, tests

- `cargo xtask build` for rpi4 and qemu-virt: exit 0, warnings tos-api 64, kernel 93 on both. No Rust file changed, so the
  delta is 0 and clippy and `cargo xtask test` were not run.
- `make` of the panel in the packager: no warning. `bash -n` of the script: clean. The packager has no tests of its own.

## Proposed texts for the next release

Filed in `docs/release/v0.8/` on 2026-12-25, with the additions named at the top; the files are what counts.

`<new>` is its version. All of it is about the system and what is on the card, so it belongs in README and LIESMICH.

README.TXT, section 2, after the paragraph "Then copy the CONTENTS ...":

    Updating a card that already has NewTOS:

    - Delete C:\ACC\SYSACC.NAC. The Control Panel (CPANEL.NAC) replaces it;
      if the old file stays, both appear in the Desk menu.
    - The update replaces config.txt, so the screen resolution goes back to
      1920x1080. If you had chosen another one, set it again afterwards:
      Desk menu, Control Panel, page Display. If your monitor cannot show
      1920x1080, do not copy config.txt from the ZIP; keep your own.
    - The other settings of the Control Panel are in CMDLINE.TXT. The ZIP
      has no such file, so they stay.

README.TXT, section 3, instead of the two lines on `ACC\SYSACC.NAC`:

    ACC\CPANEL.NAC                  accessory "Control Panel": system
                                    information and settings (Desk menu)

README.TXT, section 4 (new in this version), under the operating system:

    - Control Panel: a new accessory in the Desk menu replaces "System
      Info". It shows facts about the system and changes its settings, on
      six pages: System, Processor, Display, Memory, SD card, Input &
      console. Every setting has a short explanation.
      New: the screen resolution (1920x1080, 1280x1024, 1280x720, 1024x768,
      640x480) and the colour depth that programs see (16 or 32 planes).
      Changes take effect at the next cold start.
      Choose only a resolution your monitor can show. If the screen stays
      black, put the card into another computer and copy CONFIG.BAK over
      CONFIG.TXT.

LIESMICH.TXT, section 2, after the paragraph "Dann den INHALT ...":

    Wenn auf der Karte schon NewTOS ist (Update):

    - C:\ACC\SYSACC.NAC loeschen. Das Control Panel (CPANEL.NAC) ersetzt
      es; bleibt die alte Datei liegen, stehen beide im Desk-Menue.
    - Das Update ersetzt config.txt, dadurch steht die Aufloesung wieder
      auf 1920x1080. Wenn du eine andere gewaehlt hattest, stelle sie danach
      neu ein: Desk-Menue, Control Panel, Seite Display. Kann dein Monitor
      kein 1920x1080, dann kopiere config.txt nicht aus dem ZIP, sondern
      behalte deine eigene.
    - Die uebrigen Einstellungen des Control Panels stehen in CMDLINE.TXT.
      Diese Datei ist nicht im ZIP, sie bleiben also erhalten.

LIESMICH.TXT, section 3, instead of the two lines on `ACC\SYSACC.NAC`:

    ACC\CPANEL.NAC                  Accessory "Control Panel": System-
                                    Infos und Einstellungen (Desk-Menue)

LIESMICH.TXT, section 4, under the operating system:

    - Control Panel: Ein neues Accessory im Desk-Menue ersetzt "System
      Info". Es zeigt Angaben zum System und aendert seine Einstellungen,
      auf sechs Seiten: System, Processor, Display, Memory, SD card,
      Input & console. Zu jeder Einstellung gibt es eine kurze Erklaerung
      (auf Englisch).
      Neu: die Bildschirmaufloesung (1920x1080, 1280x1024, 1280x720,
      1024x768, 640x480) und die Farbtiefe, die Programme sehen (16 oder
      32 Planes). Aenderungen wirken ab dem naechsten Kaltstart.
      Waehle nur eine Aufloesung, die dein Monitor zeigen kann. Bleibt der
      Bildschirm schwarz, stecke die Karte in einen anderen Rechner und
      kopiere CONFIG.BAK ueber CONFIG.TXT.

Keeping one's own config.txt is my addition to Q6: without it, someone whose monitor cannot show 1920x1080 would have no
picture after the update. In this version only a comment differs between the two files; a later release that changes a
firmware setting has to drop or reword that sentence.

## Tester handoff

- In a clone of this commit, not in a worktree with linked `sdk/apps/`: run the call above. Expected: exit 0, 10 PASS, `ACC` holds
  only `CPANEL.NAC`, the name lists differ in that one line.
- Counter-check: the same call without the two variables ends with exit 1 and `FAIL name list`.
- Optional: boot the packaged `KARTE` in QEMU raspi4b; the Desk menu has one entry "Control Panel" and its window opens (not run by me).
- Nothing here needs the real Pi.

## Proposed STATUS line

2026-12-23 | **The release package ships the Control Panel ([CPANEL08](../TASK/CPANEL08.md)).** `tools/release/package-release.sh` builds
`CPANEL.NAC` and packs it instead of `SYSACC.NAC`; a trial package differs from 0.7.2 by that one name. The wording for the next
release (remove `SYSACC.NAC`; the update sets the resolution back to 1920x1080) is in the receipt and still has to go into its texts.

## Out-of-scope observations

- Programs linked with mintlib carry the absolute path of the build tree (`realloc.c`), so a published package shows it and its
  sha256 depends on the directory it was built in.
