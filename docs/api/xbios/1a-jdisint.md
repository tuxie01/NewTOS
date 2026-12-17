# `Jdisint` (XBIOS 0x1A)

> Spec for TASK/XBIOS16 (ADR-031 "OS hooks installed by programs", `docs/MEMORY.md`).
> Source: EmuTOS @ `1a7484ab`; the `d0` value read from the pinned build object and measured on the oracle
> (`measurements/measurement-2026-11-27-xbios16-probe/RUNINFO.TXT`, Part J).

> **Contract vs. reference** — see [`docs/COMPATIBILITY.md`](../../COMPATIBILITY.md), "OS hooks installed by
> programs". Contract: trap ID/ABI and the value in `d0`. Reference: the MFP registers themselves (no MFP on NewTOS,
> CLAUDE.md non-goals). Pair: [`1b-jenabint.md`](1b-jenabint.md), [`0d-mfpint.md`](0d-mfpint.md).

## EmuTOS source

- `references/emutos/bios/mfp.c:122-125` — `void jdisint(WORD num)` = `disable_mfp_interrupt(MFP_BASE, num)`.
- `references/emutos/bios/mfp.c:39-57` — `disable_mfp_interrupt`: `num &= 0x0F`; for `num >= 8`
  `mask = ~(1<<(num-8))`, `imra &= mask; iera &= mask; ipra = mask; isra = mask`; for `num < 8` the same on
  `imrb/ierb/iprb/isrb` with `mask = ~(1<<num)`. Interrupt numbers 0-7 are the B registers, 8-15 the A registers
  (same split as `Mfpint`, `0d-mfpint.md`).
- Slot `0x1A` of `xbios_vecs[]` (`bios/xbios.c:1317`), wrapper `xbios_1a` only under `DBG_XBIOS`
  (`bios/xbios.c:586-594`); the whole group is `#if CONF_WITH_MFP` (`bios/xbios.c:583`, `:611`; the make-512 profile has it,
  `0d-mfpint.md`).

## Trap interface

- **Trap 14**, function ID `0x1A`; m68k stack `+2 num` (WORD). Native (AArch64) ABI: ID in `x8`, `num` in `x0`;
  result in `x0`.
- The trap glue loads `d0` with the function number, upper word zero (`bios/vectors.S:1323-1324`: `moveq #0,d0;
  move.w (sp)+,d0`), then `jsr`s the slot.

## Return value (`d0`)

The C function is `void`; `d0` is what the compiled code leaves. **Read** from the pinned oracle build
(`m68k-atari-mint-objdump -dr references/emutos-oracle/1a7484ab/obj/mfp.o`, `_jdisint` at `0xfc`,
`_disable_mfp_interrupt` at `0x0`): the mask is computed as a WORD (`moveq #-2,d1; rolw d0,d1; movew d1,d0`, `0x12-0x16`
and `0x38-0x3c`), the last instructions are byte stores of that mask into IPR/ISR (`moveb d0,@(13)`, `@(17)`; A side
`@(11)`, `@(15)`) and `rts`; `jdisint` only calls it and returns. Hence

> `d0` = **`~(1 << (num & 7))` as a 16-bit value, zero-extended** (`0x0000FFxx`): `0x0000FFFE` for interrupt 0/8 …
> `0x0000FF7F` for 7/15. It is **not** the register contents after the call, and the A/B choice does not change it
> (only `num & 7` does).

Measured on the oracle, tt and falcontc alike, two runs each, byte-identical
(`measurements/measurement-2026-11-27-xbios16-probe/runs/compare.txt`):

| Case | Call | EmuTOS `d0` | Registers after (EmuTOS) |
|---|---|---|---|
| J02 | `Jdisint(5)` (timer C, IMRB) | `0x0000FFDF` | `ierb=imrb=0x40`, A side unchanged |
| J04 | `Jdisint(12)` (RS-232 receive, IMRA) | `0x0000FFEF` | `iera=imra=0x04`, B side unchanged |

Before the calls `iera=imra=0x14`, `ierb=imrb=0x60` (J01); after the re-enabling `Jenabint`s all four equal J01 (J06).
Only `num` 5 and 12 are measured; the other 14 values follow from the disassembly (**inferred**: the same instruction
sequence, only the rotate count differs).

## Side effects (EmuTOS)

Clears the interrupt's bit in IER and IMR, writes the mask to IPR and ISR (writing 0 clears pending/in-service, '1'
bits ignored, `bios/mfp.c:50-54`). It does not touch the vector table (`Mfpint` does).

## NewTOS implementation

Before TASK/XBIOS16 the catch-all arm of `tos-api/src/xbios/mod.rs@dispatch` answered the function number `0x1A`
(measured: J02/J04 `0x0000001A`). Not part of this spec's contract: the MFP does not exist (CLAUDE.md non-goals), no
handler is ever called (ADR-031).

**Implemented (XBIOS16 step 2):** arm `tos-api/src/xbios/mod.rs:140@JDISINT` →
`tos-api/src/xbios/mfp.rs:102@jdisint` → `:91@disable`, as required here. **Required (for the developer, step 2):** keep the image of the two mask bytes that `mfp.rs` already holds
(`tos-api/src/xbios/mfp.rs:44@IMR_AT_RUN`, `IMRA` high byte, `IMRB` low byte, seeded `0x1460` = measured J01 value),
add `disable(num)`: clear bit `num & 0x0F` in the image and answer `~(1 << (num & 7))` as `u16` zero-extended
(`0xFFDF`, `0xFFEF` for the measured cases). The image must then answer a following `Jenabint`/`Mfpint` as the oracle
does (`1b-jenabint.md`): J02 then J03 gives `0x60`, J04 then J05 gives `0x14`. No `[hook] warning`: nothing is
installed (**inferred**: ADR-031's warning is for installed handlers; the owner may decide otherwise).

## Open points

- Inferred: `d0` for `num` other than 5 and 12 (disassembly, not measured); no warning on `Jdisint` (ADR-031 reading).
- Not modelled by the image and not observable through `d0`: IER, IPR, ISR (EmuTOS keeps IER = IMR for the bits this
  group touches at run, J01).
- Out of scope: `tt_mfpint` (TT MFP, `bios/mfp.c:88-95`) has no XBIOS entry (`0d-mfpint.md`).
