# CPANEL08 — The release package ships the Control Panel instead of System Info

Status: OPEN (2026-12-22) | Priority: P3

Type: developer, then tester. After TASK/CPANEL07.md, before the next release. Follows from the owner decision of
2026-12-22 that the Control Panel replaces System Info; found by the developer of TASK/CPANEL05.md.

## Facts

- `tools/release/package-release.sh:146@sysacc` builds System Info and `tools/release/package-release.sh:193@SYSACC`
  packs it into the ACC folder of the card tree.
- The package texts of the last release name it (`docs/release/v0.7.2/README.TXT:100`,
  `docs/release/v0.7.2/LIESMICH.TXT:103`); texts of published releases are not changed.

## Work

1. The package builds `CPANEL.NAC` and carries it in the ACC folder of the card tree, no `SYSACC.NAC`.
2. The texts of the next release name the Control Panel and tell users who update to remove `C:\ACC\SYSACC.NAC`.

## Acceptance

- A package built from `main` holds `CPANEL.NAC`, no `SYSACC.NAC`; the packager's own checks pass.
