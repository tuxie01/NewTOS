# Control Panel: design of the accessory that replaces System Info (CPANEL01)

Researcher, 2026-12-22, ticket [CPANEL01](../../TASK/CPANEL01.md) work item 1, base `aa72c687a` (System Info after
[SYSINFO03](../../TASK/SYSINFO03.md)). Design only: no product code. Nothing was run; every behaviour statement is read
from source. Marks: **[C]** cited, **[I]** inferred, **[D]** design choice of this note (the owner decides, section 2).

## 1. Recommendation in brief

One accessory, **Control Panel**, with **one window**: a column of six topics on the left, the page of the chosen
topic on the right, a help box under the settings, buttons *Save*, *Undo*, *Close*. Choices are radio buttons. Pages
are source files behind one table-driven page interface; everything NewTOS-specific is in one platform directory. The
core uses gemlib and plain AES calls, so the same sources build for NewTOS, m68k and ColdFire.

## 2. Choices for the owner

| No. | Question | Recommendation | Alternatives |
|---|---|---|---|
| E1 | Form | **One AES window** that stays open beside the running program (section 4) | (b) modal dialog with a row of topic tabs: least new code (today's `form_do` dialog, `sdk/examples/sysacc.c:1209@show_dialog`), but blocks the program while open; (c) as COPS: an icon window and one window per module: more code, needs icons and a resource file |
| E2 | Topics | **Six**: System (read only), Processor, Display, Memory, SD card, Input & console. The ticket proposes five; its five have no place for the CPU clock setting beside a read-only System page | (b) five, CPU clock and temperature on System, which is then not read only; (c) five, CPU clock on Memory |
| E3 | Explanations | **A help box on the page**, showing the text of the setting last clicked (its name or one of its buttons) | (b) a `?` button per setting that opens an alert: an alert holds 5 short lines, too little (`references/emutos/aes/gem_rsc.h:82-83`, `references/emutos/aes/gemfmalt.c:44`); (c) a second window for help |
| E4 | Controls for a choice | **Radio buttons**, all choices visible | (b) the drop-down of today (`sdk/examples/sysacc.c:936@popup`): proven, but own tracking code; (c) `menu_popup`: absent from EmuTOS builds without the menu extension (`references/emutos/aes/gemsuper.c:152`, `references/emutos/include/config.h:316-317`) [C], so not portable |
| E5 | Buttons | **Save**, **Undo** (back to what the start file says), **Close**; closing with unsaved choices asks | (b) Save, Cancel, OK as today |
| E6 | System Info | **Replaced**: `SYSACC.NAC` leaves the card when the last page is in | (b) both kept: two entries in the Desk menu, two programs writing one file |
| E7 | Other machines | System and Display also show **standard TOS values**, so the m68k build lists two pages | (b) NewTOS values only: an m68k build then lists no page, and the ticket's acceptance "lists the pages that apply there" is empty |
| E8 | "Restart now" button | **No** | (b) yes, through `Ssystem` 2021, which is a NewTOS-internal mode (`docs/api/gemdos/154-ssystem.md`, "`S_NEWTOS_RESET`"); it would first need a decision that programs may call it |
| E9 | Changing values (temperature) | **Read when the window opens and on a topic change** | (b) also every few seconds with `MU_TIMER` while the Processor page shows |
| E10 | AES binding | **gemlib** on every target | (b) own trap stubs per target, as `sysacc.c` has for NewTOS (`sdk/examples/sysacc.c:201@aes_call`) |

## 3. Window form and behaviour [D]

* Name in the Desk menu: `  Control Panel`. File: `CPANEL.NAC` (NewTOS), `CPANEL.ACC` (Atari).
* Window parts: name, closer, mover. Work area **630 x 399 pixels** with the 8x16 font (look of
  [CPANEL09](../../TASK/CPANEL09.md), measures in section 6). With these parts NewTOS adds 1 pixel left, right and bottom and 23 on top
  (`tos-api/src/aes/window.rs:2364@borders`, `tos-types/src/aes.rs:286@ADJ3DSTD`) [C], so the window is 632 x 423.
  It fits 640x480 below the 19-pixel menu bar (`tos-api/src/aes/graf.rs:697@gl_hchar`).
* Without settings (Atari) the work area is 630 x 381, and 630 x 356 where that does not fit: 640x400 has 381 lines free.
  On a smaller screen the accessory answers `AC_OPEN` with an alert and opens nothing.
* All positions are computed in cells from `graf_handle`, the outer rectangle with `wind_calc`, the position is
  centred below the menu bar on the first opening and remembered (in memory only) after a move.
* List of 172 pixels on the left, page of 457 on the right. Help box: at most 10 lines of 52 characters.
* Look (CPANEL09): the approved picture `docs/analysis/cpanel09-look-2026-12-22/display.png`, painted by the panel itself with the VDI
  (`sdk/cpanel/core/paint.c:1@paint`), no AES objects. Colours on a screen with direct colour (more than 8 planes), black and white on
  every other one: there the palette belongs to all programs.
* One *Save* covers all pages: the settings live in one file. A page change keeps unsaved choices.
* A value in the start file that no button offers (for example a 12 MB cache) leaves the group without a selected
  button, shows the value beside the name, and is written back unchanged unless the user picks another, as today's
  token logic does (`sdk/cpanel/platform/newtos/cmdline.h:354@cl_merge`) [C for the merge, D for the display].

## 4. How the accessory stays open beside a program

### 4.1 Mechanism [C unless marked]

1. The accessory registers its menu title and waits in `evnt_mesag`/`evnt_multi`; it never ends
   (`docs/api/aes/accessories.md` section 4).
2. On `AC_OPEN` (menu id in `msg[4]`, section 3 there) it creates and opens a window, or tops the one it has, and
   **returns to the event loop**. There is no `form_do` and no `wind_update(BEG_MCTRL)` while the window is merely open.
3. The AES records the creating process as the window's owner (`tos-api/src/aes/window.rs:3405@w_setup`) and sends it
   `WM_REDRAW`, `WM_TOPPED`, `WM_CLOSED`, `WM_MOVED`.
4. The program underneath keeps running: the two are cooperative AES clients, and control passes when one of them waits
   for events (`docs/api/aes/accessories.md` section 9.2). **[I]** A program that computes without calling the AES
   leaves the panel unresponsive until it waits again.
5. Mouse and keys follow the top window's owner (`docs/api/aes/event.md`, "Who gets a key"): while the panel is on top
   the program gets no keys, and a click into the program's window hands them back.
6. When the program ends, the AES sends `AC_CLOSE` (menu id in `msg[3]`) and the shell sweeps all windows. This is
   EmuTOS behaviour: it sends the message from `appl_exit` (`references/emutos/aes/gemaplib.c:251-261`) and clears the windows
   after a program (`references/emutos/aes/gemshlib.c:671-677`); NewTOS does the same
   (`kernel/src/shell_loop.rs:584@wm_new`). So the panel stays open beside **the running program**, not across a
   program change.

### 4.2 What the accessory does with each message [D]

| Message | Action |
|---|---|
| `AC_OPEN`, own id | window present: `wind_set(WF_TOP)`; else read all values, `wind_create`, `wind_set_str(WF_NAME)`, `wind_open` |
| `AC_CLOSE`, own id | forget the handle, **no** `wind_close`/`wind_delete`; keep unsaved choices for the next opening |
| `WM_REDRAW` | `wind_update(BEG_UPDATE)`, mouse off, walk `WF_FIRSTXYWH`/`WF_NEXTXYWH`, `objc_draw` clipped to each rectangle, mouse on, `END_UPDATE` |
| `WM_TOPPED` | `wind_set(WF_TOP)` |
| `WM_MOVED` | `wind_set(WF_CURRXYWH)`, move the object tree |
| `WM_CLOSED` | unsaved choices: ask (section 9); then `wind_close`, `wind_delete` |
| button down (`MU_BUTTON`) | `objc_find`; topic: switch page and redraw; choice: select, show help, redraw the group; name: show help; Save, Undo, Close. Then wait for the button to go up |

`WM_REDRAW`, `WM_TOPPED` or `WM_CLOSED` for a handle the accessory forgot at `AC_CLOSE` means the window still exists
(a child program started from a running one ended, and only the child's windows were swept,
`tos-api/src/aes/window.rs:4881@wm_new_for_slot`): take the handle back. **[I]**, to be tried in step CP1.

Keys [D]: cursor up and down change the topic; nothing else.

### 4.3 What NewTOS's AES already has

| Need | State |
|---|---|
| Accessory loaded from `C:\ACC` and `C:\`, Desk entry, `AC_OPEN`/`AC_CLOSE` | present (`docs/api/aes/accessories.md` section 9.1) |
| Window calls from an accessory, owner recorded, `WM_REDRAW` to it | present, host test (`tos-api/tests/aes_a113_accessory_pid.rs:625@an_accessory_window_reports_the_accessory_as_owner_and_sender`) |
| Keys to an accessory's top window | present, host test (`tos-api/tests/aes_key_owner.rs:527@an_accessory_window_on_top_gets_the_keys`) |
| Title string read through the owner's address space | present (`tos-api/src/aes/window.rs:290@WF_NAME`) |
| Button events to the owner of the mouse | present (`tos-api/src/aes/input.rs:191@owns_mouse`) |
| A visible accessory window, used with the mouse on a booted system | **not shown anywhere I found**; section 9.4 of `accessories.md` records it as not driven. Step CP1 proves it first |
| Using a window that is not on top (`WF_BEVENT`) | absent; not needed: the first click tops the panel |
| Menu tracking | the accessory gets no events while a menu of the program is open (`docs/api/aes/accessories.md` section 9.2): no effect on the panel |

The recommended form needs **no AES change** that I can see from the source.

## 5. Core and platform

### 5.1 Files [D]

```text
sdk/cpanel/
  core/     panel.c   appl_init, menu_register, event loop, window
            draw.c    builds the object tree of a page from its table, redraw
            model.c   running value, next-start value, unsaved choices, Save/Undo
            page.h    the page interface
  pages/    pg_system.c pg_cpu.c pg_display.c pg_memory.c pg_sdcard.c pg_input.c
  platform/ plat.h    the platform interface
            newtos/   plat_newtos.c (Ssystem, start file), cmdline.h (today's sysacc-cmdline.h)
            tos/      plat_tos.c (no settings)
  Makefile  targets newtos, m68k, m5475
```

### 5.2 Page interface [D]

A page is mostly data; the core draws it, so all pages look alike and a later loadable page needs few entry points.

```c
#define CP_PAGE_ABI 2          /* 2 since CPANEL09: the icon            */

typedef struct {               /* one choice setting                    */
    short id;                  /* CP_SET_..., the platform's key        */
    short nchoices;
    const char *label;         /* "Block cache"                         */
    const char *alert_label;   /* short form for the alert, "Cache"     */
    const char *const *choice; /* button texts                          */
    const long *value;         /* value of each choice                  */
    const char *const *help;   /* at most 7 lines of 58 characters      */
    short nhelp;
} cp_setting;

typedef struct {               /* one read-only line                    */
    short id;                  /* CP_INFO_...                           */
    const char *label;
} cp_info;

typedef struct {
    short abi, size;           /* CP_PAGE_ABI, sizeof(cp_page)          */
    const char *title;         /* name in the list and heading          */
    const cp_shape *icon;      /* rectangles, CPANEL09                  */
    short nicon;
    const char *const *intro;  short nintro;
    const cp_setting *settings; short nsettings;
    const cp_info *infos;       short ninfos;
} cp_page;
```

* A setting is listed if the platform knows it, an info line if the platform answers it, and **a page is listed if at
  least one of its settings or info lines is** (requirement 5 of the ticket).
* A page never calls the platform or the system itself; the core does. A loadable page (LDG,
  `docs/sdk/10-ldg-modules.md`) then only has to hand back a `cp_page` pointer. `abi` and `size` let the core refuse an
  old or newer module. Loading is not designed here.
* Tables that hold pointers must not be `const` in a read-only segment in today's NewTOS builds
  (`sdk/examples/sysacc.c:524@relocations`) [C]; the sketch above gives types, not storage.

### 5.3 Platform interface [D]

```c
short plat_setting(short id);                 /* 1 = this platform has it     */
short plat_running(short id, long *value);    /* 0 = not available            */
short plat_info(short id, char *dst, short cap);  /* 0 = no such line here    */
short plat_load(long next[], short *status);  /* next-start values            */
short plat_save(const long next[]);           /* 0 = failed, alert shown      */
```

| Id | NewTOS source of the running value (`docs/api/gemdos/154-ssystem.md`, "System-information modes") | Token in the start file for a non-default choice |
|---|---|---|
| memory protection | 2005 | `memprot=off`, `memprot=strict` |
| address-space IDs | 2006 | `asid=on`, `asid=tiny` |
| SD card mode | 2007 | `emmc=compat` |
| CPU clock | 2004 (value 2 shows "Firmware (max denied)") | `cpuclk=firmware` |
| block cache | 2009 | `bcache=<KiB>` |
| cache share | 2010 ("-" without a cache) | `bcachepct=<n>` |
| mouse while busy | 2020, inverted | `input=aes` |
| serial console | 2018 | `serial=on` |
| colour depth | `ap_planes`, AES `global[10]` (`docs/api/aes/application.md`) | `vdiplanes=32` |
| info lines | 2000, 2001, 2003, 2008, 2011-2017, 2019 | none |

The token rules stay those of today, unchanged: a default writes no token, every token the panel does not manage is
kept in order (`sdk/cpanel/platform/newtos/cmdline.h:354@cl_merge`).

Saving keeps System Info's sequence: merge, backup `C:\CMDLINE.BAK`, write `C:\CMDLINE.NEW`, delete, rename
(`sdk/examples/sysacc.c:75@Saving`), with its refusal of an unreadable or too large file and one confirming alert.

Standard TOS info lines, answered by both platforms (E7) [D]: AES version (`global[0]`, `docs/api/aes/application.md`),
GEMDOS version (`docs/api/gemdos/version/30-sversion.md`), free memory (`docs/api/gemdos/memory/44-mxalloc.md`; on a
system without `Mxalloc` only `Malloc(-1L)`), resolution and planes from a virtual workstation and `vq_extnd`
(`docs/api/vdi/workstation/102-vq_extnd.md`).
As built (CPANEL06): the two screen lines come from the Atari platform file only, as `Resolution` and `Colour depth`
(`4 planes, 16 colours`; above 8 planes without the number); on NewTOS both are settings. The last line of a page's own help
text (section 7.2) is added by the core: `Nothing on this page can be changed.` on a page that shows no setting.

### 5.4 Portability rules [D]

* AES and VDI words are `short`; values are `long` (32 or 64 bit); a pointer never goes into `int` or `long`.
* No assembler and no WDIALOG in core and pages. No resource file and no binary data file, so byte order does not
  matter; the start file is text.
* Core calls only: `appl_init`, `menu_register`, `evnt_multi`, `evnt_button`, `graf_handle`, `graf_mouse`, `objc_draw`,
  `objc_find`, `objc_offset`, `form_alert`, `wind_create`, `wind_open`, `wind_close`, `wind_delete`, `wind_get`,
  `wind_set`, `wind_calc`, `wind_update`. Radio behaviour is the core's own, so `form_button` is not needed.
* Alerts: at most 5 lines of 30 characters and buttons of at most 10, within the TOS limits of 32 and 10
  (`references/emutos/aes/gemfmalt.c:44-45`) [C]. Today's alerts use up to 40 and must be rewrapped.
* Builds: `sdk/bin/newtos-cc -nac`, which links gemlib and handles the accessory start
  (`docs/sdk/16-newtos-cc.md`); the cross compiler of `tools/oracle/oracle.env:12@ORACLE_CROSS_MINT` for m68k, and the
  same with `-mcpu=5475` for ColdFire. The installed toolchain lists a `m5475` multilib with its own `libgem.a`
  (read with `-print-multi-lib` in this run).

## 6. Page sketches, 640x480

The sketches are the approved arrangement of CPANEL01 and show which setting, line and text is on which page. **Since CPANEL09 the
look is the picture named in section 3, and the measures are those of the table at the end of this section.**

One character is one 8x16 cell; the drawing is the window with its title bar. `[*..*]` is the selected button,
`[>..]` the current topic. `<..>` stands for a value read at run time.

### System

```text
+------------------------------------------------------------------------------+
|[x]                               Control Panel                               |
+------------------------------------------------------------------------------+
|                    SYSTEM                                                    |
|[>System         ]                                                            |
|                    Kernel                NewTOS <version> <date> (<commit>)  |
|[ Processor      ]                                                            |
|                    AES version           3.40                                |
|[ Display        ]  GEMDOS version        <Sversion>                          |
|                                                                              |
|[ Memory         ]  Free ST-RAM           <n> MB                              |
|                    Free alternate RAM    <n> MB                              |
|[ SD card        ]                                                            |
|                                                                              |
|[ Input & console]+----------------------------------------------------------+|
|                  |Facts about this computer and its system software.        ||
|                  |Nothing on this page can be changed.                      ||
|                  |                                                          ||
|                  |                                                          ||
|                  |                                                          ||
|                  |                                                          ||
|                  |                                                          ||
|                  +----------------------------------------------------------+|
|                                                                              |
|                  [ Save ]   [ Undo ]                               [ Close ] |
+------------------------------------------------------------------------------+
```

### Processor

```text
+------------------------------------------------------------------------------+
|[x]                               Control Panel                               |
+------------------------------------------------------------------------------+
|                    PROCESSOR                                                 |
|[ System         ]                                                            |
|                    CPU clock             Now: Fixed at maximum               |
|[>Processor      ]  [*Fixed at maximum*] [ Firmware-controlled ]              |
|                                                                              |
|[ Display        ]  Clock rate            1500.0 MHz requested                |
|                    Measured              <n> MHz                             |
|[ Memory         ]  Temperature           <n> °C                              |
|                                                                              |
|[ SD card        ]                                                            |
|                                                                              |
|[ Input & console]+----------------------------------------------------------+|
|                  |How fast the processor runs.                              ||
|                  |Fixed at maximum: the system sets the highest speed the   ||
|                  |Pi allows. Firmware-controlled: the speed stays as the Pi ||
|                  |started it (600 MHz on a Pi 4).                           ||
|                  |Change it: only to run the Pi slowly on purpose.          ||
|                  |Default: Fixed at maximum.                                ||
|                  |Risk: Firmware-controlled makes everything much slower.   ||
|                  +----------------------------------------------------------+|
|                  Takes effect at the next cold start.                        |
|                  [ Save ]   [ Undo ]                               [ Close ] |
+------------------------------------------------------------------------------+
```

### Display

```text
+------------------------------------------------------------------------------+
|[x]                               Control Panel                               |
+------------------------------------------------------------------------------+
|                    DISPLAY                                                   |
|[ System         ]                                                            |
|                    Colour depth          Now: 16-plane high colour           |
|[ Processor      ]  [*16-plane high colour*] [ 32-plane true colour ]         |
|                                                                              |
|[>Display        ]  Resolution            1920 x 1080                         |
|                    (rows 6-7: reserved for the resolution choice, CPANEL02)  |
|[ Memory         ]                                                            |
|                    Screen memory         32-bit, VDI 16 planes               |
|[ SD card        ]  GPU memory            <n> MB                              |
|                                                                              |
|[ Input & console]+----------------------------------------------------------+|
|                  |How many colours programs are told the screen has.        ||
|                  |16 planes: high colour, like an Atari Falcon.             ||
|                  |32 planes: true colour, 8 bits each for red, green, blue. ||
|                  |Change it: to 32 for a program that can use true colour.  ||
|                  |Default: 16-plane high colour.                            ||
|                  |Risk: with 32 planes, a program made only for 16 planes   ||
|                  |may show empty areas instead of pictures.                 ||
|                  +----------------------------------------------------------+|
|                  Takes effect at the next cold start.                        |
|                  [ Save ]   [ Undo ]                               [ Close ] |
+------------------------------------------------------------------------------+
```

### Memory

```text
+------------------------------------------------------------------------------+
|[x]                               Control Panel                               |
+------------------------------------------------------------------------------+
|                    MEMORY                                                    |
|[ System         ]                                                            |
|                    Memory protection     Now: On                             |
|[ Processor      ]  [ Off ] [*On*] [ Strict ]                                 |
|                                                                              |
|[ Display        ]  Address-space IDs     Now: Off                            |
|                    [*Off*] [ On ] [ Test (rollover) ]                        |
|[>Memory         ]                                                            |
|                    ST-RAM                <n> MB                              |
|[ SD card        ]  TT-RAM                <n> MB                              |
|                                                                              |
|[ Input & console]+----------------------------------------------------------+|
|                  |Keeps each program out of other programs' memory. A       ||
|                  |program that breaks in is stopped with a crash report.    ||
|                  |Strict: a started program also loses access to the memory ||
|                  |of the program that started it.                           ||
|                  |Change it: Off only for a program you need that is stopped||
|                  |by this protection. Default: On.                          ||
|                  |Risk: Off, a faulty program can damage others unnoticed.  ||
|                  +----------------------------------------------------------+|
|                  Takes effect at the next cold start.                        |
|                  [ Save ]   [ Undo ]                               [ Close ] |
+------------------------------------------------------------------------------+
```

### SD card

```text
+------------------------------------------------------------------------------+
|[x]                               Control Panel                               |
+------------------------------------------------------------------------------+
|                    SD CARD                                                   |
|[ System         ]                                                            |
|                    SD card mode          Now: Fast (multi-block)             |
|[ Processor      ]  [*Fast (multi-block)*] [ Compatibility ]                  |
|                                                                              |
|[ Display        ]  Block cache           Now: 32 MB                          |
|                    [ Off ] [ 8 MB ] [ 16 MB ] [*32 MB*] [ 64 MB ]            |
|[ Memory         ]                                                            |
|                    Cache share           Now: 5 %                            |
|[>SD card        ]  [*5 %*] [ 10 % ] [ 25 % ] [ 50 % ]                        |
|                    Data lines in use     4-bit                               |
|[ Input & console]+----------------------------------------------------------+|
|                  |Memory that keeps recently read parts of the card, so     ||
|                  |they need not be read again. Writes go to the card at     ||
|                  |once: this cache never holds unsaved data.                ||
|                  |Change it: larger if you work with many large files.      ||
|                  |Default: 32 MB.                                           ||
|                  |Risk: the cache is taken from TT-RAM; Off reads the card  ||
|                  |every time.                                               ||
|                  +----------------------------------------------------------+|
|                  Takes effect at the next cold start.                        |
|                  [ Save ]   [ Undo ]                               [ Close ] |
+------------------------------------------------------------------------------+
```

### Input & console

```text
+------------------------------------------------------------------------------+
|[x]                               Control Panel                               |
+------------------------------------------------------------------------------+
|                    INPUT & CONSOLE                                           |
|[ System         ]                                                            |
|                    Mouse while busy      Now: On                             |
|[ Processor      ]  [*On*] [ Off ]                                            |
|                                                                              |
|[ Display        ]  Serial console        Now: Off                            |
|                    [ On ] [*Off*]                                            |
|[ Memory         ]                                                            |
|                    Keyboard              German (built-in)                   |
|[ SD card        ]                                                            |
|                                                                              |
|[>Input & console]+----------------------------------------------------------+|
|                  |On: the pointer keeps moving while a program computes.    ||
|                  |Off: it moves only when the program asks the system for   ||
|                  |input. Clicks and keys behave the same either way.        ||
|                  |Change it: Off if a program has trouble with the pointer. ||
|                  |Default: On.                                              ||
|                  |Risk: Off, the pointer stands still while a program works.||
|                  |                                                          ||
|                  +----------------------------------------------------------+|
|                  Not saved yet. Takes effect at the next cold start.         |
|                  [ Save ]   [ Undo ]                               [ Close ] |
+------------------------------------------------------------------------------+
```

### Pixel raster of the work area [D]

Relative to the work area, 8x16 font (`sdk/cpanel/core/draw.c:14@draw`). H is its height: 399 with settings, else 381 or 356.

| Element | x | y | size |
|---|---|---|---|
| list rows | 0 | 0, then every 58 | 172 x 57, a separator line below each |
| in a row: icon, name | 8, 47 | 14, 20 | icon 32 x 28 |
| line between list and page | 172 | 0 to H | 1 |
| heading, its line | 185 | 4, 26 | line to x 617 |
| setting blocks | 185 | 34, 82; with three settings 34, 78, 122 | name line, bar 18 below it |
| bar of choices | 185 | | 22 high; a choice is its text and 18 wide, neighbours share a line |
| values, "Now ..." | 417 | as their label | one that is too long there ends at 617 |
| information lines | 185 | 46 below the last name (three settings: 44), without settings 34 | every 16 |
| help box | 185 | 6 below the last line, at least 158 | 433 wide; title 3, text 20 below the top, 6 free below the text |
| status detail | 185 | H - 51 | only with settings |
| line above the footer | 172 | H - 33 | 1 |
| status | 185 | H - 24 | at most 24 characters |
| Save, Undo, Close | 378, 462, 546 | H - 27 | 72 x 22; the frame of Save is 2 wide |

The picture is 381 high. The 18 pixels more with settings are the line of the status detail (section 9).

At least 2 pixels stay free between every text (its whole cell) and every frame, and between frames;
`sdk/cpanel/tests/cpanel-host.c:132@geometry` checks it for every page with every help text. Inside Save it is 1 at the cell and more at the letters.

The Display page shows the resolution choice of [CPANEL02](../../TASK/CPANEL02.md) as its second block, `y` 82. Without
`CONFIG.TXT`, `START4.ELF` and `KERNEL8.IMG` on C: the resolution is an information line there. The labels, the help
text and the alerts are that ticket's.

## 7. Wording

### 7.1 Labels

| Page | Settings and their buttons | Read-only lines |
|---|---|---|
| System | none | Kernel; AES version; GEMDOS version; Free ST-RAM; Free alternate RAM |
| Processor | CPU clock: Fixed at maximum, Firmware-controlled | Clock rate (`<n> MHz requested`); Measured; Temperature |
| Display | Colour depth: 16-plane high colour, 32-plane true colour | Resolution; Screen memory (`32-bit, VDI 16 planes`); GPU memory |
| Memory | Memory protection: Off, On, Strict. Address-space IDs: Off, On, Test (rollover) | ST-RAM; TT-RAM ("none" when 0) |
| SD card | SD card mode: Fast (multi-block), Compatibility. Block cache: Off, 8 MB, 16 MB, 32 MB, 64 MB. Cache share: 5 %, 10 %, 25 %, 50 % | Data lines in use (`1-bit`/`4-bit`) |
| Input & console | Mouse while busy: On, Off. Serial console: On, Off | Keyboard: US (built-in), German (built-in), KEYBOARD.KBD, Changed by program |

Common: `Now` before the running value; `not available` for a value the system does not report; buttons `Save`,
`Undo`, `Close`; window name `Control Panel`. Defaults are those of today's `cl_defaults`
(`sdk/cpanel/platform/newtos/cmdline.h:78@cl_defaults`).

### 7.2 Text of the help box before a setting is clicked

**System**

```text
Facts about this computer and its system software.
Nothing on this page can be changed.
```

**Processor**

```text
Speed and temperature of the processor.
Click a setting's name to read what it does.
```

**Display**

```text
What the screen shows and how many colours programs get.
Click a setting's name to read what it does.
```

**Memory**

```text
How much memory there is and how it is guarded.
Click a setting's name to read what it does.
```

**SD card**

```text
How the system reads and writes the SD card.
Click a setting's name to read what it does.
```

**Input & console**

```text
Mouse, keyboard and the serial line.
Click a setting's name to read what it does.
```

### 7.3 Explanations of the settings

The wording. Since CPANEL09 the lines are wrapped at 52 characters, at most 10 of them, in `sdk/cpanel/pages/pg_*.c`. Under each: what backs its statements. **[I]** marks a sentence that is
advice or deduction and not read from code.

#### CPU clock

```text
How fast the processor runs.
Fixed at maximum: the system sets the highest speed the
Pi allows. Firmware-controlled: the speed stays as the Pi
started it (600 MHz on a Pi 4).
Change it: only to run the Pi slowly on purpose.
Default: Fixed at maximum.
Risk: Firmware-controlled makes everything much slower.
```

Maximum set at start, firmware rate kept otherwise: `kernel/src/lib.rs:1194@raise_arm_clock`,
`kernel/src/bootargs.rs:63@CPUCLK_FIRMWARE`. 600 MHz on a Pi 4: `TASK/FS08-CPUCLK-STATUS-DONE.MD:9-10`. [I]: "only to run
slowly on purpose", "much slower".

#### Colour depth

```text
How many colours programs are told the screen has.
16 planes: high colour, like an Atari Falcon.
32 planes: true colour, 8 bits each for red, green, blue.
Change it: to 32 for a program that can use true colour.
Default: 16-plane high colour.
Risk: with 32 planes, a program made only for 16 planes
may show empty areas instead of pictures.
```

ADR-038 points 1 to 5 (`docs/MEMORY.md`): two depths, 8 bits per gun, a 16-plane memory form is refused silently at
32 planes; the row "`vro_cpyfm`/`vrt_cpyfm` with a memory MFDB of 16 planes" in `docs/DEVIATIONS.md`. Default:
`kernel/src/bootargs.rs:162@VDI_PLANES_DEFAULT`. [I]: "empty areas instead of pictures" (what a refused copy looks like
depends on the program).

#### Memory protection

```text
Keeps each program out of other programs' memory. A
program that breaks in is stopped with a crash report.
Strict: a started program also loses access to the memory
of the program that started it.
Change it: Off only for a program you need that is stopped
by this protection. Default: On.
Risk: Off, a faulty program can damage others unnoticed.
```

`docs/COMPATIBILITY.md`, "Memory protection per process"; `kernel/src/bootargs.rs:27@MEMPROT_OFF`,
`kernel/src/bootargs.rs:32@MEMPROT_STRICT`; strict concerns programs started with `Pexec` 0 and 6 (same section). [I]:
"Off only for an old program", "damage others unnoticed" (from "EmuTOS lets it").

#### Address-space IDs

```text
Lets the processor keep what it knows about a program's
memory when it switches to another program. Meant to make
switching faster. Test: a mode for testing the system.
Change it: only if you want to try it out.
Default: Off.
Risk: On has not yet been proven on a real Raspberry Pi.
```

`kernel/src/bootargs.rs:45@ASID_ON`, `kernel/src/bootargs.rs:50@ASID_TINY`; an optional speed-up,
`docs/analysis/arch03-implementation-plan.md:232`; default off, `kernel/src/lib.rs:277@asid_switch`; the run on a real Pi
is open, `docs/STATUS.md:38`. "Meant to make" on purpose: no measurement shows a gain.

#### SD card mode

```text
How data moves between the SD card and the system.
Fast: several blocks at once, on four data lines if the
card can. Compatibility: one block at a time, one line.
Change it: to Compatibility if reading or saving fails
with errors.
Default: Fast.
Risk: Compatibility makes the card much slower.
```

`kernel/src/drivers/bcm2711/emmc.rs:8@Transfer`, `kernel/src/bootargs.rs:57@EMMC_COMPAT`. Errors as the reason:
`TASK/FS08-EMMC-STATUS-DONE.MD:76-78`. Slower: one command per block costs about 0.64 ms per 512 bytes,
`docs/analysis/fs08-sd-read-2026-10-07.md:19-21`.

#### Block cache

```text
Memory that keeps recently read parts of the card, so
they need not be read again. Writes go to the card at
once: this cache never holds unsaved data.
Change it: larger if you work with many large files.
Default: 32 MB.
Risk: the cache is taken from TT-RAM; Off reads the card
every time.
```

`tos-api/src/bios/bcache.rs:33@Write`, `tos-api/src/bios/bcache.rs:46@smaller`,
`tos-api/src/bios/bcache.rs:75@DEFAULT_KIB`. [I]: "larger if you work with many large files".

#### Cache share

```text
The largest single read that is still kept in the cache,
as a share of its size (5 % of 32 MB is 1.6 MB).
Change it: higher if larger files are read again and
again.
Default: 5 %.
Risk: a high share lets one long read push out most of
what the cache held.
```

`tos-api/src/bios/bcache.rs:27@run`, `tos-api/src/bios/bcache.rs:79@DEFAULT_PCT`; 1.6 MB is 5 % of 32768 KiB. [I]: the
"Change it" sentence.

#### Mouse while busy

```text
On: the pointer keeps moving while a program computes.
Off: it moves only when the program asks the system for
input. Clicks and keys behave the same either way.
Change it: Off if a program has trouble with the pointer.
Default: On.
Risk: Off, the pointer stands still while a program works.
```

`kernel/src/input_gate.rs:53@pointer`, `kernel/src/input_gate.rs:72@where`, `kernel/src/bootargs.rs:73@INPUT_AES`. [I]:
"Off if a program has trouble with the pointer" (no such program is known).

#### Serial console

```text
Also sends system messages and programs' text output to
the serial pins of the Pi (GPIO 14 and 15, 115200 baud).
Crash reports go there even when this is Off.
Change it: On to look for a fault with a serial cable.
Default: Off.
Risk: On slows programs that print a lot of text.
```

`kernel/src/console.rs:91@configure_serial_tx`, crash reports `kernel/src/console.rs:72@force_serial_tx_on`; pins
`boot/rpi4/config.txt:41@GPIO`; 115200 baud and the wait per byte: `TASK/SER01.md`, "Sachverhalt".

## 8. What COPS does that is worth taking over

Read as data: `freemint/cops` master (archive tarball, sha256 `2ece7220ec01bd39...`) and the newer
`MagiC/APPS/COPS` of `gitlab.com/AndreasK/Atari-Mac-MagiC-Sources` (commit `01f6ae78`, 2026-11-29; `COPS.C` sha256
`f660dbe344f0e6b2...`, `HISTORY.TXT`). Line numbers below are those downloads, not files of this repository.

**Code to be taken over: none.** Every row is an idea or a standard AES idiom to be written anew, so no place in this
design needs COPS's GPL text. (COPS's source headers say GPL 2 or later; NewTOS says the same.)

| Idea | Where in COPS | Use here |
|---|---|---|
| One window; a second `AC_OPEN` tops it instead of opening another | `cops.c`, `open_main_window`, lines 1569-1660 | section 4.2 |
| On `AC_CLOSE` drop only the own record, do not close or delete the window | `cops.c`, `close_main_window`, lines 1648-1666; `wlib.c`, `delete_window`, lines 257-272 | section 4.2 |
| Redraw by walking the rectangle list under `wind_update`, mouse off | `wlib.c`, `redraw_window`, lines 198-227 | section 4.2 (the usual AES idiom) |
| Window position remembered between openings | `cops.c`, `close_main_window`, lines 1653-1659 | section 3, in memory only |
| Module interface as a table of entry points plus a table of services the manager hands in | `cpx.h`, `CPXINFO` and `struct xcpb` | the idea behind section 5.2; our page is data instead, which is smaller |
| No `evnt_multi` with a zero timer while a window is open | newer version, `HISTORY.TXT`, 2026-11-04 | the panel waits without a timer (E9) |
| Check at `AC_OPEN` that the AES is good enough and say so | newer version, `COPS.C`, `case AC_OPEN` | the alert for a screen that is too small |

Not taken: loading CPX modules (m68k code), WDIALOG (`cops.c`, `cpx_open_window`, falls back to plain windows without
it, and the newer version has replacements under construction), the context switching in `cpx_bind.c` and its
assembler, the `COPS.inf` file, the icon window with drag and rubber band.

## 9. Status line and alerts [D]

The status stands in the footer, left of Save; what belongs to it in the line above the footer (one text until CPANEL09):

| State | Footer | Line above it |
|---|---|---|
| normal | | `Takes effect at the next cold start.` |
| choices differ from the file | `Not saved yet.` | `Takes effect at the next cold start.` |
| just saved, a file existed | `Saved.` | `The old file is C:\CMDLINE.BAK.` |
| just saved, only the resolution (CPANEL02) | `Saved.` | `The old file is C:\CONFIG.BAK.` |
| just saved, the resolution and another setting | `Saved.` | `Old files: C:\CMDLINE.BAK and C:\CONFIG.BAK.` |
| just saved, `CONFIG.BAK` not replaced | `Saved.` | `C:\CONFIG.BAK keeps the last size that ran.` |
| just saved, no file before | `Saved.` | |
| no start file | | `No C:\CMDLINE.TXT yet: the defaults apply.` |
| file unreadable | | `C:\CMDLINE.TXT cannot be read: saving is off.` |
| file 4 KB or larger | | `C:\CMDLINE.TXT is 4 KB or larger: saving is off.` |

Alerts (`|` separates lines):

| Case | Alert |
|---|---|
| Save | `[2][For the next start:\|<name>: <choice>\|...][Save\|Cancel]`, as today: up to four changes each on a line; with five or more, three and `... and <n> more` |
| Close or closer with unsaved choices | `[2][Save the changes for\|the next start?][Save\|Discard\|Cancel]` |
| screen below 640x480 with settings | the next one with `640 x 480` |
| screen below 640x400 without | `[1][The Control Panel needs\|a screen of 640 x 400\|or more.][ OK ]` |
| write failed | `[3][<step> failed\|(GEMDOS error <n>).\|<what is unchanged>][ OK ]`, the steps and hints as `sdk/examples/sysacc.c:1091@fail_alert`, rewrapped to 30 characters |

Short names for the Save alert (each line stays within 30 characters): `Protection`, `Address IDs` (Test), `SD card`,
`CPU` (`Maximum`, `Firmware`), `Cache`, `Cache share`, `Busy mouse`, `Serial`, `Colours` (`16 planes`, `32 planes`).

## 10. Developer steps (one ticket each) [D]

| Step | Content | Done when |
|---|---|---|
| CP1 | `sdk/cpanel` skeleton: core with window, topic column, System page (standard lines and NewTOS lines), both platform files, NewTOS build with gemlib | QEMU raspi4b: the window opens from EmuDESK, TeraDesk and QED; move, top, close; open across a program start and end, and after a child program; screendumps. An AES defect found here becomes its own kernel ticket |
| CP2 | settings model, radio buttons, help box, Save/Undo/Close, alerts; `cmdline.h` moved with its host test; pages Memory and SD card | host tests of the token handling green; save and re-read in QEMU |
| CP3 | pages Processor, Display, Input & console; `CPANEL.NAC` replaces `SYSACC.NAC` in `tools/make-sd-image.sh` | every setting of System Info can be read, changed and saved; all six pages as screendumps |
| CP4 | m68k and `m5475` targets | both build; the m68k accessory opens on the pinned oracle in Hatari and lists System and Display |
| CP5 | real Pi 4 | the owner changes a setting and finds it after the next cold start |

Later, not part of this: loadable pages, and the resolution choice (CPANEL02, after CP3).

## Open points

* **No STOP block.** No statement the design depends on is left without a source; what only a run can show is listed here.
* [I] A visible, mouse-driven accessory window has host tests but no booted run; CP1 is that run.
* [I] Taking the window handle back after an `AC_CLOSE` caused by a child program (section 4.2) is deduced from
  `wm_new_for_slot` and `mn_cleanup`, not tried.
* [I] A gemlib accessory with the libc start code: documented (`docs/sdk/16-newtos-cc.md`), no accessory built that way
  was seen in this run.
* [I] The sizes of section 3 and 6 are computed; only the System page at 640x480 was seen on a screen. The m68k layout on real TOS fonts and frames is
  unmeasured.
* [I] mintlib's `Ssystem` wrapper was not read; the NewTOS platform file should call GEMDOS `0x154` directly, as
  `sysacc.c` does.
* [I] Advice sentences in the help texts, marked in section 7.3: the owner approves them as wording.
* Out of scope: `sdk/examples/sysacc.c:60@menu_popup` still says `menu_popup` is not implemented; it is
  (`tos-api/src/aes/mod.rs:933@menu_popup`).
* Out of scope: today's alerts of System Info use lines longer than real TOS shows (limit 32).
* Out of scope: the `LICENSE` file of the newer COPS repository is GPL 3 while `COPS.C` says "version 2 or later";
  it matters only if code were ever taken.
