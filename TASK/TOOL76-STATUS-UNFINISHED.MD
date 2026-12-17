# TOOL76 — receipt (developer, 2026-12-17)

Role: developer
Agent: developer-aebda6080de502465

Branch `tool76` from `main` 7e1e1df54, worktree `.claude/worktrees/agent-aebda6080de502465` (the harness pinned
the worker to this worktree; its `target` is a symlink to the agent scratch dir
`target-agents/agent-aebda6080de502465/target`, scratch cards under `target-agents/agent-aebda6080de502465/scratch`).
Spec: n/a (host tool). No `hdiutil` or `diskutil` was run at any point of this work, no password prompt appeared.

Changed: `tools/mkcard.sh` only (plus line 3 and one stale cite in `TASK/TOOL76.md`, this receipt).

- Plain mode rewritten on mtools: `dd` zero image, MBR entry 1 and signature written with `printf | dd`, FAT16 by
  `mformat`, folders by `mmd -D s` (new helper `mkdirs`), files by `mcopy -m -D o` (new helper `put`: stage copy,
  `touch -t`, `mcopy`; `-D o` keeps "NEWDESK.INF last wins over a pair with its name"). The manifest's `file` lines come
  from the staging copy of exactly the files written (as `tools/mktestdisk.sh` and the D: of the test-disk mode).
- Layout: MBR entry 1, not active, LBA 63 to the end of the last whole 16x63 cylinder, type 0x06 (0x04 below 65536
  sectors), CHS for 16x63. FAT16: 512 root entries, 4 sectors per cluster doubled until < 65000 clusters, hidden 63,
  serial 4E54-4344, label MKCARD_LABEL. At 64 MiB the MBR entry is byte-identical to `tools/mktestdisk.sh`'s
  (`00 01 01 00 06 0f 3f 81 3f 00 00 00 a1 ff 01 00`) and the BPB is the 64 MiB geometry recorded there
  (130977 sectors, spc 4, 2 FATs x 128, 32672 clusters).
- Shared between both modes now: the mtools environment (`MTOOLSRC=/dev/null`, `MTOOLS_NO_VFAT=1`, `TZ=UTC`,
  `SOURCE_DATE_EPOCH` = MKCARD_STAMP), the helpers `chs`/`le` (moved up unchanged from the test-disk branch), `STAGE`,
  one EXIT trap (remove the work dir; on failure also `<image>` and its manifest, as both modes did before), and the
  mtools presence check (was test-disk only).
- New input check: plain mode refuses MKCARD_SIZE_MIB outside 17..2031 before the image is touched (17: at least
  16 MiB in the partition, as the test-disk D: check; 2031: at most 65000 clusters of 64 sectors). All known callers
  use 64, 128 or 512.
- Work item 2 (TOOL67 detour): **not kept**. It existed only because the mount point could not lie on /Volumes/Daten;
  without a mount the build directory is `mktemp -d "$(dirname <image>)/.mkcard.XXXXXX"`, and the final `mv` is a
  rename on the same volume. Nothing goes to the system disk any more (both modes).
- Work item 3: the header no longer mentions `hdiutil`/`diskutil`; `dot_clean`, `mdutil`, `sync`, the AppleDouble and
  volume-metadata removal are gone with the mount. `grep -c 'hdiutil\|diskutil' tools/mkcard.sh` = 0.
- Interface unchanged: positional arguments, MKCARD_LABEL/SIZE_MIB/DIRS/STAMP/TESTDISK, manifest v1 via
  `tools/sd-manifest.sh` with `switch n/a` / `optional_missing none`, per-file `@YYYYMMDDhhmm` stamps.
- Side effect, better than before: the same inputs give the same image bytes (two FS11 builds: both
  `eefa2d2bc9834eb41fa68e7d07b3322807c6ebfa6cae4ff5d0e07e0b3db91116`); FAT times of folders and the label are now
  MKCARD_STAMP instead of the build time.

## Evidence (developer runs, not the acceptance)

- Build: `cargo xtask build --board rpi4 --release` OK, `cargo xtask build --board qemu-virt` OK (kernel: 93 warnings,
  unchanged code; no Rust file touched, so clippy new = 0 by construction, not re-run).
- `cargo xtask test` (full): 2656 passed / 0 failed / 7 ignored, rc 0 (= the FS11 run's baseline 2656/0/7).
- Traced run, the FS11 call (final card of `measurements/measurement-2026-12-17-fs11/method/mkcard-call.txt`, line 2,
  with the repo paths): `bash -x tools/mkcard.sh <scratch>/fs11a.img measurements/measurement-2026-12-17-fs11/method/NEWDESK.INF FS11A.NAP=measurements/measurement-2026-10-13-fs11-aux-acceptance/bin/FS11A.NAP`
  rc 0; the trace (179 lines) has 0 `hdiutil`/`diskutil`/`mount`; commands run: `dd` x3, `printf`, `mformat`,
  `mcopy` x2, `cp -X`, `touch`, `mv`, `tools/sd-manifest.sh`.
- Manifest vs `measurements/measurement-2026-12-17-fs11/fs11a.img.manifest`: the `file` lines are identical
  (FS11A.NAP a8d62d87... 51000, NEWDESK.INF 427a24b2... 394); all other lines equal except `image`, `image_sha256`,
  `created`.
- `fsck_msdos -n` on the `dd`-extracted partition (skip 63, count 130977): exit 0, "2 files, 65292 KiB free".
- QEMU raspi4b, release kernel `ebc751a3c605eafd1a973c4264845ac919d7175377b8e23af8109bdad8459aac`, `-append serial=on`,
  APFS clone of the FS11 card, 90 s: `[shell] sh_ldapp: starting C:\FS11A.NAP` (#Z autorun), every FS11A check `ok`
  up to Fread(-3,80); stops at Fread(-2,1) as in the FS11 run (BIOS09 AUX wait, stale probe expectation).
- Probe runners, unchanged: `tosdump/probes/run-awprobe.sh` (64 MiB card): probe ran, W1/R1/W2 lines, the probe wrote
  C:\AWPROBE.LOG to the card. `tosdump/probes/run-dcprobe.sh newtos gem` (MKCARD_SIZE_MIB=512, 25 pairs incl. a
  16 MiB file): qemu `done`, DCPROBE.LOG to `end`, its own `fsck_msdos -n` after the run exit 0.
- Test-disk mode regression: with one `tools/mktestdisk.sh` image, the old script (`git show 7e1e1df54:tools/mkcard.sh`,
  test-disk branch only, which never ran hdiutil) and the new one give the same card
  (`bb2e5c906f557bcfc4f98f16fb951231ae9ec0a884074fa715f2769e16904362`) and the same manifest.
- Plain-mode edge cases: MKCARD_DIRS with nested folders, a nested lower-case destination, an `@stamp` pair, a pair
  named NEWDESK.INF (the INF wins), a lower-case label (mformat stores it upper case): all as described; sizes
  17/32/128/512/2031: type 04/04/06/06/06, spc 4/4/8/32/64, fsck clean; 16 and 2032 refused before the image;
  a missing host file refused; a mid-build failure removes the work dir, the old `<image>` and its manifest.

Gitignored outputs cited (under `target-agents/agent-aebda6080de502465/scratch`, about 0.4 GB, removed with the
agent dir): fs11a.img `eefa2d2bc9834eb41fa68e7d07b3322807c6ebfa6cae4ff5d0e07e0b3db91116`, kernel8-rpi4.img
`ebc751a3c605eafd1a973c4264845ac919d7175377b8e23af8109bdad8459aac`.

## Tester handoff

- Acceptance 1: `grep -c 'hdiutil\|diskutil' tools/mkcard.sh` = 0, and a `bash -x` run of the FS11 call above whose
  trace has no `hdiutil`/`diskutil`. Expect no macOS prompt of any kind.
- Acceptance 2: the FS11 call (method/mkcard-call.txt line 2, the aux-acceptance FS11A.NAP), boot on QEMU raspi4b with
  `-append serial=on`; expected `sh_ldapp: starting C:\FS11A.NAP` and the FS11A `ok` lines up to Fread(-3,80);
  `fsck_msdos -n` on `dd if=card bs=512 skip=63 count=130977` exit 0; manifest `file` lines equal to the committed
  `fs11a.img.manifest`. A `MKCARD_TESTDISK` card (e.g. `run-pxprobe.sh` or `cargo xtask tosdump --disk`) exercises the
  other mode.
- Acceptance 3: any `tosdump/probes/run-*.sh` that calls `tools/mkcard.sh` (awprobe, dcprobe 512 MiB shown above);
  `cargo xtask test`.
- Real-Pi4-only: none (QEMU images only; the tool never touches a real card).

Proposed `docs/STATUS.md` line: `2026-12-17 TOOL76: tools/mkcard.sh builds its plain card with mtools only (MBR by
dd, FAT16 by mformat/mmd/mcopy), no hdiutil/diskutil/mount, no system-disk detour; interface and manifest unchanged,
images now byte-reproducible (<commit>).`

## Out-of-scope observations

- `tools/mktestdisk.sh:33-39@diskutil` still says mkcard gets its 64 MiB geometry from diskutil; now mkcard writes it with mformat.
- `tools/make-sd-image.sh` still uses hdiutil/diskutil (`partitionDisk`), the same password-prompt risk for the default QEMU image.
- `measurements/measurement-2026-12-17-fs11/method/mkcard-call.txt` line 1 names the pre-AUX FS11A.NAP (50672 bytes); the committed manifest belongs to line 2.
- The ticket's "e.g. the FS11 call" probe stops at Fread(-2,1) on main (stale probe expectation, already noted in the FS11 run).
