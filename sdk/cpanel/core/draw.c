/*
 * draw.c -- builds the object tree of the Control Panel's window from the
 * table of a page. Layout: docs/analysis/control-panel-design-2026-12-22.md
 * section 6, "Pixel raster of the work area", given for an 8x16 font and
 * scaled to the cell size graf_handle() reports.
 */
#include "draw.h"
#include "text.h"
#include "../platform/plat.h"

#define WORK_W    632
#define WORK_H    356
#define TOPIC_X   8
#define TOPIC_Y   16
#define TOPIC_DY  32
#define TOPIC_W   136
#define PAGE_X    160
#define INFO_Y    32
#define HELP_X    144
#define HELP_Y    184
#define HELP_W    480
#define HELP_H    128
#define HELP_PAD  8
#define CLOSE_X   536
#define CLOSE_W   80
#define BUTTON_Y  333
#define ROW       16

/* ob_spec of a box: the frame's thickness in bits 16..23, inside positive,
 * then the colour word; 0x1100 = black frame and text, hollow. */
#define ROOT_SPEC  0x00001100L
#define FRAME_SPEC 0x00011100L

/* Root, topics, heading, two objects per line, help box, Close. */
#define MAX_OBJ (1 + CP_MAX_PAGES + 1 + 2 * CP_INFO_LINES + 1 + CP_HELP_LINES + 1)

OBJECT cp_tree[MAX_OBJ];
static short nobj;
static short close_obj;
static short cell_w = 8, cell_h = 16;

static cp_page *listed[CP_MAX_PAGES];
static short nlisted;
static short topic_obj[CP_MAX_PAGES];

static char heading[TOPIC_W / 8 + 1];
static char value[CP_INFO_LINES][CP_VALUE_CHARS + 1];

void cp_set_cell(short wchar, short hchar)
{
    cell_w = wchar;
    cell_h = hchar;
}

/* Append an object as the last child of `parent` (-1 = the root itself),
 * position relative to the parent, in units of the 8x16 raster. */
static short add(short parent, short type, short flags, short x, short y,
                 short w, short h)
{
    short idx = nobj++;
    OBJECT *o = &cp_tree[idx];

    o->ob_next = parent;
    o->ob_head = o->ob_tail = -1;
    o->ob_type = (unsigned short)type;
    o->ob_flags = (unsigned short)flags;
    o->ob_state = OS_NORMAL;
    o->ob_x = (short)((long)x * cell_w / 8);
    o->ob_y = (short)((long)y * cell_h / 16);
    o->ob_width = (short)((long)w * cell_w / 8);
    o->ob_height = (short)((long)h * cell_h / 16);
    if (parent >= 0) {
        OBJECT *p = &cp_tree[parent];
        if (p->ob_head < 0)
            p->ob_head = idx;
        else
            cp_tree[p->ob_tail].ob_next = idx;
        p->ob_tail = idx;
    }
    return idx;
}

static short add_box(short parent, long spec, short x, short y, short w, short h)
{
    short idx = add(parent, G_BOX, OF_FL3DBAK, x, y, w, h);
    cp_tree[idx].ob_spec.index = spec;
    return idx;
}

static short add_text(short parent, short type, short flags, const char *s,
                      short x, short y, short w)
{
    short idx = add(parent, type, flags, x, y, w, ROW);
    cp_tree[idx].ob_spec.free_string = (char *)s;
    return idx;
}

short cp_list_pages(cp_page *const all[], short n)
{
    char probe[CP_VALUE_CHARS + 1];
    short i, k;

    nlisted = 0;
    for (i = 0; i < n && nlisted < CP_MAX_PAGES; i++) {
        const cp_page *p = all[i];
        if (p->abi != CP_PAGE_ABI || p->size != (short)sizeof(cp_page))
            continue;
        for (k = 0; k < p->ninfos; k++) {
            if (p->infos[k].id != CP_INFO_GAP
                && plat_info(p->infos[k].id, probe, (short)sizeof(probe))) {
                listed[nlisted++] = all[i];
                break;
            }
        }
    }
    return nlisted;
}

void cp_build(short sel)
{
    const cp_page *p = listed[sel];
    short i, k, row, help;

    nobj = 0;
    add_box(-1, ROOT_SPEC, 0, 0, WORK_W, WORK_H);

    for (i = 0; i < nlisted; i++) {
        topic_obj[i] = add_text(0, G_BUTTON, OF_SELECTABLE | OF_FL3DACT,
                                listed[i]->title, TOPIC_X,
                                (short)(TOPIC_Y + i * TOPIC_DY), TOPIC_W);
        if (i == sel)
            cp_tree[topic_obj[i]].ob_state |= OS_SELECTED;
    }

    for (k = 0; p->title[k] && k < (short)sizeof(heading) - 1; k++) {
        char c = p->title[k]; /* the titles are plain ASCII */
        heading[k] = c >= 'a' && c <= 'z' ? (char)(c - 'a' + 'A') : c;
    }
    heading[k] = '\0';
    add_text(0, G_STRING, OF_NONE, heading, PAGE_X, 0, (short)(k * 8));

    /* The lines this platform answers. A gap stands only between two lines. */
    row = 0;
    for (i = 0; i < p->ninfos && row < CP_INFO_LINES; i++) {
        if (p->infos[i].id == CP_INFO_GAP) {
            if (row > 0)
                row++;
            continue;
        }
        if (!plat_info(p->infos[i].id, value[row], CP_VALUE_CHARS + 1))
            continue;
        k = (short)(INFO_Y + row * ROW);
        add_text(0, G_STRING, OF_NONE, p->infos[i].label, PAGE_X, k,
                 CP_LABEL_CHARS * 8);
        add_text(0, G_STRING, OF_NONE, value[row],
                 PAGE_X + CP_LABEL_CHARS * 8, k, CP_VALUE_CHARS * 8);
        row++;
    }

    help = add_box(0, FRAME_SPEC, HELP_X, HELP_Y, HELP_W, HELP_H);
    for (i = 0; i < p->nintro && i < CP_HELP_LINES; i++)
        add_text(help, G_STRING, OF_NONE, p->intro[i], HELP_PAD,
                 (short)(HELP_PAD + i * ROW), CP_HELP_CHARS * 8);

    close_obj = add_text(0, G_BUTTON, OF_SELECTABLE | OF_FL3DACT, "Close",
                         CLOSE_X, BUTTON_Y, CLOSE_W);
    cp_tree[nobj - 1].ob_flags |= OF_LASTOB;
}

short cp_hit(short obj, short *index)
{
    short i;

    if (obj == close_obj)
        return CP_HIT_CLOSE;
    for (i = 0; i < nlisted; i++) {
        if (obj == topic_obj[i]) {
            *index = i;
            return CP_HIT_TOPIC;
        }
    }
    return CP_HIT_NONE;
}
