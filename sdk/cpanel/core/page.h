/*
 * page.h -- the Control Panel's page interface (docs/analysis/
 * control-panel-design-2026-12-22.md section 5.2,
 * the look: docs/analysis/cpanel09-look-2026-12-22/).
 *
 * A page is data. The core draws it and asks the platform (platform/plat.h)
 * for the values; a page calls neither the system nor the platform.
 *
 * A page is listed on the left if the platform has at least one of its settings
 * or answers at least one of its lines. Tables that hold pointers must not be
 * `const` objects: in a read-only segment they would need relocations there
 * (-z text).
 */
#ifndef CPANEL_PAGE_H
#define CPANEL_PAGE_H

#define CP_PAGE_ABI 2

/* Limits of the page area, in characters and lines (design section 6). */
#define CP_LABEL_CHARS 22 /* label column, gap included       */
#define CP_VALUE_CHARS 35 /* value beside a label             */
#define CP_HELP_CHARS  52 /* help box: width of a line        */
#define CP_HELP_LINES  10 /* help box: number of lines        */
#define CP_INFO_LINES  9  /* information lines, gaps included */
#define CP_ALERT_CHARS 30 /* line of an alert                 */
#define CP_SETTINGS    3  /* settings of one page             */
#define CP_CHOICES     5  /* choices of one setting           */

/* Settings, the platform's keys (platform/plat.h); also the index of the
 * setting in the arrays of next-start values. */
enum {
    CP_SET_MEMPROT,     /* memory protection: 0 off, 1 on, 2 strict        */
    CP_SET_ASID,        /* address-space IDs: 0 off, 1 on, 2 test          */
    CP_SET_SDMODE,      /* SD card mode: 0 fast, 1 compatibility           */
    CP_SET_BCACHE,      /* block cache, KiB, 0 = off                       */
    CP_SET_BCACHEPCT,   /* cache share, percent                            */
    CP_SET_CPUCLK,      /* CPU clock: 0 firmware-controlled, 1 maximum     */
    CP_SET_PLANES,      /* colour depth: 16 or 32 planes                   */
    CP_SET_BUSYMOUSE,   /* mouse while busy: 0 off, 1 on                   */
    CP_SET_SERIAL,      /* serial console: 0 off, 1 on                     */
    CP_SET_RESOLUTION,  /* size of the screen: CP_SCREEN(...) below        */
    CP_SET_COUNT
};

/* How a value is written that is none of a setting's choices. A screen size is
 * always written as numbers, whatever its button says. */
enum { CP_UNIT_NONE, CP_UNIT_KIB, CP_UNIT_PERCENT, CP_UNIT_SCREEN };

/* The value of a resolution: the size, or what the firmware's configuration
 * says instead of a size the panel knows. */
#define CP_SCREEN(w, h)         ((long)(w) * 65536L + (h))
#define CP_SCREEN_AUTO          (-1L) /* the monitor decides            */
#define CP_SCREEN_UNKNOWN       (-2L) /* the file cannot be judged      */
#define CP_SCREEN_NOT_SET       (-3L) /* the file does not say          */
#define CP_SCREEN_MODE(g, m)    (-((long)(g) * 1000L + (m))) /* group 1 or 2 */

/* Information lines, the platform's keys (plat_info). */
enum {
    CP_INFO_GAP = 0,    /* an empty line, never asked for                  */
    CP_INFO_KERNEL,     /* name, version and build of the kernel           */
    CP_INFO_AES,        /* AES version                                     */
    CP_INFO_GEMDOS,     /* GEMDOS version                                  */
    CP_INFO_FREE_ST,    /* largest free block of ST-RAM                    */
    CP_INFO_FREE_ALT,   /* largest free block of alternate RAM             */
    CP_INFO_ST_RAM,     /* size of the ST-RAM                              */
    CP_INFO_TT_RAM,     /* size of the TT-RAM                              */
    CP_INFO_SD_LINES,   /* data lines the SD card is driven with           */
    CP_INFO_CLOCK,      /* CPU clock rate that was asked for               */
    CP_INFO_MEASURED,   /* CPU clock rate measured                         */
    CP_INFO_TEMP,       /* temperature of the processor                    */
    CP_INFO_RESOLUTION, /* width and height of the screen                  */
    CP_INFO_SCREEN_MEM, /* bits per pixel, and the planes of the VDI       */
    CP_INFO_GPU_MEM,    /* memory of the graphics processor                */
    CP_INFO_KEYBOARD,   /* where the keyboard layout comes from            */
    CP_INFO_PLANES      /* planes and colours of the VDI, where the colour
                         * depth is not a setting                          */
};

/* Colours. Ink and paper change places in the active row of the list. A screen
 * without direct colour shows everything in black and white. */
enum {
    CP_NONE,
    CP_INK, CP_PAPER, CP_BLACK, CP_WHITE,
    CP_NAVY,        /* what is chosen, and the heading */
    CP_GREY,        /* values and the status           */
    CP_RULE,        /* separators of the list          */
    CP_PALE,        /* ground of the help box ...      */
    CP_PALE_FRAME,  /* ... and its frame               */
    CP_RED, CP_BRIGHT_RED, CP_ORANGE, CP_YELLOW, CP_GOLD,
    CP_GREEN, CP_BRIGHT_GREEN, CP_BLUE, CP_LIGHT_BLUE,
    CP_COLOURS
};

/* One rectangle of an icon, later ones over earlier ones. An icon is
 * CP_ICON_W x CP_ICON_H pixels. */
#define CP_ICON_W 32
#define CP_ICON_H 28
typedef struct {
    unsigned char x, y, w, h;
    unsigned char line;        /* its 1-pixel frame, CP_NONE = none     */
    unsigned char fill;
    unsigned char mono;        /* its fill in black and white           */
} cp_shape;

typedef struct {               /* one choice setting                    */
    short id;                  /* CP_SET_...                            */
    short unit;                /* CP_UNIT_...                           */
    short nchoices;
    const char *label;         /* "Block cache"                         */
    const char *alert_label;   /* short form for the alert, "Cache"     */
    const char *const *choice; /* button texts                          */
    const char *const *alert_choice; /* short forms, 0 = as `choice`    */
    const long *value;         /* value of each choice                  */
    const char *const *help;   /* at most CP_HELP_LINES lines           */
    short nhelp;
} cp_setting;

typedef struct {               /* one read-only line                    */
    short id;                  /* CP_INFO_...                           */
    const char *label;
} cp_info;

typedef struct {
    short abi, size;           /* CP_PAGE_ABI, sizeof(cp_page)          */
    const char *title;         /* name in the list and heading          */
    const cp_shape *icon;
    short nicon;
    const char *const *intro;  /* help box text of the page; the core adds
                                * a line: CP_HINT_... in core/draw.h    */
    short nintro;
    const cp_setting *settings;
    short nsettings;
    const cp_info *infos;
    short ninfos;
} cp_page;

/* The pages, in the order of the list (pages/pg_*.c). */
extern cp_page pg_system;
extern cp_page pg_cpu;
extern cp_page pg_display;
extern cp_page pg_memory;
extern cp_page pg_sdcard;
extern cp_page pg_input;

#endif
