# SND06 — Sound: the PSG calls (`Giaccess`, `Dosound`, `Ongibit`, `Offgibit`) play through the sound backend

Status: IMPLEMENTED (2026-11-27) | Priority: P2 | Commit: self | Missing: tester run (APITEST, QED, TeraDesk, retest tables, probe), bell and click tone on the real Pi 4 (owner's ear)

Type: researcher (analysis and ADR draft), then developer, tester. Owner decision 2026-11-20.

## Owner decision 2026-11-20

From the finding of TASK/SPEC07.md that `Giaccess`, `Ongibit`, `Offgibit` and `Dosound` drive the sound chip on the
oracle while NewTOS answers as a build without one, and that `docs/DEVIATIONS.md` has no row for it. The owner:
what is hardware-bound can be argued, but the interface to the sound must conform, otherwise no program can play a
tone; where necessary it may be extended by the functions the Pi brings, documented ("die Schnittstelle zum
Soundinterface muss konform sein sonst kann kein Programm einen Ton abspielen. ggf. wenn notwendig erweitern um
die funktionen abzudecken die der PI mit sich bringt. Allerdings dokumentiert").

## Facts

- `CONF_WITH_YM2149` is 1 in the reference build (`docs/api/xbios/_psg-group.md`, corrected by SPEC07,
  `95eddbb26`); the four calls act on the PSG there.
- NewTOS returns the values of a build without a PSG (`tos-api/src/xbios/system.rs:101@YM2149`); `_SND` is `0x14`
  without the PSG bit (ADR-012, amendment 2026-11-12).
- A sound backend exists since TASK/SND05.md: the DMA ring on the PWM jack, used by XBIOS 0x80-0x8D.
- The bell and the key click of EmuTOS go through `Dosound`; NewTOS has neither (ADR-031 row `bell_hook`,
  `kcl_hook`: "no sound device yet").
- CLAUDE.md lists "no YM2149 in the kernel" among the non-goals (no hardware-level emulation); ADR-012 says NewTOS
  does not emulate the register image. What the owner asks for is the call interface, not the chip at its bus
  address.

## Work

1. Analysis (researcher): what the four calls and the `Dosound` command stream do on EmuTOS, register by register
   (tone, noise, mixer, volume, envelope; port A and B bits of `Ongibit`/`Offgibit`, of which only the sound-relevant
   ones have a counterpart); which programs in the trees use them; what a software model of the PSG's sound
   registers costs that renders into the existing backend, and how it mixes with DMA sound; what `_SND` then says;
   the bell and key click; which Pi-side functions would be an extension and how they would be documented. Options
   with their cost go to the owner.
2. ADR draft for the owner: the call-level PSG (a change of the ADR-012 amendment and of the CLAUDE.md non-goal
   wording, if the owner decides so).
3. Implementation and tests as decided.

## Acceptance

- The four calls answer as the pinned oracle in the tosdump cases (register read-back, `Dosound` pointer return).
- The bell (`Bconout(2,7)` with `conterm` bit 2) and the key click (`conterm` bit 0) sound at the jack on the real
  Pi (owner's ear), also while DMA sound plays; a tone written through `Giaccess` or `Dosound` is not played
  (ADR-012 amendment 2026-11-27). Reworded by the owner 2026-11-27 after option A+E; the old line asked for a tone
  through `Giaccess` and `Dosound`.
- `docs/COMPATIBILITY.md` and `docs/DEVIATIONS.md` state what conforms and what is extension.

## Not in this ticket

`Midiws` (no MIDI ACIA) and `Ikbdws` (no IKBD ACIA; ADR-031, TASK/XBIOS04.md) stay hardware-bound and get their rows
in `docs/DEVIATIONS.md` with TASK/SPEC08.md.

## Analysis returned GAPS; owner 2026-11-27: look at MagiC first

The researcher's analysis (`96a8ea579`, file `snd06-psg-calls-2026-11-20.md` under `docs/analysis/` on branch
`worktree-agent-aa3ad834de44b98ac`, not landed) gives options A-D and eight questions (§9); a renderer needs the
chip's formulas, which no tree in `references/` holds. Owner 2026-11-27 ("lass uns doch mal Magxsound anschauen
wie das dort gemacht wird, brauchen wir eine Yamaha emulation ? Das kommt wohl darauf an wie GEM Programme den Ton
uebergeben"; translated: "let us look at how MagiC does it; do we need a Yamaha emulation? That depends on how GEM
programs hand over the sound"). Before the options are decided:

- How MagiC implements the four calls, the bell and the key click, in particular in its builds that run on a host
  without a YM2149 (`references/magicmac`, read only, nothing copied or quoted; ADR-035 points 2 and 3, this ticket
  names the tree).
- Which sound interfaces the programs in the trees actually use to hand over sound (PSG calls, DMA sound, bell),
  so that the need for a chip renderer follows from the programs.

## Owner decisions 2026-11-27 (after the MagiC addendum)

The researcher's addendum (`768cbc699`, `docs/analysis/snd06-magic-and-programs-2026-11-27.md`, with the earlier
analysis) answered: no program in the trees produces sound through the chip; the hosted MagiC builds do not model
it either. The owner agreed to the lead's recommendations ("einverstanden"):

1. **Option A+E now, B later:** the four calls answer as the oracle at the call level (register image, port bits,
   `Dosound` pointer and the 50 Hz script run over time); the bell and the key click play a native tone through the
   existing sound backend. A chip renderer (B) only when a program needs chip tones.
2. **Native bell tone:** its waveform may differ from the oracle's; the difference gets a row in
   `docs/DEVIATIONS.md`.
3. **Programs that write the chip at its bus address** (`$FFFF8800`, e.g. Vanilla-Conquer) are not a target; they
   belong to the m68k emulator after 1.0.
4. **The CLAUDE.md non-goal stays** (no chip model, no bus address); ADR-012 gets an amendment for the call-level
   register image, its wording shown to the owner first.

Next: the researcher turns A+E into the spec in `docs/api/xbios/_psg-group.md` and drafts the ADR-012 amendment;
the questions of the earlier analysis that A+E leaves open (e.g. reading the script in the tick or a snapshot at
the call) go to the owner with recommendations.

## Owner decisions 2026-11-27 (spec for A+E)

The researcher's spec (`74cb2d8d2`, branch `worktree-agent-a08fc397ec01ad5d0`, not landed: `_psg-group.md` rewritten,
file `snd06-spec-2026-11-27.md` under `docs/analysis/` with the ADR-012 amendment draft §2 and the choices O1-O8 §3)
returned GAPS. The owner followed every recommendation ("ok machen wir so wie empfohlen"):

- **O1** the script is read in place by the tick, not copied at the call. **O2** a byte outside the process pools
  ends the script, checked per byte, with a read bound per step. **O3** a `Dosound` argument counts as a query when
  it is negative as a 64-bit value or equals `0xFFFFFFFF`. **O4** the native tone is summed into the backend's
  output with saturation while DMA sound plays. **O5** `_SND` stays `0x14`, `SND_PSG` clear. **O6** port A boots
  as `0x27` (bit 7 clear, `_MCH` is `0xFFFFFFFF`). **O7** lost 50 Hz steps are credited, with a bound. **O8** the
  bell and the key click run through the interpreter as on EmuTOS, plus the native tone.
- **STOP-1 and STOP-2:** the chip values EmuTOS does not give (reset values, write return against later read,
  unused-bit masks, script register numbers 16..0x7F) are measured by a permanent probe under `tosdump/probes/`
  that runs on the pinned oracle and on NewTOS (CLAUDE.md "Testing", probe as acceptance case); a follow-up
  ticket moves its cases to tosdiff once a table kind can write, pass a script and wait.
- **ADR-012 amendment:** approved in substance as drafted (§2 of the spec analysis, with O5 and O8 as decided);
  the lead enters it in `docs/MEMORY.md` when the developer starts.

Next: the researcher works the decisions into the spec; the lead lands it; the developer starts.

## ADR-012 amendment, wording as approved (lead, 2026-11-27)

Entered in `docs/MEMORY.md` at the end of ADR-012 (after the amendment of 2026-11-18) by the developer in the SND06
implementation commit, verbatim, together with the `docs/analysis/deps/mapping.tsv` rows whose `docs/MEMORY.md` line
cites the insertion shifts (`cargo xtask deps --check-mapping --staged` must pass), as with the `_VDO` amendment in
XBIOS22. Text:

> *Amendment 2026-11-27 (owner decision on TASK/SND06, 2026-11-27, options A+E and O1-O8; applied with the SND06
> implementation).* **The YM2149 is served at the call level, never at its bus address.** Spec:
> `docs/api/xbios/_psg-group.md`; analysis `docs/analysis/snd06-spec-2026-11-27.md`.
>
> 1. `Giaccess`, `Ongibit`, `Offgibit` and `Dosound` (XBIOS 0x1C, 0x1E, 0x1D, 0x20) act on a **register image** held
>    by `tos-api`: sixteen bytes, `sndtable`, `snddelay`, `sndtmp`, with the semantics of
>    `references/emutos/bios/sound.c:94-213`, boot values as `snd_init` and `parport_init` leave them
>    (`references/emutos/bios/sound.c:69-92`, `references/emutos/bios/parport.c:111-112`; port A bit 7 per the `_MCH`
>    rule, `references/emutos/bios/sound.c:65`), and the 50 Hz script interpreter driven from the 200 Hz tick. The
>    2026-11-12 sentence that `Dosound` and `Giaccess` stay plausible-zero no-ops is replaced by this. Chip values
>    EmuTOS does not give are contract only after the permanent probe measured them on the pinned oracle.
> 2. **No chip renderer.** A tone written into a register or a script is not played; the image is state. A renderer
>    is a later decision, taken when a program needs chip tones; it needs a source for the chip's formulas that no
>    tree holds today.
> 3. **The bell and the key click play a native tone** through the sound backend (the jack's PWM output; later HDMI),
>    triggered where EmuTOS triggers them (`conterm` bits 2 and 0). Its waveform, pitch, length and level are
>    NewTOS's own and are recorded in `docs/DEVIATIONS.md`. The bell and the click are installed into the interpreter
>    as on EmuTOS, so `Dosound(-1)` and the image conform.
> 4. **No bus address, no chip model.** `$FFFF8800` stays unmapped; programs that write it directly belong to the
>    m68k emulator after 1.0. The `CLAUDE.md` non-goal "no Shifter, MFP, YM2149 in the kernel" is unchanged: the
>    image is call-level state in `tos-api`, not hardware emulation.
> 5. **Port A and B bits are storage only**: they read back what was written and drive nothing.
> 6. **`_SND` stays `0x14`**; `SND_PSG` (`0x01`) stays clear because no chip tone is rendered; the bit is set when a
>    renderer exists.
> 7. The ADR-031 row for `bell_hook`/`kcl_hook` keeps "not served" (the cells `$5AC`, `$5B0` stay ignored); its reason
>    becomes "the bell and the click are native; a program's own hook is not called".
>
> Alternatives considered: the calls as "absent device" answers, as the hosted MagiC builds do (rejected: the
> interface must conform, owner 2026-11-20); a renderer now (no source for the chip's formulas); a real YM2149 on the
> GPIO header (no such board).
