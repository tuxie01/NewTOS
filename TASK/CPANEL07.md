# CPANEL07 — Control Panel step 5: acceptance on the real Pi 4

Status: OPEN (2026-12-22) | Priority: P2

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

The resolution tried was 1280x720 (owner, same day). The files have not been read back from the card yet.
