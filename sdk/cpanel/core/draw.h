/* draw.h -- the object tree of the Control Panel's window (core/draw.c). */
#ifndef CPANEL_DRAW_H
#define CPANEL_DRAW_H

#include <gem.h>
#include "page.h"

#define CP_MAX_PAGES 6 /* rows of the topic column */

/* What a click on an object of the tree means (cp_hit). */
enum { CP_HIT_NONE, CP_HIT_TOPIC, CP_HIT_CLOSE };

extern OBJECT cp_tree[];

/* The cell size of the system font; all positions follow from it. */
void cp_set_cell(short wchar, short hchar);

/* Fill the topic column with the pages that apply to this machine: the
 * platform answers at least one of their lines. Returns their number. */
short cp_list_pages(cp_page *const all[], short n);

/* Read the values of listed page `sel` and build cp_tree for it. */
void cp_build(short sel);

/* The meaning of object `obj`; for CP_HIT_TOPIC *index is the page. */
short cp_hit(short obj, short *index);

#endif
