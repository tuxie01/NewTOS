# TOOL77 — `tools/make-sd-image.sh` builds the QEMU image without `hdiutil` and `diskutil`

Status: OPEN (2026-12-18) | Priority: P2

Type: developer (host tool), then tester. Spec: n/a, host tool. Follow-up of TASK/TOOL76.md; owner decision
2026-12-17 (no worker may need administrator rights).

## Facts

- TASK/TOOL76.md moved `tools/mkcard.sh` to mtools after macOS asked the owner for an administrator password at
  `diskutil partitionDisk` (`measurements/measurement-2026-12-17-fs18/RUNINFO.TXT`).
- `tools/make-sd-image.sh`, the standard QEMU image, still attaches with `hdiutil` and partitions and mounts with
  `diskutil` (`tools/make-sd-image.sh:173@partitionDisk`), so the same prompt can stop any run that builds it.
- The mtools path of `tools/mkcard.sh` (TOOL76, `b51d433dc`) and of `tools/mktestdisk.sh` is the model.

## Work

1. Build the image (MBR, one or two FAT16 partitions, the files, the manifest) with mtools only; the `SD_*`
   switches, the content and the manifest format stay.

## Acceptance

- No `hdiutil` or `diskutil` call in the script (script text and a traced run).
- The image boots on QEMU raspi4b to the desktop; its manifest lists the same files as the manifest of an image
  built at `main` before the change (from an existing run, the old script is not run again); `fsck_msdos -n` on each
  partition clean; `cargo xtask test` green.
