# CPANEL08 — The release package ships the Control Panel instead of System Info

Status: IMPLEMENTED (2026-12-25) | Priority: P3 | Commit: self | Missing: tester check of the 0.8 README and LIESMICH (work item 2); work item 1 is tested

Type: developer, then tester. After TASK/CPANEL07.md, before the next release. Follows from the owner decision of
2026-12-22 that the Control Panel replaces System Info; found by the developer of TASK/CPANEL05.md.

## Facts

- Until this ticket `tools/release/package-release.sh` built System Info and packed it into the ACC folder of the card
  tree (now `tools/release/package-release.sh:148@cpanel` and `tools/release/package-release.sh:196@CPANEL`).
- The package texts of the last release name it (`docs/release/v0.7.2/README.TXT:100`,
  `docs/release/v0.7.2/LIESMICH.TXT:103`); texts of published releases are not changed.

## Work

1. The package builds `CPANEL.NAC` and carries it in the ACC folder of the card tree, no `SYSACC.NAC`.
2. The texts of the next release name the Control Panel and tell users who update to remove `C:\ACC\SYSACC.NAC`.

## Acceptance

- A package built from `main` holds `CPANEL.NAC`, no `SYSACC.NAC`; the packager's own checks pass.

## State (2026-12-25)

- Work item 1 is landed and tested (`measurements/measurement-2026-12-23-cpanel08/RUNINFO.TXT`).
- Work item 2: the owner chose version 0.8 on 2026-12-25. `docs/release/v0.8/README.TXT` and `docs/release/v0.8/LIESMICH.TXT` carry
  the wording of the receipt and the tester's addition (the ZIP also replaces the user's own settings files).
- What the release itself still has to add is listed in the receipt, section "Texts for 0.8 (2026-12-25)".
