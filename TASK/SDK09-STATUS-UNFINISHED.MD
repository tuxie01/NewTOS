# SDK09 — receipt (developer): `ldbl-host` fails on a foreign libc build record, not on the code

Role: developer
Agent: developer-sdk09 (Opus, agent a17e0a2ad4055f88f)

Date 2026-12-18. Branch `sdk09` from `main` @ `b38312386`, worktree
`.claude/worktrees/agent-a17e0a2ad4055f88f` (the harness isolates this agent to that worktree and refuses git
commands outside it, so the branch could not be created under `target-agents/agent-a17e0a2ad4055f88f/wt`; scratch,
logs and the cargo target dir are in the agent directory agent-a17e0a2ad4055f88f under target-agents, gitignored, removed on landing). Spec: none (SDK host test).
Host clang during all runs: `Apple clang version 21.0.0 (clang-2100.5.3.3)`.

## Cause (with evidence)

The test fails only in the main tree, and only because the main tree's gitignored `sdk/libc/build/` holds the
build record of **another tree**, not because of the code at `main` or the host clang.

1. Main tree, `sdk/libc/tests/ldbl-host.sh` run read-only from there (`TMPDIR` in the agent dir): rc 1, step 1 links
   (`LDBL.NCP linked (251696 bytes), undefined symbols: 0`), then **137** lines `FAIL: no compile command for
   libc.a(<member>)`, then `2  rebuild parity: 0 of 202 linked archive members byte-identical, 65 identical but for
   the compiler identification (.comment), 0 differ`, then `FAIL: x18 test program does not link from the rebuilt
   members alone` with undefined `strtold`, `qecvt`, `__finitel`, ... and `__extenddftf2` (from `src__e_sqrtl.o`,
   `s_cbrtl.o`, `s_cosl.o`, 11 more) — the reported symptoms.
2. All 646 `-o` paths in the main tree's `sdk/libc/build/compile-commands.txt` (2026-11-19 20:07, sha256
   `46cdc1f817ce756324e6301afc88206093ff746184da91c3f2207cfde8e5cc11`) name
   the object directory of the worktree of agent a2e56c27c67de64b3 (target-agents, gone since); the test looks for `-o <main tree>/sdk/libc/build/obj/<member>`,
   so none of the 137 libc members is found. The same directory's `build-libc.log` (sha256
   `0ee20411fb2503d9043744ed5a4aa54982eab63b7ccd43f3be69fb50d4775c45`) says
   `archived -> .../agent-a2e56c27c67de64b3/wt/sdk/libc/libc.a (1305954 bytes)` and `clang-2100.4.1.1`, while the main
   tree's own `sdk/libc/libc.a` is from 2026-11-18 14:46, 1305746 bytes (sha256
   `3fa0168cabbe06f454a05616adbf5ffad4c86dd695b06b1e166abd4cbe0dafe2`): archive and record are from two different builds.
3. Who wrote it: the PITEST02 preparation of 2026-11-19 worked in that worktree
   (`measurements/measurement-2026-11-19-pitest02-prep/method/build-notes.txt`, line 1-4: "gitignored sdk inputs of
   the main tree linked into the worktree as symlinks"); its tosdump runs list `?? sdk/libc/build` and
   `?? sdk/libc/mintlib` as untracked entries of that worktree (`measurements/measurement-2026-11-19-pitest02-prep/smoke-ref/bios-r1/tosdump-run.txt`), i.e. hand-made
   symlinks — `cargo xtask worktree-setup` links only `references/*` and `sdk/apps/<app>/`
   (`tools/xtask/src/worktree_setup.rs`, `INPUT_DIRS`). A `build-libc.sh` run there (libc.a is a file, not linked, so
   the worktree had none) wrote `compile-commands.txt` and `obj/` **through the symlink into the main tree** and
   `libc.a` into the worktree. That run only compared the `.a` mtimes of the main tree (`main-sdk-libs-before.txt`),
   which stayed equal, so the overwritten build record went unnoticed. 2026-11-07 (38 / 0 / 0) predates it.
4. Why `__extenddftf2`: it is defined in `libc.a(arch__softfloat.o)` (and in the builtins); libc comes before the
   builtins on the `newtos-cc -lm` link line, so the long-double libm members get it from libc. With no libc member
   rebuilt, the x18 link of "the rebuilt members alone" has no definition. Not a separate defect.
5. Controlled repro in my worktree (clean build, below): with only the paths in `compile-commands.txt` rewritten to
   another tree (`sed`, restored afterwards, `cmp` equal), the test gives exactly the main-tree picture: rc 1, 137
   `no compile command` lines, `65 of 202 ... byte-identical`, `undefined symbol: __extenddftf2`.
6. Not the host clang: on the clean build with clang-2100.5.3.3 the test passes, `202 of 202 linked archive members
   byte-identical`; in the main tree the 65 libm/builtins members built by clang-2100.3.34.2 / -2100.4.1.1 are
   `identical but for the compiler identification`, `0 differ` (the SDK08 rule works).
7. The lead's observation (fresh worktree, `ldbl-host` and `rt-host` SKIP): by design — the test skips when
   `sdk/libm/libm.a` is not built (the archive check at the top of `ldbl-host.sh`); not a failure.

## Changes

- `sdk/libc/build-libc.sh`: before the first write, refuse (exit 1, a two-line error naming both paths) when
  `sdk/libc/build` or `sdk/libc/mintlib` resolves (physically, `cd -P`) anywhere other than this tree's
  `sdk/libc/<name>`, dangling links included. This is the path by which the record of another tree landed in the main
  tree; the script now stops instead of writing through.
- `sdk/libc/tests/ldbl-host.sh`: one extra line before the per-member loop: when `compile-commands.txt` holds no
  `-o <this tree>/sdk/libc/build/obj/` line, `FAIL: <file> is not this tree's build record (its objects go to
  <other>/libc/build/obj); rerun sdk/libc/build-libc.sh`, `fail=1`. Nothing else in the test changed: no check removed
  or weakened; it only names the cause once, before the 137 lines it produces.

The code at `main` needed no other fix. **The main tree itself stays broken until its `sdk/libc/libc.a` and
`sdk/libc/build/` are rebuilt together** (`sdk/libc/build-libc.sh` run in the main tree); I did not write there
(open point 1).

## Runs (all in the worktree, real output)

- Clean build at `b38312386` + this change: `sdk/compiler-rt/build-compiler-rt.sh` rc 0 (183502 bytes, "self-contained:
  no external references"), `sdk/libm/build-libm.sh` rc 0 ("undefined symbols in the final image (goal 0): 0"),
  `sdk/libc/build-libc.sh` rc 0 (`compiled OK=627 skipped=4 (of 631)`, `failures match libc/expected-failures.txt: 4
  today, 4 recorded, 0 new`, 1305970 bytes), `sdk/gemlib/build-gemlib.sh`, `sdk/libshare/build-libshare.sh`,
  `sdk/zview/build-zview.sh` rc 0. sha256: libc.a `5f23e21a702bd7742169388956feaaa4851342065fc997b9e7c2db8124708047`,
  libm.a `2d7380650dccf607e50e8b75db6e73a7d1afdf5a04a91e980c6ef0061da78972`, builtins
  `f94b7c6c6f8d59b32bd4abb94b01eb973b87f81aec814f1d0331a88842eb9223`.
- `ldbl-host.sh` on the clean build (before the change): rc 0, `1  ... undefined symbols: 0`, `2  rebuild parity: 202 of
  202 linked archive members byte-identical, 0 identical but for the compiler identification (.comment), 0 differ`,
  counter-check `-> differ (expected: differ)`, `3  -ffixed-x18 rebuild of the 202 members: 0 x18 instructions`, every
  oracle row `0 failed`.
- `ldbl-host.sh` with a foreign record, after the change: rc 1, second line `FAIL: .../sdk/libc/build/compile-commands.txt
  is not this tree's build record (its objects go to .../target-agents/agent-OTHER/wt/sdk/libc/build/obj); rerun
  sdk/libc/build-libc.sh`, then the 137 lines as before.
- Guard: `sdk/libc/build` replaced by a symlink to an empty scratch directory → rc 1, `error: .../sdk/libc/build
  resolves to .../othertree-build, not to .../sdk/libc/build;`, the scratch directory still empty (0 entries); a dangling
  link → rc 1, `resolves to a missing directory`. Real directory restored afterwards.
- `sdk/run-host-tests.sh` at this change on the clean build: `host tests: 38 passed, 0 failed, 0 skipped` (before
  libshare and zview were built: 36 / 0 / 2, the two skips `custom-font-host` and `libshare-host` naming their unbuilt
  trees — not caused by this change).
- `cargo xtask test` (full, at this change): rc 0, summed `test result:` lines 2656 passed, 0 failed, 7 ignored; no `SKIPPED` line.
- Builds: no Rust crate touched. `cargo xtask build --board qemu-virt` / `--board rpi4`: both rc 0, kernel compiled, `kernel8.img` written (only the pre-existing warnings, e.g. `Aespb` more private than `form_error`). Clippy: no Rust
  change, new warnings 0.

## Tester handoff

- No kernel, QEMU or real-Pi part; nothing is real-Pi-only.
- Clean tree at the commit (own worktree, `cargo xtask worktree-setup`, then the build scripts above, libm before
  libc): `sdk/run-host-tests.sh` → expect 38 / 0 / 0; `sdk/libc/tests/ldbl-host.sh` → rc 0, `202 of 202 ...
  byte-identical` (or `identical but for the compiler identification` for members of another clang).
- Foreign record: rewrite the tree path in `sdk/libc/build/compile-commands.txt` to another path (keep a copy) → rc 1
  with the new `is not this tree's build record` line first; restore the copy.
- Guard: a symlinked `sdk/libc/build` (or `sdk/libc/mintlib`) to a directory outside the tree → `build-libc.sh` exits 1
  and writes nothing there.
- `cargo xtask test` green.

## Proposed STATUS line

2026-12-18 SDK09: `ldbl-host` failed only in the main tree, whose `sdk/libc/build/` held the build record a worktree
build wrote through a hand-made symlink on 2026-11-19 (PITEST02 prep), not matching its `libc.a`; clean build 38 / 0 / 0
on clang-2100.5.3.3. `build-libc.sh` now refuses a build or mintlib directory outside its tree, `ldbl-host.sh` names a
foreign record; the main tree needs one `build-libc.sh` run.

## Open

1. The main tree's `sdk/libc/libc.a` + `sdk/libc/build/` must be rebuilt together (`sdk/libc/build-libc.sh` in the main
   tree, lead or owner; it rewrites the gitignored `libc.a` with the current clang) before `sdk/run-host-tests.sh`
   passes there. Acceptance "green at `main` on a clean build" holds without it.

## Out-of-scope observations

- The other SDK build scripts (`build-libm.sh`, `build-compiler-rt.sh`, `build-gemlib.sh`, the codec and app builds)
  also write through a hand-symlinked build directory; the PITEST02 prep linked all `sdk/*/build` dirs that way.
- The main tree's `sdk/libc/mintlib` was probably re-overlaid from that worktree's (afc2bb1c0) overlay the same way;
  a `MINTLIB_REFRESH=1` run of `build-libc.sh` in the main tree would make it certain.
