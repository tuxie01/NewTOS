# SDK09 — `ldbl-host` fails at `main`: the x18 test program does not link

Status: IMPLEMENTED (2026-12-18) | Priority: P2 | Commit: self | Missing: tester acceptance (clean-tree run of sdk/run-host-tests.sh, foreign-record and guard checks); main tree libc rebuild by the lead

Type: developer (SDK), then tester. Found by the tester during the FS08 acceptance (2026-12-17); a new finding at the
end of the queue.

## Facts

- `sdk/run-host-tests.sh` at `main` `b55a894aa` gave 37 passed, 1 failed, 0 skipped. `docs/STATUS.md` records
  38 / 0 / 0 (2026-11-07, A142).
- The failing test is `ldbl-host` (`sdk/libc/tests/ldbl-host.sh`), with the line "x18 test program does not link",
  undefined `__extenddftf2` from long-double libm members, and "no compile command for libc.a(...)" lines.
- Not checked: whether it fails at the commit the 38 / 0 / 0 was measured on, whether the main tree's gitignored
  `sdk/libc/build` is stale, and whether the host clang changed since (the same test failed once before after a clang
  update, TASK/SDK08.md).

## Work

1. Reproduce on a clean build at `main`; find when it started (host clang, stale build, or a commit).
2. Fix the cause; no test is loosened to pass.

## Acceptance

- `sdk/run-host-tests.sh` green at `main` on a clean build, the cause named with evidence in the receipt;
  `cargo xtask test` green.

## Observation (lead, 2026-12-18)

In a fresh worktree at `44ddc3517` (LIBC-TTY acceptance) `sdk/run-host-tests.sh` gave 33 / 0 / 5: `ldbl-host` and
`rt-host` were skipped because `libm.a` was not built there, not failed. The failure of 2026-12-17 ran in a tree with
a built `libm.a`; reproduce in both kinds of tree.
