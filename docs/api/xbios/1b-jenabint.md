# `Jenabint` (XBIOS 0x1B)

> Spec for TASK/XBIOS16 (ADR-031, `docs/MEMORY.md`). Source: EmuTOS @ `1a7484ab`; `d0` read from the pinned build
> object and measured on the oracle (`measurements/measurement-2026-11-27-xbios16-probe/RUNINFO.TXT`, Part J).

> **Contract vs. reference** — see [`docs/COMPATIBILITY.md`](../../COMPATIBILITY.md), "OS hooks installed by
> programs". Contract: trap ID/ABI and the value in `d0`. Reference: the MFP registers (no MFP on NewTOS). Pair:
> [`1a-jdisint.md`](1a-jdisint.md), [`0d-mfpint.md`](0d-mfpint.md).

## EmuTOS source

- `references/emutos/bios/mfp.c:127-130` — `void jenabint(WORD num)` = `enable_mfp_interrupt(MFP_BASE, num)`.
- `references/emutos/bios/mfp.c:59-72` — `enable_mfp_interrupt`: `num &= 0x0F`; `num >= 8`: `mask = 1<<(num-8);
  iera |= mask; imra |= mask`; else `mask = 1<<num; ierb |= mask; imrb |= mask`.
- Slot `0x1B` of `xbios_vecs[]` (`bios/xbios.c:1318`), `#if CONF_WITH_MFP` (`bios/xbios.c:583`, `:611`).
- `Mfpint` tail-jumps to the same code (`0d-mfpint.md`); `mfpint` itself is `jdisint(num); vector store; jenabint(num)`
  (`bios/mfp.c:114-120`).

## Trap interface

- **Trap 14**, function ID `0x1B`; m68k stack `+2 num` (WORD). Native ABI: ID `x8`, `num` `x0`; result `x0`. The trap
  glue pre-loads `d0` with the function number (`bios/vectors.S:1323-1324`).

## Return value (`d0`)

`void` in C; `d0` is what the compiled code leaves. **Read** from the pinned oracle build (`obj/mfp.o`, `_jenabint` at
`0x10c`): `d0.w = 1 << (num & 7)`, then `moveb IER,d1; orb d0,d1; moveb d1,IER; moveb IMR,d1; orb d1,d0; moveb d0,IMR;
rts` (B side `$fffa09`/`$fffa15`, A side `$fffa07`/`$fffa13`, `0x120-0x134`, `0x13e-0x152`). So

> `d0` = **the interrupt mask register (IMRB for 0-7, IMRA for 8-15) after the call, zero-extended** (`0x000000xx`).

Measured, tt and falcontc, byte-identical (`measurements/measurement-2026-11-27-xbios16-probe/runs/compare.txt`):

| Case | Call (after the preceding `Jdisint`) | EmuTOS `d0` | Registers after |
|---|---|---|---|
| J03 | `Jenabint(5)` | `0x00000060` | `ierb=imrb=0x60` (back) |
| J05 | `Jenabint(12)` | `0x00000014` | `iera=imra=0x14` (back) |

The values equal the `Mfpint` returns M02/M04 (`0d-mfpint.md`), as the disassembly predicts (same tail).

## Side effects (EmuTOS)

Sets the interrupt's bit in IER and IMR. No vector write, no clearing of IPR/ISR.

## NewTOS implementation

Before TASK/XBIOS16 the catch-all of `tos-api/src/xbios/mod.rs@dispatch` answered `0x1B` (measured `0x0000001B`).
**Implemented (XBIOS16 step 2):** arm `tos-api/src/xbios/mod.rs:141@JENABINT` → `tos-api/src/xbios/mfp.rs:111@jenabint`
→ `:56@enable`, as required below.

**Required (developer, step 2):** the existing `enable(num)` (`tos-api/src/xbios/mfp.rs@enable`) is exactly this
return: set bit `num & 0x0F` in the image, answer the byte of the register it lives in, zero-extended. Add the arm
`0x1B => enable(num & 0x0F)` with `num` from `x0` as WORD. The image makes the sequence cases follow: after
`Jdisint(5)` the image has IMRB `0x40`, `Jenabint(5)` answers `0x60`; after `Jdisint(12)`, `Jenabint(12)` answers `0x14`.
No `[hook] warning` (nothing installed; inferred, as `1a-jdisint.md`).

## Open points

- Inferred: values other than 5 and 12 (disassembly only); no warning on `Jenabint`.
- Not modelled: IER (set together with IMR on EmuTOS at the measured state, J01).
