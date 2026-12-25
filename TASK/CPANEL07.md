# CPANEL07 — Control Panel step 5: acceptance on the real Pi 4

Status: OBSOLETE (2026-12-25) | Priority: P2 | Reason: owner 2026-12-25: closed as done; acceptance met on the real Pi (owner's answers of 2026-12-23 below), no fix commit, so accept cannot record it

Type: tester, with the owner at the Pi. After TASK/CPANEL05.md. Source: the approved design `docs/analysis/control-panel-design-2026-12-22.md` of TASK/CPANEL01.md.

## Work

1. Prepare the files for the card and a short run sheet in German; the owner copies or approves the copy.
2. Evaluate the owner's report and the files read back from the card.

## Acceptance

- The owner opens the panel, reads each page, changes a setting and finds it after the next cold start.

## Owner's report from the real Pi 4 (2026-12-22)

Panel `CPANEL.NAC` b5f0daae738796ca34aeb3f268887cfe1ad8e3c5051962995f98da9b178af20f (tested on 93b6f0d2e, landed in
`5726ea521`), kernel 4991649e8ac8892252a58b84468443cfbded45f1dd32274b29feda6169f5053b (of `b78fa68db`), in `C:\ACC` beside
System Info. In the owner's words:

- "das control panel funktioniert wunderbar aber das design sieht nicht toll aus" (the look: TASK/CPANEL09.md)
- on the resolution: "umgestellt ja und fbench durchlaufen lassen"
- on 32 planes: "32 läuft auch alles auch das cookie stimmt"

The resolution tried was 1280x720 (owner, same day). The files read back from the card are evaluated in
`measurements/measurement-2026-12-22-cpanel07/RUNINFO.TXT`.

## Owner's answers (2026-12-23)

Asked by the lead one by one, answered "ja das passr alles" (all of it fits):

1. The new look (`CPANEL.NAC` 688bd6b9f3997997c90e5f02997a826f8a179bedca17152b5195749814de4258, built from 948332efc) was
   seen on the real Pi: he likes it, no flicker reported.
2. The resolution was set back to 1920x1080 and the picture came.
3. All six pages were looked at; clock and temperature are right.
4. The 32 planes were switched with the Control Panel, and that counts as the proof for TASK/SYSINFO03.md too.

## Status history

- 2026-12-25: set to OBSOLETE by `cargo xtask set-status` (was "Status: OPEN (2026-12-22) | Priority: P2")
