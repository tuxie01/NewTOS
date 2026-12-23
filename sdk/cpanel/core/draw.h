/* draw.h -- what the Control Panel's window shows: a list of rectangles, texts
 * and icons built from the page tables (core/draw.c), and its painting with the
 * VDI (core/paint.c). */
#ifndef CPANEL_DRAW_H
#define CPANEL_DRAW_H

#include <gem.h>
#include "page.h"

#define CP_MAX_PAGES 6 /* rows of the list */

/* What a click on an item means (cp_hit). */
enum {
    CP_HIT_NONE,
    CP_HIT_TOPIC,
    CP_HIT_NAME,   /* a setting's name      */
    CP_HIT_CHOICE, /* a choice of a setting */
    CP_HIT_SAVE,
    CP_HIT_UNDO,
    CP_HIT_CLOSE
};

enum { CP_BOX, CP_TEXT, CP_ICON };

/* Style bits of an item. */
#define CP_BOLD  1 /* text drawn twice, one pixel apart        */
#define CP_LIGHT 2 /* text pale: disabled                      */
#define CP_ACTIVE 4 /* icon in the active row                  */

/* One thing in the window. Position and size are in pixels of a screen with the
 * 8x16 font, relative to the work area; cp_scale_x/y() give the real ones. */
typedef struct {
    short kind;
    short x, y, w, h;    /* a text: its cells             */
    short line, fill;    /* box: colours, CP_NONE = none  */
    short thick;         /* box: width of the frame       */
    short colour, style; /* text                          */
    const char *text;
    const cp_page *page; /* icon                          */
    short hit, index, choice;
} cp_item;

extern cp_item cp_items[];
extern short cp_nitems;

/* The line under a page's own help text: whether the page shows a setting
 * depends on the platform, so the page cannot say it. */
#define CP_HINT_SETTINGS "Click a setting's name to read what it does."
#define CP_HINT_FACTS    "Nothing on this page can be changed."

/* The cell size of the system font; all positions follow from it. */
void cp_set_cell(short wchar, short hchar);
short cp_scale_x(short x);
short cp_scale_y(short y);

/* The size of the work area. Without settings there is no line for the status
 * detail; `low` then takes the free rows out for a screen of 400 lines. */
#define CP_WORK_W 630
void cp_set_low(short low);
short cp_work_h(void);

/* Fill the list with the pages that apply to this machine: the platform has one
 * of their settings or answers one of their lines. Returns their number. */
short cp_list_pages(cp_page *const all[], short n);

/* 1 = one of the listed pages has a setting; without any there is nothing to
 * save and the window has neither the buttons nor the status for it. */
short cp_has_settings(void);

/* Read the values of listed page `sel` and build the items for it, the help box
 * with the page's own text. */
void cp_build(short sel);

/* Build the items again with what the model says now: the chosen values and the
 * status. The values the system reports stay those of cp_build(). */
void cp_update(void);

/* The settings the page shows, counted from 0. */
const cp_setting *cp_shown(short index);
void cp_show_help(short index);

/* The button `hit` (CP_HIT_SAVE, _UNDO, _CLOSE) looks pressed; CP_HIT_NONE:
 * none does. */
void cp_press(short hit);

/* The meaning of the point (x, y) of the work area, in real pixels. *index: the
 * page (CP_HIT_TOPIC) or the setting (CP_HIT_NAME, CP_HIT_CHOICE); *choice: the
 * choice's number. */
short cp_hit(short x, short y, short *index, short *choice);

/* Parts of the window to draw again, as real pixels of the work area. `index`:
 * the page (CP_AREA_TOPIC), the setting or the CP_HIT_... of the button. */
enum {
    CP_AREA_ALL, CP_AREA_TOPIC, CP_AREA_PAGE, CP_AREA_SETTING, CP_AREA_HELP,
    CP_AREA_DETAIL, CP_AREA_STATUS, CP_AREA_BUTTON
};
void cp_area(short part, short index, GRECT *r);

/* Paint on the screen: open a workstation, paint the items inside `clip` with
 * the work area at (x, y) as often as needed, close it. 0 = no workstation. */
short cp_paint_open(void);
void cp_paint(short x, short y, const GRECT *clip);
void cp_paint_close(void);

#endif
