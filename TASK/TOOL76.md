# TOOL76 — `tools/mkcard.sh` builds the card without `hdiutil` and `diskutil`

Status: IMPLEMENTED (2026-12-17) | Priority: P1 | Commit: self | Missing: tester acceptance (traced run, QEMU raspi4b #Z boot, fsck_msdos -n, manifest against the FS11 run, probe runners, cargo xtask test)

Type: developer (host tool), then tester. Spec: n/a, host tool. Owner decision 2026-12-17: ahead of the remaining
formal acceptances, which need QEMU cards.

## Facts

- In its plain mode `tools/mkcard.sh` creates each card with `hdiutil attach`, `diskutil partitionDisk`,
  `diskutil mount`, a copy, `diskutil unmount` and `hdiutil detach` (lines 224-248 of `tools/mkcard.sh` at 7e1e1df54, the `partitionDisk` call; replaced by this ticket). That goes through
  the macOS disk management.
- On 2026-12-17 the FS18 acceptance stalled three times at `diskutil partitionDisk`; macOS asked the owner for an
  administrator password (`measurements/measurement-2026-12-17-fs18/RUNINFO.TXT`). The same script ran without a
  prompt in the FS11 acceptance a few hours before. No worker may need administrator rights.
- The test-disk mode of the same script (`MKCARD_TESTDISK`, TASK/TOOL07.md) already writes its FAT16 partition with
  mtools' `mformat`, `mmd` and `mcopy`, hermetic, without a mount. `cargo xtask tosdump` also fills images with
  mtools (`tools/xtask/src/tosdump.rs`). mtools is a required host tool already.

## Work

1. The plain mode builds the MBR and the FAT16 partition and copies the files with mtools only, the way the test-disk
   mode does; no `hdiutil`, no `diskutil`, no mount. The interface stays: positional arguments, the `MKCARD_*`
   variables, the manifest (format v1, `tools/sd-manifest.sh`), the time stamps, the label, the empty folders.
2. Keep the system-disk detour of TOOL67 only if it is still needed without a mount; say which in the receipt.
3. Remove `hdiutil`/`diskutil` from the script's comments and checks where they no longer apply.

## Acceptance

- `tools/mkcard.sh` runs no `hdiutil` or `diskutil` command in either mode (shown by the script text and a traced
  run).
- A card from the new script boots on QEMU raspi4b with a `#Z` autorun (one existing probe call, for example the
  FS11 call of `measurements/measurement-2026-12-17-fs11/`), and `fsck_msdos -n` on its partition (extracted with
  `dd`) is clean; its manifest lists the same files as the committed manifest of that run (the old script is not run
  again).
- The probe runners that call `tools/mkcard.sh` (`tosdump/probes/run-*.sh`) work unchanged; `cargo xtask test` green.
