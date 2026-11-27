# CLAUDE.md – NewTOS (TOS-API-compatible OS for AArch64)

<!-- This file is read automatically by Claude Code at the project root.
     It applies to all sub-crates unless overridden by a more specific CLAUDE.md. -->

## Project

**NewTOS** is a clean-room reimplementation of the Atari TOS API
(GEMDOS / BIOS / XBIOS / AES / VDI) as a native bare-metal OS for AArch64
(Raspberry Pi 4).

Goals:
- Native ARM64 OS, no emulation in the kernel core.
- Bit-exact TOS API compatibility (trap numbers, parameter ABI, error codes).
- Source-level portability for C programs written against TOS headers.
- Optional m68k userland emulator (later phase) for original Atari binaries.

Non-goals:
- Hardware-level Atari emulation (no Shifter, MFP, YM2149 in the kernel).
- Linux compatibility, POSIX compliance in the kernel, or any non-TOS API
  other than FreeMiNT-compatible extensions (e.g. `Ssystem`,
  `tos-api/src/gemdos/ssystem.rs`; ADR-027).
- x86 or x86_64 support — AArch64 only.

**Primary specification source:** EmuTOS source code, analyzed and extracted
into our own spec format during Phase 00. EmuTOS is the most accurate,
testable, complete reference for what TOS actually does. The extracted spec
lives in `docs/api/` and is what later phases implement against.

**Measured reference:** whether NewTOS behaves like EmuTOS is decided by
measurement against the pinned EmuTOS oracle — tosdump cases run in Hatari
and on NewTOS, compared with tosdiff (`docs/analysis/ORACLE.md`).

**Warning — two EmuTOS trees:** `references/emutos` is the pinned source,
but its *generated* files (`include/i18nconf.h`, `bios/ctables.h`) belong to
a `COUNTRY=us` build. Values of the oracle ROM (`COUNTRY=de`) are in the
oracle's own build tree `references/emutos-oracle/1a7484ab` (user 2026-10-30,
`docs/analysis/cook02-country-facts-2026-10-30.md`).

**The EmuTOS checkouts stay on the pin (owner 2026-11-11):** upstream EmuTOS
has moved past `1a7484ab`; `references/emutos` and `references/emutos-oracle/*`
must not leave it. Agents never fetch, pull, re-clone from upstream, checkout,
reset, clean, stash, `make` in or otherwise modify them (nor through a
worktree's symlink); reads stay allowed. A pin change is an owner decision
(`docs/analysis/ORACLE.md` §7). Builds run on a copy. A failing
`emutos_resolves_at_the_pin` is reported to the owner, never fixed in the checkout.
The trees are locked read-only at OS and git level by the owner (ORACLE.md §7,
*Pin lock*); agents may not undo the lock (`tools/hooks/pin-guard.sh`, TASK/TOOL50.md).

**FreeMiNT** (`references/freemint/`) is the sanctioned source for
FreeMiNT-compatible extensions and for kernel memory management (ADR-027).

**TOS 4 sources** (`references/tos4x`): a read-only comparison where a ticket
names it, never a specification; nothing is copied or quoted from it (ADR-034).

**MagiC and fVDI** (`references/magicmac`, `references/fvdi`): read-only comparisons for
raster technique where a ticket names them; EmuTOS stays the pixel spec (ADR-035). MagiC may
also be read for how a hosted TOS serves a call without the Atari hardware (ADR-035 amendment
2026-11-27). Raster kernels may use NEON under ADR-036.

**Secondary references** (used to cross-check the EmuTOS extraction):
Atari Compendium, Atari Profibuch, TOS Release Notes, Atari ST Internals.
None of them is in `references/` (see `references/README.md`).

Companion documents (read in this order at session start):
- `docs/SOURCE-ANALYSIS-PROTOCOL.md` — **mandatory protocol** for extracting
  the TOS API spec from EmuTOS source
- `docs/MEMORY.md` — project memory: ADRs with rationale, learned quirks,
  rejected alternatives, hard-won bug solutions
- `docs/REQUIREMENTS.md` — functional and non-functional requirements
- `docs/COMPATIBILITY.md` — **the compatibility contract**: what must match
  TOS exactly (syscalls, variables, structs, error codes) vs. what NewTOS
  is free to implement better. The measuring stick for "port vs. reimplement"
- `docs/ARCHITECTURE.md` — layer diagram, module boundaries, ABI rules
- `docs/STATUS.md` — current implementation state, open issues
- `docs/analysis/ORACLE.md` — the pinned EmuTOS oracle (commit, ROM, Hatari)
- `docs/DEVIATIONS.md` — known differences to EmuTOS, by trigger: the first look when a
  program misbehaves. A difference found and not fixed adds a row; its fix removes it
- `docs/api/` — **the extracted TOS API specification** (produced in Phase 00)
- `TASK/` — tickets, the unit of work: `<ID>.md` plus its receipt
- `phases/` — phase-by-phase implementation guidelines (PHASE-00 …
  PHASE-16; finished phases are history)

**Precedence when these disagree:** ADR (`docs/MEMORY.md`) > `CLAUDE.md` >
`docs/STATUS.md` > memory (the auto-memory and session notes). A memory that
contradicts an ADR is wrong and gets fixed; an ADR changes only by a new or
amended ADR. `docs/archive/` and dated snapshots rank nowhere — they are history.

---

## CRITICAL RULES — read before every task

### 1. EmuTOS source is the TOS specification.

**The TOS API specification used by NewTOS is extracted from the EmuTOS
source code, function by function, in Phase 00.** This extraction lives
in `docs/api/` and is the authoritative reference for every later phase.

For any TOS API work:

- Implement against the extracted spec in `docs/api/`. If the spec entry is
  missing, incomplete or incorrect, fix the spec first from the EmuTOS
  source per `docs/SOURCE-ANALYSIS-PROTOCOL.md` (cite `file:line`), then
  implement.
- Reading source gives hypotheses; equality with EmuTOS is established only
  by measurement against the oracle (`docs/analysis/ORACLE.md`).

Compendium and Profibuch are **cross-references**, not primary sources.
EmuTOS code is what TOS actually does; documentation is approximate.

For hardware (RPi4 / AArch64), the BCM2711 datasheet and ARM ARM are
primary; see `SOURCE-ANALYSIS-PROTOCOL.md` Track B.

Writing code or specs from memory of "what TOS does" or "how ARM works"
is forbidden. The TOS API has a working reference implementation
(EmuTOS); the BCM2711 has a datasheet. There is no excuse to guess.

### 2. No stubs, ever.

A "stub" is a function that returns a hardcoded value, ignores its arguments,
or contains `todo!()` / `unimplemented!()` to make the build pass.

**Forbidden:**
```rust
pub fn fopen(_path: *const u8, _mode: u16) -> i32 {
    0  // stub – fix later
}
```

**Required when a function cannot be implemented yet:**
1. Stop work on the current task.
2. Document the missing dependency in `docs/STATUS.md` under "Blocked".
3. Ask the user whether to proceed with a different task or implement the dependency first.

`todo!()` is acceptable **only** in test scaffolding that is gated behind
`#[cfg(test)]` and never reachable in a release build.

### 3. STOP on uncertainty.

If you are unsure about:
- The TOS API semantics of a syscall
- The m68k ABI mapping for a parameter
- Whether existing code already implements something
- Which architectural layer a piece of code belongs in
- A hardware register address or bit layout for the BCM2711

→ **STOP and ask.** Do not guess. Do not invent values. Do not "make it look reasonable".

The TOS API is finite, fully documented, and bit-exact. There is no need to guess.

### 4. Debug depth limit.

When debugging a failure, you have **three attempts** to fix it. After the third
unsuccessful attempt:

1. Stop modifying code.
2. Write a brief diagnosis: what you tried, what you observed, what you suspect.
3. Hand the diagnosis to the user.

Do not enter loops of "let me try one more thing". Do not start refactoring
unrelated code. Do not delete failing tests.

### 5. Spec before code.

For any TOS API function, the specification in `docs/api/` (per-function
files such as `docs/api/gemdos/console/01-cconin.md`, or a group file) must exist
**before** implementation begins. The spec is produced via the source analysis
protocol (Rule 1), not from memory.

If the spec is missing:

1. Stop.
2. Read EmuTOS source for that function.
3. Read Compendium / Profibuch entries.
4. Draft the spec entry.
5. Get spec approval from the user.
6. Then implement.

### 6. No invented hardware.

Hardware register addresses, bit layouts, peripheral behavior, and BCM2711
quirks are sourced **only** from the hierarchy defined in
`docs/SOURCE-ANALYSIS-PROTOCOL.md` Track B.

Citing "I think this is how it works on ARM" is not acceptable.
Linux source code is a cross-reference, not an authority.

---

## Language & Communication

- Respond in **German** for design discussions, explanations, and decisions;
  reports to the user in chat stay German.
- **Everything in the repository is English** (owner decision 2026-11-10):
  code, identifiers, comments, commit messages, doc-comments, tickets,
  status lines, receipts, ADRs, `docs/STATUS.md` and all other docs, new and
  existing. German text found in a file you touch is translated to English
  in the same commit. Untouched files are not mass-translated in one go:
  translate when touched. Keep line anchors valid (the pre-commit doc-check
  catches shifted cites). Exception: immutable evidence — nothing under
  `measurements/**` (RUNINFO, logs, dumps) is ever edited.
  A commit whose only change to a file is anchor line numbers rewritten by
  `cargo xtask doc-check --fix-anchors` does not count as touching it: no
  translation required (owner 2026-11-11; the tool is TASK/TOOL49.md).
  Likewise a commit whose only change to a ticket file is made by
  `cargo xtask migrate` (new line 3, the `Migrated …` line, the quoted old
  line 3): the new lines are English, the old line 3 stays verbatim as a
  quote; translation happens when someone works on the ticket's content
  (owner 2026-11-11; ADR-037 addendum (b), TASK/TOOL54.md).
- File names and paths: **English**, lowercase, hyphenated. Exceptions: the
  upper-case top-level docs (`docs/STATUS.md`, `docs/analysis/ORACLE.md`, …),
  ticket files and receipts (`TASK/<ID>.md`, `<ID>-STATUS-DONE.MD`),
  `RUNINFO.TXT`, and TOS-side names (`NEWDESK.INF`, `*.NAP`).
- Be direct. No filler. No "great question!". No re-explaining what was just said.

---

## Tech Stack (non-negotiable)

- **Rust nightly** — required for the unstable cargo feature
  `per-package-target` (`kernel/Cargo.toml`). Pinned in `rust-toolchain.toml`,
  which also states the update policy. Naked functions and the inline asm in
  use are stable. Do not suggest stable until `per-package-target` stabilizes.
- **`#![no_std]`** — kernel and userland runtime. No `std`.
- **`alloc`** — yes, but only after the kernel allocator is up.
- **Cargo workspaces** — the kernel workspace (kernel, tos-api, tos-types,
  tools/xtask) with sub-crates per architectural layer, and `programs/` as a
  separate workspace for native EL0 programs (excluded from the root one).
- **MMIO** — register addresses as constants behind `mmio_va()` in
  `kernel::drivers` (the planned `cortex-a` / `tock-registers` crates were
  never adopted).
- **`spin`** or hand-rolled — no `parking_lot`, no `std::sync` primitives.
- **QEMU `raspi4b`** (`--board rpi4`) as primary test target; `aarch64-virt`
  where USB input is needed. Real RPi4 is the acceptance gate.
- **GDB** for debugging via QEMU's gdbstub.

Do **not** suggest, for the kernel and tos-api:
- C, C++, or any language that is not Rust or AArch64 assembly
- Linux kernel APIs, POSIX, libc

(The SDK is different: it ports real Atari C libraries — mintlib, gemlib,
cflib — for applications; ADR-019.)

Do **not** suggest anywhere:
- `std`, `tokio`, `async-std`, or any heap-using crate before allocator is up
- Bootloaders other than the RPi firmware's `kernel8.img` mechanism (stage 1)
- `crossbeam`, `parking_lot`, `lazy_static` — use `OnceCell` or `spin`
- x86 or x86_64 build targets
- `bindgen` to wrap EmuTOS C code — we are doing a clean reimplementation

### Required host tools

Pinned in `tools/oracle/oracle.env` (provenance: `docs/analysis/ORACLE.md` §1).

- **GNU cflow 1.8** (`brew install cflow`, `/opt/homebrew/bin/cflow`):
  `tools/deps/gen-deps.py` (the EmuTOS dependency graph) stops when it is
  missing or reports another version, no fallback. Recorded as
  `host_cflow` in every image manifest (`tools/sd-manifest.sh`; TOOL39).
- The m68k cross toolchain, Hatari and the oracle ROM: `docs/analysis/ORACLE.md`
  §1 (checks of the other tools: TASK/TOOL01, parked).

---

## Source Tree Conventions

```
PiRusTOS/
├── CLAUDE.md                    # this file
├── Cargo.toml                   # workspace: kernel, tos-api, tos-types, tools/xtask
├── kernel/                      # crate: bare-metal kernel (arch/aarch64, drivers/bcm2711,
│                                #   hal, bios, selftest_*.rs)
├── tos-api/                     # crate: TOS syscall layer (gemdos, bdos, bios, xbios,
│   ├── src/                     #   aes, vdi, trap.rs = trap dispatcher)
│   └── tests/                   # host-side integration tests
├── tos-types/                   # crate: shared types (MD, BASEPAGE, AES/GEMDOS structs,
│                                #   error codes)
├── programs/                    # separate workspace: native EL0 programs — desktop/
│                                #   (EmuDESK rebuild, ADR-026), newdesk/, newtos-gem/, hello-gem/
├── tools/                       # host tools: xtask, make-sd-image.sh, trace/probe scripts
├── sdk/                         # app toolchain: libc, gemlib, cflib, crt0, overlays/, apps/
├── tosdump/                     # TOS reference dumper (cases/, reference/, deploy-*)
├── boot/rpi4/                   # config.txt for the boot partition
├── keyboards/                   # keyboard layout sources (.kbd)
├── docs/
│   ├── STATUS.md, MEMORY.md, REQUIREMENTS.md, ARCHITECTURE.md, COMPATIBILITY.md, …
│   ├── api/                     # extracted TOS API spec, one dir/file per group
│   ├── analysis/                # dated analyses and design notes (<topic>-YYYY-MM-DD.md)
│   ├── hardware/, sdk/, benchmarks/, presentation/ (slide decks + images)
│   ├── archive/                 # history moved out of STATUS.md etc. — never evidence
├── phases/                      # PHASE-XX-*.md implementation guidelines
├── TASK/                        # tickets: <ID>.md + <ID>-STATUS-DONE.MD / -STATUS-UNFINISHED.MD
│                                #   (also -STATUS-BLOCKED.MD, -PLAN-STATUS-DONE.MD, …)
├── measurements/                # evidence runs, one dir per run (see below)
└── references/                  # gitignored external sources (EmuTOS checkout, …);
                                 #   only references/README.md is tracked
```

Local, gitignored, never committed: `target/`, `Applications/`, `hardware/`,
`sd-card-backup-*/`.

**Placement rules:**

- **Nothing new in the repository root.** A new file belongs in one of the
  directories above; if none fits, ask.
- **Measurement / evidence runs** go to
  `measurements/measurement-YYYY-MM-DD-<ticket-ids>/` (lowercase ticket IDs,
  joined by `-`). Typical content: `RUNINFO.TXT` (what, why, how, result),
  `<run>/method/` (scripts, patches, action files), `<run>/serial/`,
  `<run>/screendumps/`.
  Per-run SD images and kernel binaries are gitignored; record their sha256.
  A run copies the `<image>.manifest` of every image it boots (built by
  `tools/make-sd-image.sh` or `tools/mkcard.sh`, both through
  `tools/sd-manifest.sh`) into the run directory; `RUNINFO.TXT` cites it and
  quotes its `optional_missing` lines verbatim (`none` included). Every
  `RUNINFO.TXT` also names the host clang (`host_clang` line of the manifest,
  or `clang --version` line 1 for a run without an image) until TASK/TOOL28
  writes it automatically (user 2026-10-30). New runs
  call `tools/mkcard.sh` and keep only that call in the run's method/ dir, not a copy.
  A run that writes to a booted image also records its sha256 after the run.
- **Runs are immutable once committed.** Never edit files inside an existing
  run directory — several carry sha256 manifests over their own files. A
  correction is a new run or a note in the ticket.
- Cite runs from tickets/docs/code repo-relative:
  `measurements/measurement-…/RUNINFO.TXT`.
- **`docs/archive/` is history, never evidence.** Archived text records what
  was believed or done at the time; cite code, measurement runs, the oracle
  or a live doc instead.
- **Dated snapshots (`docs/**/<topic>-YYYY-MM-DD.md`) are the same:
  historical, not authoritative.** They record an analysis as of its date.
  Undated docs (`docs/analysis/ORACLE.md`, `docs/api/`, …) are live and must
  stay correct.
- **Scratch** (temporary images, scratch kernels, probes) goes to
  `$CLAUDE_JOB_DIR/tmp` or the session scratchpad, never the repo or shared `/tmp`.
  Both lie on the small system disk: **test clones and cargo target dirs** of a
  worker go to `target-agents/agent-<id>/` in the main repo (gitignored, data
  volume), the directory the SubagentStart hook names in the worker's context.
  It survives the worker's stops; `cargo xtask accept <ID>` and
  `cargo xtask land <branch> -F <msg>` (squash merge plus commit) delete the
  directories of the agents the ticket's receipts record, the SessionStart hook
  those whose last stop is 72 h old, `cargo xtask scratch-clean` any by hand.
  So the run's `RUNINFO.TXT` records the clone's path, size and the sha256 of
  every cited gitignored output first. `tools/hooks/scratch-guard.sh` blocks a
  clone or a target dir in the scratchpad; SessionStart warns when the
  `target-agents` directory exceeds 20 GiB (`tools/hooks/agent-scratch.sh`; TOOL46).
- `cargo xtask build --board rpi4 [--release]` writes `kernel8.img` beside
  the kernel ELF, `target/aarch64-unknown-none-softfloat/<debug|release>/kernel8.img`,
  and prints that path as its last line (TOOL10); nothing is built into the
  root. Use `--release` for the card.

---

## Naming Conventions

- **TOS API functions**: lowercase Rust name matching Compendium spelling.
  `Fopen` → `pub fn fopen(...)`. Trap dispatch table maps function-IDs to these.
- **TOS error codes**: `pub const E_OK: i32 = 0; pub const EFILNF: i32 = -33;` etc.
  Defined in `tos-types::error`. Match Compendium values exactly.
- **Hardware registers**: one module per peripheral in `kernel::drivers::bcm2711`;
  inside it the base address is `<PERIPHERAL>_BASE` (`UART0_BASE`,
  `EMMC2_BASE`, `MBOX_BASE`), registers carry their datasheet name without
  prefix (`CMDTM`, `GPFSEL1`, `MBOX0_READ`), bit fields are `<REG>_<FIELD>`
  (`FR_TXFF`, `CR_UARTEN`). `pm.rs` predates this and keeps its
  `BCM2711_PM_*` names; no renames.
- **Trap numbers**: named, not magic numbers — the dispatcher decodes them into
  `TrapClass` (`Gemdos` = 1, `Gem` = 2, `Bios` = 13, `Xbios` = 14) in
  `tos-api/src/trap.rs`.

---

## Before Suggesting Code

1. **Have you completed the source analysis per `SOURCE-ANALYSIS-PROTOCOL.md`?**
   No → STOP and do that first. Yes → continue.
2. Read the **ticket** in `TASK/` you are working on. Work outside the ticket
   list requires explicit user approval.
3. Read the **TOS API spec** for the function in `docs/api/`. If missing → see Rule 5.
4. Check `docs/MEMORY.md` for related ADRs and learned-the-hard-way knowledge.
5. Check `docs/STATUS.md` for related work in progress and open issues.
6. Reference the ticket ID, and any spec section or ADR, in commit messages
   (e.g., `fix(desk): … (DESK43 U8b)`).

---

## Team

The main session is the **lead** (`.claude/agents/lead.md`); the workers are
`researcher`, `developer`, `tester` and `auditor` (briefs in the same
directory). The lead hands one ticket to one worker with a `HANDOVER` block
and acts on the worker's `<ROLE>-STATUS` block; both formats are defined in
the briefs, and a worker's details go into its receipt, run directory or
report, not into chat. `tools/hooks/role-guard.sh` holds each role to the
files its brief allows (Write/Edit only; a file written by a Bash command is
not seen). A session without an agent name counts as the lead.

---

## Commit Discipline

- Conventional Commits: `feat:`, `fix:`, `refactor:`, `docs:`, `test:`, `chore:`.
- Scope is the crate or subsystem: `feat(gemdos): ...`, `fix(mmu): ...`.
- Subject line ≤ 72 chars, imperative mood, English.
- Body explains **why**, not **what**. The diff shows the what.
- Reference ticket IDs: `(A118)`, `(DESK43 U8b)`.
- Never commit broken builds. Never commit failing tests without `#[ignore]` + reason.
- History was rewritten on 2026-10-19 (`git filter-repo`). A commit hash quoted
  in TASK/, docs/ or measurements/ before that date is an **old** hash:
  translate it with `tools/oldhash.sh <prefix>` (map: `docs/commit-map.txt`)
  and cite the current hash in new text.
- **Keep `docs/STATUS.md` in lockstep — required, after every feature, not only
  at phase ends.** For each landed extension: update the current-state section
  if it changed **and** add a dated entry at the top of *Recent Decisions*
  (newest first; what + why + the commit hashes), in the **same** work unit —
  not "later". *Recent Decisions* holds at most 10 entries: move the oldest to
  the log in `docs/archive/` in the same commit. `docs/STATUS.md` and its
  archive are edited by the lead only (owner 2026-11-11); a worker proposes
  its line in its receipt. No `git stash` in the shared main tree.
- After editing docs, run `cargo xtask doc-check <files you edited>`: every
  path, `file:line` and `ADR-NNN` cite in them must resolve.
  `CLAUDE.md`, `docs/STATUS.md` and `docs/MEMORY.md` are always clean.
  Plain `cargo xtask doc-check` checks all of `docs/` except `docs/archive/`
  and dated snapshots, and still reports the old backlog (2026-10-27: 752
  failures, mostly undated `docs/analysis/`, `docs/INVENTORY.md` and
  `docs/hardware/`; `docs/api/` and `docs/sdk/` are clean).
- A checked-in pre-commit hook (`tools/git-hooks/pre-commit`, installed once
  with `cargo xtask install-hooks`, which sets `core.hooksPath`) runs two
  checks on what the commit records (the index, not the working tree):
  `cargo xtask doc-check --staged` on the staged docs, and for a commit that
  stages code, on every doc citing the changed files (TASK/TOOL29.md); and
  `cargo xtask deps --check-mapping --staged` on every row of
  `docs/analysis/deps/mapping.tsv` against the staged `edges.tsv`, NewTOS
  files and ADR lines, when the commit stages `docs/MEMORY.md`,
  `mapping.tsv`, `edges.tsv` or a file `mapping.tsv` names (TASK/TOOL40.md).
  Each rejects the commit only for errors the commit introduces; the legacy
  backlog (TASK/SPEC03.md) never blocks. A commit that edits a `mapping.tsv`
  row owns it: any error on that row blocks, even one present at `HEAD` and
  even for a note-only edit (owner 2026-11-11). Agents must
  not bypass it: `tools/hooks/no-verify-guard.sh` blocks the bypass flags,
  any `core.hooksPath` other than `tools/git-hooks`, and in the main repo the
  plumbing that makes or moves a branch commit without `git commit`
  (`commit-tree`, `update-ref` on branches, `hash-object -t commit`,
  `fast-import`, `replace`, `symbolic-ref`, `filter-branch`/`filter-repo`) and
  any non-squash `git merge` into `main` (TASK/TOOL42.md); in a scratch clone
  plumbing stays allowed. A pattern guard is never complete (`fetch` + `reset`,
  `rebase`, scripts are not seen; owner 2026-11-11): the backstop is TASK/TOOL43.md.
- **Ticket states (ADR-037).** Line 3 of `TASK/<ID>.md` is the ticket's
  state; `cargo xtask status-check` validates it, `cargo xtask report` counts
  (its gap groups are machine rules, not the inventory's C1-C6). Roles: the
  **developer** sets `IMPLEMENTED (date) | Priority | Commit: self | Missing:
  ...` in the same `fix`/`feat` commit that names the id, and records
  `Role: developer` and `Agent: <name>` in the header of the receipt (before
  its first `## `). The **tester** accepts only with `cargo xtask accept <ID>
  --commit <hash> --result PASS|FAIL [--note ...] --agent <name>`, which
  commits by itself (nothing else staged) and refuses the developer's own
  agent. The **lead** closes nothing; after an owner decision `cargo xtask
  set-status <ID> PARKED|OBSOLETE|ACCEPTED|OPEN` with the required fields, then
  commits. Legacy violations are recorded in `tools/xtask/ticket-baseline.tsv`,
  which only shrinks (`status-check --prune-baseline`).
- The ticket checks in `pre-commit` (`status-check --staged --new-only`) and
  `commit-msg` (the `fix`/`feat` subject and every id it names) run only with
  `git config newtos.ticketChecks true`: switched on 2026-11-11 (owner,
  ADR-037 point 14). Ids count from the subject line only, never the body.
- Every worker that writes tracked files works in its own git worktree on
  its own branch under `target-agents/agent-<id>/wt` (owner 2026-11-12):
  the developer on `<ticket id>`, the researcher on `spec-<ticket id>`, the
  auditor on `audit-<scope>`. In the main tree only the tester commits (its
  run directory, then `accept`) and the lead (`TASK/`, `docs/STATUS.md`,
  ADRs). Order per ticket: the developer commits on its branch; the tester
  tests that commit in its own detached worktree and commits its run
  directory; the lead lands the branch; the tester accepts the landed
  commit. So the main tree's hooks (`tools/git-hooks/**`) change only by a
  tested, landed branch (owner 2026-11-11).
  A worktree branch never fast-forwards into `main`: it lands with
  `cargo xtask land <branch> -F <msg>` (a squash merge and a normal commit
  in the main tree, one commit per ticket, so main's stable hooks check it;
  owner 2026-11-11). Agents cannot run `git merge --squash` into `main`
  (`tools/hooks/no-verify-guard.sh`, TASK/TOOL50.md).
- A writing xtask command runs only from inside the repository its binary
  was built for; started by path from another one it refuses and names
  both (TASK/TOOL52.md).
- A fresh git worktree first runs `cargo xtask worktree-setup`: it links
  the main tree's gitignored inputs (`references/*`, `sdk/apps/<app>/`)
  into it, so `cargo xtask test` runs the main tree's set (`--check` lists
  what is missing; TASK/TOOL44.md).
- A line cite into NewTOS code (git-tracked files under `kernel/`, `tos-api/`,
  `tos-types/`, `programs/`, `tools/`, `tosdump/`, `sdk/`, `boot/`,
  `keyboards/`) carries a symbol anchor, `<path>:<line>@<symbol>`: doc-check
  fails it unless the symbol stands within ±5 lines of the cited line (range:
  `a-5`…`b+5`; a comma list: every part) and names the nearest line where it
  does. doc-check requires the anchor on every line new since `HEAD`, so run
  it **before** committing (`--base <rev>` checks a commit afterwards); older
  unanchored cites are counted and fixed when their line is touched.
  EmuTOS/FreeMiNT cites stay line-based (pinned); an anchor there is checked
  too.

---

## Testing

- Unit tests in-crate, `#[cfg(test)]`, runnable on host where logic permits.
- Host tests: `cargo xtask test` (tos-api, tos-types, xtask) after every
  change; `cargo xtask test --fast` (no doctests) only for quick intermediate
  steps. Both take seconds to a few minutes only when cargo runs from an app
  with the Developer Tools exemption (Privacy & Security → Developer Tools;
  today Terminal only). VS Code, ssh and launchd/cron are not covered: there
  every newly linked test binary waits 12–80 s at its first start, a full run
  about 2 h — so no nightly launchd runs until that is solved
  (`measurements/measurement-2026-10-28-tool04/RUNINFO.TXT`, TOOL04).
- Integration runs in QEMU via `cargo xtask run --board rpi4|qemu-virt`
  (qemu-virt opens its display window by default: keyboard and mouse are the
  window's USB devices, the terminal is the serial line = AUX; `--headless`
  runs without a display; XBIOS15), driven by the scripts in the run's
  `measurements/*/method/`.
- Conformance with EmuTOS: tosdump cases against the oracle
  (`docs/analysis/ORACLE.md`).
- A tosdump case table on NewTOS: `cargo xtask tosdump <dumper> <table.tsv>
  --out <run dir> [--reference <BIN>]…` (`--tree`, `--disk`, `--bootargs`,
  `--features bios-arg-trace`; TOOL09, V68) — one call builds, boots QEMU
  raspi4b and compares; no per-run scripts.
- Debug features (cargo features, off by default): with the feature off,
  the kernel's code and data bytes equal the build without the change,
  except the line/column fields of `core::panic::Location` records (user
  2026-10-28). Checked by an xtask command (TOOL13), not explained by hand.
- A fix for a finding measured only by probe (verdict MEASURED, no tosdiff
  case yet) may use the probe as its acceptance case if the probe is
  committed as a permanent test (under `tosdump/`, not only in
  `measurements/`), runs on both sides against the pinned oracle, and comes
  with the input trace (`bios-arg-trace` on NewTOS). Each such fix gets a
  follow-up ticket that moves the case to tosdiff (user 2026-10-28).
- Before a fix from an audit ticket starts, the lead localizes it:
  `cargo xtask deps <fn> --down` plus `docs/analysis/deps/mapping.tsv` give
  the NewTOS function; that function and the `--up` retest set go into the
  ticket before the developer begins (user 2026-10-28; the audit findings
  were NOT LOCALIZED while the graph had gaps, closed by TOOL12).
  Ratchet: every fix adds the `mapping.tsv` rows for the functions it
  touches. A retest set is complete only if its `--up` set has no
  `unmapped` entry in the touched layers; otherwise the ticket lists them
  (`no counterpart by design` needs a reason: an ADR or hardware; TOOL17).
- Tests that read gitignored inputs (`references/…`, `sdk/apps/<app>/`) fail
  when they are absent; only with `NEWTOS_CI=1` (exactly `1`, for a machine
  without them, e.g. the TOOL43 runner) they print `SKIPPED <test>: <input>
  absent (NEWTOS_CI=1)` and pass, and `cargo xtask test` lists them at the
  end. New such tests call `test_inputs::require_paths` (TASK/TOOL47.md).
- Hardware tests on RPi4 are manual, documented in `docs/HW-TEST-LOG.md`.
- Every TOS API function gets at least one test that verifies the documented
  return value for documented input, and one that verifies the documented
  error code for documented error input.

---

## What to do when you don't know

In order:

1. Re-read `docs/SOURCE-ANALYSIS-PROTOCOL.md`. Did you follow it?
2. Read the ticket, and the phase document if the ticket names one.
3. Read the relevant `docs/api/*.md` entry.
4. Consult the primary sources per Track A or Track B.
5. Consult the secondary sources.
6. **Ask the user.** Do not guess. Do not synthesize from "what seems reasonable".