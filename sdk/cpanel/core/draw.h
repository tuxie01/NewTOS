/* draw.h -- the object tree of the Control Panel's window (core/draw.c). */
#ifndef CPANEL_DRAW_H
#define CPANEL_DRAW_H

#include <gem.h>
#include "page.h"

#define CP_MAX_PAGES 6 /* rows of the topic column */

/* What a click on an object of the tree means (cp_hit). */
enum {
    CP_HIT_NONE,
    CP_HIT_TOPIC,
    CP_HIT_NAME,   /* a setting's name        */
    CP_HIT_CHOICE, /* a button of a setting   */
    CP_HIT_SAVE,
    CP_HIT_UNDO,
    CP_HIT_CLOSE
};

extern OBJECT cp_tree[];

/* The line under a page's own help text: whether the page shows a setting
 * depends on the platform, so the page cannot say it. */
#define CP_HINT_SETTINGS "Click a setting's name to read what it does."
#define CP_HINT_FACTS    "Nothing on this page can be changed."

/* The cell size of the system font; all positions follow from it. */
void cp_set_cell(short wchar, short hchar);

/* Fill the topic column with the pages that apply to this machine: the
 * platform has one of their settings or answers one of their lines. Returns
 * their number. */
short cp_list_pages(cp_page *const all[], short n);

/* 1 = one of the listed pages has a setting; without any there is nothing to
 * save and the window has neither the buttons nor the status line for it. */
short cp_has_settings(void);

/* Read the values of listed page `sel` and build cp_tree for it, the help box
 * with the page's own text. */
void cp_build(short sel);

/* Bring what follows from the settings up to date in the tree: the selected
 * buttons, values without a button, the status line. */
void cp_update(void);

/* The settings the page shows, counted from 0. */
const cp_setting *cp_shown(short index);
void cp_show_help(short index);

/* The meaning of object `obj`. *index: the page (CP_HIT_TOPIC) or the setting
 * (CP_HIT_NAME, CP_HIT_CHOICE); *choice: the button's number. */
short cp_hit(short obj, short *index, short *choice);

/* Parts of the window to draw again, as a rectangle on the screen. */
enum { CP_AREA_SETTING, CP_AREA_HELP, CP_AREA_STATUS };
void cp_area(short part, short index, GRECT *r);

#endif
