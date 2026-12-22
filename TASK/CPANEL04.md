# CPANEL04 — Control Panel step 2: settings, help texts, saving; pages Memory and SD card

Status: DONE (2026-12-22) | Priority: P2 | Commit: d585aed28 | Receipt: CPANEL04-STATUS-DONE.MD

Type: developer, then tester. After TASK/CPANEL03.md. Source: the approved design `docs/analysis/control-panel-design-2026-12-22.md` of TASK/CPANEL01.md.

## Work

1. Design section 10, step CP2: settings model, radio buttons, help box, Save, Undo, Close, status line and alerts
   (sections 5.3, 7 and 9), wording as approved.
2. The token code of System Info (now `sdk/cpanel/platform/newtos/cmdline.h`) moves with its host test; its rules do not change.

## Acceptance

- Host tests of the token handling green; every alert line within 30 characters.
- QEMU raspi4b: each setting of both pages chosen, saved and read back; foreign tokens kept; the backup is the old file.
- Every help text of both pages as a screendump, nothing cut off.
