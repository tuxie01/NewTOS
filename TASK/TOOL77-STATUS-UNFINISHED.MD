# TOOL77 — receipt (developer, 2026-12-18)

Role: developer
Agent: developer-aa9a5441034b745e0

Branch `tool77` from `main` 13933dfea, worktree `.claude/worktrees/agent-aa9a5441034b745e0` (the harness pinned the
worker to this worktree and refuses git outside it; its `target` is a symlink to the agent scratch dir
`target-agents/agent-aa9a5441034b745e0/target`; the gitignored build outputs the script needs, `sdk/libc/build`,
`sdk/libm/build`, `sdk/ldg/build`, `sdk/zview/build`, `tosdump/build`, `sdk/apps/present/build`, are untracked
symlinks to the main tree, not committed). Spec: n/a (host tool). No `hdiutil` or `diskutil` was run at any point of
this work, no password or authorization prompt appeared.

Changed: `tools/make-sd-image.sh` (plus line 3 and the one cite this ticket breaks in `TASK/TOOL77.md`, this receipt,
and anchor line numbers in five citing docs, see below).

- The script now fills a staging tree (`$V` = `<work>/stage/C`, `$VD` = `<work>/stage/D`) instead of the mounted
  volume; every content block between the REQUIRED check and the TERADESK.INF heredoc is unchanged (same `cp`,
  `printf`, `build_example`, SD_* switch logic; `$V` keeps its name, so `tools/release/package-release.sh`'s
  extraction of the TERADESK.INF heredoc is byte-identical: sha256 `f659c896...` before and after).
- New section `Write the image`: `dd` zero image, MBR entries written by `printf | dd` (helpers `chs`/`le` as in
  `tools/mkcard.sh`, new `mbr_entry`), signature 0x55AA, then `fill_partition` per partition: `mformat` (FAT16, 512 root
  entries, hidden = start LBA, 4 sectors per cluster doubled below 65000 clusters, labels NEWTOS / NEWTOS1),
  `mcopy -s` of the staging tree, `mcopy -s -n -m` read-back into `<work>/readback/<drive>`, `diff -r` staging vs.
  read-back (a mismatch ends the script). The manifest's `file` lines come from the read-back copy, i.e. from the
  card; D: first, then C:, as before. The old MBR sanity check (python) and manifest assembly are unchanged.
- Layout: C: from LBA 63 to the end of the last whole 16x63 cylinder, type 0x06; at 64 MiB this is the geometry
  diskutil produced (`start_lba=63 sectors=130977`, `measurements/measurement-2026-11-12-tool67/serial/msd-fixed.log`)
  and the BPB equals the diskutil BPB recorded in `tools/mktestdisk.sh`'s header (spc 4, 2 FATs x 128, 32 root
  sectors, hidden 63). With SD_FSBENCH_D: C: = first half (rounded down) of the whole cylinders, D: the rest, both
  type 0x06 (no earlier run records diskutil's two-partition LBAs, so this split is new, documented in the header).
- mtools runs with `MTOOLSRC=/dev/null MTOOLS_SKIP_CHECK=1`; long names stay ON (unlike mkcard's `MTOOLS_NO_VFAT=1`),
  so `Apps` keeps its spelling in an LFN entry beside the 8.3 entry `APPS`, as on the macOS-written card; the
  manifest paths therefore equal the old ones (`C:\Apps\QED\qed.rsc` etc.). Volume serial and time stamps stay
  "random / now", as with diskutil.
- Removed with the mount: `hdiutil attach/detach`, `diskutil partitionDisk/info/unmount`, `mdutil`, `dot_clean`,
  `sync`, the volume-metadata `rm`, the DEV/cleanup trap part. The build directory moved from `$TMPDIR` (TOOL67
  detour, needed only for the mount point) to `mktemp -d "$(dirname image)/.make-sd-image.XXXXXX"`, as mkcard.
- New input checks before anything is written: mtools present (`mformat`, `mcopy`), size-MiB numeric and giving
  partitions of >= 65536 sectors and <= 65000 clusters of 64 sectors: 33..2031 MiB, with SD_FSBENCH_D 65..4062 MiB
  (bounds checked by an arithmetic sweep over 1..4200). All known callers use 64 or 256.
- `grep -c 'hdiutil\|diskutil' tools/make-sd-image.sh` = 0 (the header names "the macOS disk tools" for history).

Anchor-only edits (the commit shifts the script's lines; the pre-commit doc-check reported 10 cites "broken by this
commit"): `TASK/V69-STATUS-UNFINISHED.MD` (725@TERAINF, 113@PRESENT), `docs/api/bios/_bcon-vec-contract.md`
(93@argvtest x2, 264@python3), `docs/api/vdi/raster/_raster.md` (113@PRESENT, 112@teradesk, 92@REQUIRED),
`docs/audits/2026-11-07-desk70-tos-exit.md` (599-602@launch_native), `docs/sdk/05-abi-pitfalls.md` (247@AUTO). New
numbers = the old cited line mapped through the diff (difflib on old/new script), symbol within +-5. Done by hand
because `doc-check --fix-anchors` (TASK/TOOL49.md) is still OPEN; the German text of the dated audit
`docs/audits/2026-11-07-desk70-tos-exit.md` was not translated (anchor-only change, the rule's TOOL49 exemption in
spirit; the lead decides). `TASK/TOOL77.md`'s own cite `:173@partitionDisk` names the removed call and was rewritten
as plain text with the old commit, as TOOL76 did for its own cite.

## Evidence (developer runs, not the acceptance)

Scratch: the agent scratch dir agent-aa9a5441034b745e0 under target-agents (run1 = default image, run2 = SD_FSBENCH_D, run3 = refusals,
boot = QEMU smoke boot).

1. Traced default build: `bash -x tools/make-sd-image.sh <scratch>/run1/sd.img 64`, rc 0, 7.8 s. Trace 777 lines,
   `grep -cE 'hdiutil|diskutil|mdutil|dot_clean|mount'` = 0. Output `OK: MBR FAT16 partition type=0x06 start_lba=63
   sectors=130977`, `optional missing: none`, 86 files. `minfo`: banner MTOO4049, spc 4, 2 FATs, 512 root slots,
   128 sectors per FAT, hidden 63, 130977 sectors. Image sha256 `e6a2ae4566e73dcae91b130da483fb89658f2fc4bbc468b82bfa479150b0694f`,
   manifest `033a9ebf157042478225cc33de231cb70bee69721c6f960390d6c7eaeb8c12d2`.
2. `fsck_msdos -n` on the dd-extracted C: (skip 63, count 130977): phases 1-3 clean, rc 0 ("100 files, 59146 KiB
   free").
3. Manifest vs. an earlier make-sd-image manifest: `measurements/measurement-2026-11-07-desk70-test2/default.img.manifest`
   (built by the hdiutil/diskutil script, `optional_missing none`): the 86 `file` paths are identical (`diff` of the
   path column empty). Content differs only for the three random files (KERNEL8.IMG, LYNXBOOT.IMG, DATA.BIN) and for
   programs rebuilt since 2026-11-07 (QED.NAP, DESKTOP.NAP, LIBTEST.NCP, MATHTST.NCP, ZVIEW.NAP, the ten codecs).
   The old manifest has a `metadata C:\.Spotlight-V100` line, the new one none (no macOS mount, no metadata).
   The TOOL67 manifests (`measurements/measurement-2026-11-12-tool67/manifests/`) are NOT a usable reference: their
   build saw a partial zView dist (54 files, no CODECS/ICONS/ZVIEW.RSC, SAMPLES missing).
4. SD_FSBENCH_D, 256 MiB, two dummy .DAT files: rc 0, trace without any disk tool; `OK: ... start_lba=63
   sectors=262017` and `OK: ... partition 2 (D:) type=0x06 start_lba=262080 sectors=262080`; MBR entries
   `00010100060f7f033f00000081ff0300` / `00004104060fbf07c0ff0300c0ff0300` (CHS checked by hand); `switch
   SD_FSBENCH_D=...` and both `D:\FSBENCH\*.DAT` lines in the manifest; `fsck_msdos -n` on both extracted partitions
   clean. Image `c34d7b387bb1c0b989d01241d48fb537ff72d6e3f3b2a924214a794b221542ac`.
5. Refusals: size 32, size `x`, SD_FSBENCH_D with 64 -> one error line each, rc 1, nothing written.
6. QEMU raspi4b smoke boot of an APFS clone of image 1 with the release kernel of this branch
   (`k8.img` `3235eea3c81f3e5948b9a9455de894f6194d5c2d28e461e6260ebe94c4d2f895`), `-append serial=on`, QMP screendump
   at 60 s: serial shows `[auto] running C:\AUTO\MXPROBE.NCP` ... `MXPROBE: PASS`, `[desk] desktop up (1 drives)`;
   the screendump (`desk.png` `f034e03da7bd61ac21c0890cbbbf0d226e134c6d5dda5125af8ce7fba6957579`) shows the desktop
   with menu bar, DISK C, TRASH, PRINTER. Image unchanged by the boot (same sha256).

Builds: `cargo xtask build --board qemu-virt` OK, `--board rpi4` OK (debug), `--board rpi4 --release` OK; no Rust
touched, so clippy delta 0 (kernel warning count 93 at qemu-virt, unchanged baseline).
`cargo xtask test` (full, twice; the second run on the final staged tree): rc 0, 2656 passed / 0 failed / 7 ignored, no SKIPPED line.

## Tester handoff

- Acceptance per `TASK/TOOL77.md`: (a) `grep -c 'hdiutil\|diskutil' tools/make-sd-image.sh` = 0 and a `bash -x` run
  whose trace has neither; (b) QEMU raspi4b boot of the image to the desktop (`-append serial=on`; serial
  `[desk] desktop up`, screendump; opening C: shows the root folder incl. `APPS`, `ACC`, `GEMSYS`, `ZVIEW`);
  (c) `fsck_msdos -n` on each dd-extracted partition (offsets from the `OK: MBR` lines); (d) the manifest's `file`
  paths against `measurements/measurement-2026-11-07-desk70-test2/default.img.manifest` (86 paths when
  `sdk/zview/build/samples/IMAGES` exists; the TOOL67 manifests saw a partial zView dist); (e) `cargo xtask test`.
- Worth a second look: the SD_FSBENCH_D layout (new split, see above) with a real FSBENCH set
  (`sdk/examples/fsbench/gen-fsbench-files.py`), 256 MiB; and that no prompt appears when run from a non-Terminal
  app.
- Real-Pi4-only: nothing (QEMU image only).

## Proposed docs/STATUS.md line

`| 2026-12-18 | **make-sd-image.sh builds the QEMU image with mtools, no hdiutil/diskutil ([TOOL77](../TASK/TOOL77.md) <hash>, Developer).** Why: the macOS disk management can ask for an administrator password (owner 2026-12-17, as TOOL76 for mkcard); the image is staged, written by mformat/mcopy, read back and compared, manifest unchanged in format and paths. |`

## Rework 1 (lead follow-up, 2026-12-18): the SDK docs

On the lead's request, second commit on `tool77`: the SDK docs no longer describe make-sd-image as using
hdiutil/diskutil. `docs/sdk/02-prerequisites.md`: the host-tool row is now `mtools` (`mformat`, `mcopy`, 4.0.49 on
this host; `brew install mtools`), and the host-assumption bullet says the script writes with mtools only and still
uses BSD `dd`/`stat` (so it runs on macOS). `docs/sdk/06-image-and-testing.md`: the script description (staging,
MBR, mformat/mcopy, read-back compare, MBR check; no attach, no mount, no admin rights); the hdiutil/diskutil
"add your own program" recipe is replaced by an mtools one (`mcopy -i "$IMG@@32256" MYAPP.NAP ::/`, then
`mcopy -o` for `NEWDESK.INF`). I checked it on a clone of the run-1 image: both files on C:, NEWDESK.INF content
correct, `fsck_msdos -n` clean. The AppleDouble warning now says mtools never creates them and `dot_clean -m`
applies after a copy onto a mounted volume. `docs/sdk/15-host-checklist.md`: B13 is `mtools`
(`mformat --version | head -1`, expect `mformat (GNU mtools) 4.0.49`); B16 also names B13. None of the three files
had German text. `grep 'hdiutil\|diskutil\|newfs_msdos\|mdutil'` on the three files gives nothing.
`cargo xtask doc-check` on the three files reports 8 failures. All 8 are on lines this commit leaves unchanged, and
all are gitignored paths that are absent in this worktree (the SDK and tosdump build directories, the Applications
tree, the harness worktree directory). `doc-check --staged`: 0 failures, 8 legacy ignored, 0 broken by this commit. Lead decision:
the anchor-only edit to the German dated audit falls under the spirit of the TOOL49 exemption, so it stays
untranslated.

## Out-of-scope observations

- `tools/sd-manifest.sh` header still says `files <mount-point>` / "just before the partition is unmounted"; both
  callers now pass a staging or read-back directory.
- `docs/sdk/00-quickstart.md:391` says "On macOS, `hdiutil`/`diskutil` can build the same image without `mtools`"
  (quick-start image, not make-sd-image; left as is).
