# ZVIEW06 — receipt (developer, root cause only, 2026-12-20): double free in zView's GIF codec

Role: developer
Agent: developer-a8ddb3a640e53615b

Date 2026-12-20. Branch `zview06` from `main` @ `bb94c8c75`, in the harness worktree
`.claude/worktrees/agent-a8ddb3a640e53615b`. This run's isolation refuses git commands outside that
worktree, so `git worktree add` to `target-agents/agent-a8ddb3a640e53615b/wt` was not possible. The
worktree's `target/` is a symlink to `target-agents/agent-a8ddb3a640e53615b/target`, and all scratch
lives under that agent directory. Scope per HANDOVER: root cause only, no fix, no product-code change.
Line 3 of `TASK/ZVIEW06.md` is left `OPEN`: ADR-037 maps "cause established" to `OPEN`, and the fix
is not written. The lead decides the next state.

Evidence: `measurements/measurement-2026-12-20-zview06/RUNINFO.TXT` (runs, dumps, checks, sha256 of
every gitignored output).

## Result

**Reproduced 3/3** in QEMU raspi4b with memory protection on, using the reporter's three files from
#18 (comment of 2026-11-21). The files are originals: GIF87a, upper-case `.GIF` S3 object names, no
re-encode. sha256 values are in RUNINFO. The run used the zView build shipped in 0.7.1/0.7.2
(`GIF.NLD` sha256 `01af8fe8…`).

| Run | Image | Result |
|---|---|---|
| r1 | FROG.GIF (312x200) | Bus Error, "free memory, read", pc=1b97db8, addr=1db6d58, X0=addr+0x18, X30=1b97788 |
| r2 | ENLWFIS.GIF (164x123) | same pc/X30, addr=1db5fa8 |
| r3 | ENLWOFIS.GIF (164x120) | same pc/X30, addr=1db6570 |
| r4 | FROGH199.GIF (control: FROG with height 199) | no crash, picture shown, "312x199x8 \| 256 colors \| GIF" |
| r5 | FROG.GIF, `memprot=off` | no crash, no window, no alert (the reader_init-returns-FALSE path) |

**pc resolved.** The block at pc holds `GIF.NLD`. Its 57816-byte `.text` was found byte for byte in
physical memory at load base + 0x1000, which puts pc at VMA `0x1db8`, inside libshare `free()`
(link map `free` 0x1d84-0x2083). The instruction is `ldr x8, [x10, #-0x18]!`, then a compare with
VAL_ALLOC: `sdk/libshare/overlay/malloc.c:221-224@VAL_ALLOC`
(`r--; if (r->valid != VAL_ALLOC) return;`). `struct mem_chunk` is 24 bytes on LP64, so the read is
at X0 - 0x18. X30 = VMA `0x1788`, the return from the `bl free` at 0x1784. That call is
gifldg.c line 342, in `reader_init`'s `if( error)` exit. The line comes from recompiling gifldg.c with
`-g`: reader_init's bytes are identical to the shipped object, and with `-g0` the whole `.text` is
identical. The reporter's photos give the same VMAs: pc 1f7fdb8 - block 1f7e000 = 0x1db8, X30 →
0x1788.

**The read, upstream** (z-tools 04805b7, gifldg.c of the GIF plugin, no overlay):
1. All three files end their LZW stream one pixel early (EOI after width*height - 1 pixels). The
   pinned giflib 6.1.3 fails `DGifGetLine` on the **last row** with 113
   `D_GIF_ERR_EOF_TOO_SOON` (dgif_lib.c lines 892-898). The next `DGifGetRecordType` fails with 107.
   Host check: `measurements/measurement-2026-12-20-zview06/method/gifrows.c`.
2. gifldg.c lines 222-227 handle the error: `error = 1; free(img.image_buf[img.imagecount]); break;`.
   The pointer stays in `image_buf[]`. Line 246 still runs `img.imagecount++`.
3. Lines 331-347 free `image_buf[0..imagecount-1]`. At line 342 that frees the same buffer a **second
   time**.

**Why the address is free memory.** The first `free()` merged the chunk back. Because the whole sbrk
block was then free again, it called `ldg_Free (o)` (`sdk/libshare/overlay/malloc.c:304@ldg_Free`),
which is `Mfree` (`sdk/ldg/overlay/src/devel/ldgutil.c:214-215@ldg_Free`). The block had come from
`Mxalloc` (`sdk/libshare/overlay/sbrk.c:89@ldg_Malloc`,
`sdk/ldg/overlay/src/devel/ldgutil.c:179-181@Mxalloc`). NewTOS's `Mfree`
(`tos-api/src/bdos/mem/traps.rs:762@mfree`) withdraws the block's rights
(`tos-api/src/bdos/process/memprot.rs:397@on_freed`, called at
`tos-api/src/bdos/mem/traps.rs:793@on_freed`). Physical memory after the fault still holds what the
first free left: a VAL_BORDER chunk with ALLOC_SIZE = the whole block, the merged VAL_FREE
remainder, and at X0-0x18 a VAL_FREE header with size 0 and next 0. The allocator arithmetic
(header = base + sz - n, sz page-rounded to mintlib's 8 KiB) predicts the page offsets measured here
and on the reporter's Pi: 0xd58 (FROG), 0xfa8 (ENLWFIS: the reporter's 2044fa8/2014fa8) and 0x570
(ENLWOFIS).

## Verdict: which side carries the defect

**Upstream codec, hidden by a machine without memory protection.** There, the second `free()` reads
the stale VAL_FREE header and returns, and `reader_init` returns FALSE. That is the Milan's "zView
doesn't support this image format" (r5 shows the same path here; the alert itself is commented out
in this pin, see below).
- Not the port: no overlay touches `gifldg.c`. The libshare overlays change only the static block's
  alignment and sbrk's parameter type. LP64 changes the header size (24 vs 12 bytes), not the logic.
- Not NewTOS's LDG load or free path: the module runs byte-identical to the file, and withdrawing a
  freed block's rights is the memory-protection design.
- The files are slightly damaged (EOI one pixel early). That is the trigger. Papillon's "not quite
  correctly unpacked" says the same.
- th-otto/zview master `1cf03620ec35` (gif.c of the GIF plugin, read-only check, not kept) has the
  same pattern: free at line 278, `imagecount++` at line 299, `free_info` at line 396. Upstream has no fix to
  take.
- The same block has a second defect. The interlaced branch (lines 190-215) `break`s only the inner
  loop, so `decodecolormap` keeps writing into the freed buffer. These files do not reach it (they
  are non-interlaced).

## Fix options (for the owner; none applied)

| # | What | Effect on the reporter's files | Cost / risk |
|---|---|---|---|
| A | New app patch file for gifldg.c under `sdk/zview/overlay/` (GIF plugin path): after each of the four row-loop frees set `img.image_buf[img.imagecount] = NULL` and leave the frame loop (also the interlaced outer loop) | no Bus Error. `reader_init` returns FALSE, as on the Milan. On this pin zView then shows **nothing** (upstream winimg.c lines 998-1003: `// errshow( "", IMG_NO_VALID);` is commented out upstream) | small; same visible result as upstream on TOS |
| A+ | A plus re-enabling that alert in the existing `sdk/zview/overlay/zview/winimg.c` | no crash, zView's own "doesn't support this image format" alert, like the Milan | one more line in an existing patch file |
| B | A, plus treating `D_GIF_ERR_EOF_TOO_SOON` on the last row(s) as a short image: keep the decoded rows, leave the missing pixels as background | the three pictures display (like Papillon/Smurf/Vision) | behaviour change vs upstream zView; needs its own test |
| — | libshare `free()` hardening | cannot help: the header itself is unmapped | rejected |
| — | NewTOS keeps freed blocks mapped | weakens memory protection (Mfree rule) | rejected |

## Changes in this branch

No product code. Added only: `measurements/measurement-2026-12-20-zview06/` (RUNINFO, method scripts,
5 card manifests, serial logs, screendumps, checks/) and this receipt. The images are not committed,
and neither is r4's screendump (it shows the reporter's picture; its sha256 is in RUNINFO).

## Build / clippy / tests

- `cargo xtask build --board rpi4 --release`, `cargo xtask build --board rpi4`,
  `cargo xtask build --board qemu-virt`: all OK on `bb94c8c75` (unchanged tree; 93 pre-existing
  kernel warnings).
- clippy: no Rust file touched, so new warnings = 0 (baseline not re-measured).
- Host tests: none touched (`tos-api`/`tos-types`/`tools/xtask` unchanged), not run.

## Tester handoff

- Re-run `measurements/measurement-2026-12-20-zview06/method/runs.sh`. The reporter's three GIFs must
  be downloaded again (sha256 in RUNINFO) into `<agent dir>/card-in/` with `FROGH199.GIF` from
  `measurements/measurement-2026-12-20-zview06/method/mk-control.py`. Adjust the paths at the top of `measurements/measurement-2026-12-20-zview06/method/run.sh` to your agent directory.
- Expected: r1-r3 Bus Error at GIF.NLD VMA 0x1db8 (`measurements/measurement-2026-12-20-zview06/checks/module-at-pc.txt`); r4 shows the picture;
  r5 shows no crash and no window.
- Real Pi only: nothing new. The reporter's Pi photos already show the same VMAs.
- After a fix (option A/A+/B), these same runs are the acceptance cases. Add a pristine-sample
  regression (`C:\ZVIEW\SAMPLES\T.GIF`) so that "images zView showed before still show".

## Proposed `docs/STATUS.md` line

`2026-12-20 ZVIEW06 cause established: zView's GIF codec frees a frame buffer twice when the last row
of a slightly damaged GIF fails to decode (upstream gifldg.c lines 225, 246, 342). NewTOS unmaps the
Mfree'd block, so the second free faults; machines without memory protection hide it. Reproduced
3/3 with the reporter's files (measurements/measurement-2026-12-20-zview06). Fix option (app patch)
open for the owner.`

## Open / notes

- **Open (owner):** choose fix option A, A+ or B. With the ticket's acceptance as worded ("load or
  give zView's own error message"), option A alone does not pass on this pin: it shows no message.
  A+ or B is needed.
- Release 0.7 shipped a different `GIF.NLD` (sha256 `f06b5fc9…`, same size), which is not at hand.
  The photos match the 0.7.1/0.7.2 build exactly.
- The original report's "crash at exit" (0.6.1) was not examined (out of scope).

## Out-of-scope observations

- `sdk/zview/z-tools-04805b7` upstream: the interlaced error branch of `gifldg.c` writes into the
  freed frame buffer (see Verdict). A fix under option A should cover it too.
- `measurements/measurement-2026-12-20-zview06/method/find-module.py` prints a negative VMA for a module found but not containing pc (cosmetic,
  run-local script).
