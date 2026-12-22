/*
 * page.h -- the Control Panel's page interface (docs/analysis/
 * control-panel-design-2026-12-22.md section 5.2).
 *
 * A page is data. The core draws it and asks the platform (platform/plat.h)
 * for the values; a page calls neither the system nor the platform.
 *
 * A page is listed in the topic column if the platform answers at least one
 * of its lines. Tables that hold pointers must not be `const` objects: in a
 * read-only segment they would need relocations there (-z text).
 */
#ifndef CPANEL_PAGE_H
#define CPANEL_PAGE_H

#define CP_PAGE_ABI 1

/* Limits of the page area, in characters and lines (design section 6). */
#define CP_LABEL_CHARS 22 /* label column, gap included       */
#define CP_VALUE_CHARS 35 /* value column                     */
#define CP_HELP_CHARS  58 /* help box: width of a line        */
#define CP_HELP_LINES  7  /* help box: number of lines        */
#define CP_INFO_LINES  9  /* information lines, gaps included */

/* Information lines, the platform's keys (plat_info). */
enum {
    CP_INFO_GAP = 0,    /* an empty line, never asked for                  */
    CP_INFO_KERNEL,     /* name, version and build of the kernel           */
    CP_INFO_AES,        /* AES version                                     */
    CP_INFO_GEMDOS,     /* GEMDOS version                                  */
    CP_INFO_FREE_ST,    /* largest free block of ST-RAM                    */
    CP_INFO_FREE_ALT    /* largest free block of alternate RAM             */
};

typedef struct {               /* one choice setting                    */
    short id;                  /* the platform's key                    */
    short nchoices;
    const char *label;         /* "Block cache"                         */
    const char *alert_label;   /* short form for the alert, "Cache"     */
    const char *const *choice; /* button texts                          */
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
    const char *title;         /* topic button and heading              */
    const char *const *intro;  /* help box text of the page             */
    short nintro;
    const cp_setting *settings;
    short nsettings;
    const cp_info *infos;
    short ninfos;
} cp_page;

/* The pages, in the order of the topic column (pages/pg_*.c). */
extern cp_page pg_system;

#endif
