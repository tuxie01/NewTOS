/*
 * draw.c -- builds the object tree of the Control Panel's window from the
 * table of a page. Layout: docs/analysis/control-panel-design-2026-12-22.md
 * section 6, "Pixel raster of the work area", given for an 8x16 font and
 * scaled to the cell size graf_handle() reports.
 */
#include "draw.h"
#include "model.h"
#include "text.h"
#include "../platform/plat.h"

#define WORK_W    632
#define WORK_H    356
#define TOPIC_X   8
#define TOPIC_Y   16
#define TOPIC_DY  32
#define TOPIC_W   128
#define PAGE_X    160
#define BLOCK_Y   24
#define BLOCK_DY  48  /* a setting: name line, button line, free line */
#define HELP_X    144
#define HELP_Y    184
#define HELP_W    480
#define HELP_H    124
#define HELP_PAD  8
#define HELP_PAD_Y ((HELP_H - CP_HELP_LINES * ROW) / 2)
#define STATUS_X  144
#define STATUS_Y  310
#define SAVE_X    144
#define UNDO_X    240
#define CLOSE_X   536
#define BUTTON_W  80
#define BUTTON_Y  333
#define ROW       16
#define EDGE      3   /* a 3D button's edge and outline, outside the object */
#define FREE      2   /* free rows between a text and a frame, at least */

/* The buttons of a setting below its name. The descenders of a text use the
 * last row of its cell. */
#define CHOICE_DY (ROW + FREE + EDGE)

/* The last information line above the help box. */
#define INFO_FREE 4

/* A choice button is as wide as its text and 3 characters, the next one
 * begins 2 characters after it. */
#define CHOICE_PAD 3
#define CHOICE_GAP 2

/* A line of buttons that would pass the right edge of the help box that way
 * gets narrower buttons and gaps, not shorter texts: 2 characters, 12 pixels. */
#define TIGHT_PAD 2
#define TIGHT_GAP 12

/* ob_spec of a box: the frame's thickness in bits 16..23, inside positive,
 * then the colour word; 0x1100 = black frame and text, hollow. */
#define ROOT_SPEC  0x00001100L
#define FRAME_SPEC 0x00011100L

/* Root, topics, heading, name and value and buttons per setting, two objects
 * per line, help box, status line, Save, Undo, Close. */
#define MAX_OBJ (1 + CP_MAX_PAGES + 1 + CP_SETTINGS * (2 + CP_CHOICES) \
                 + 2 * CP_INFO_LINES + 1 + CP_HELP_LINES + 1 + 3)

OBJECT cp_tree[MAX_OBJ];
static short nobj;
static short save_obj, undo_obj, close_obj, status_obj, help_obj;
static short cell_w = 8, cell_h = 16;

static cp_page *listed[CP_MAX_PAGES];
static short nlisted;
static short topic_obj[CP_MAX_PAGES];

static char heading[TOPIC_W / 8 + 1];
static char value[CP_INFO_LINES][CP_VALUE_CHARS + 1];

/* The settings of the page that are shown. */
static const cp_setting *shown[CP_SETTINGS];
static short nshown;
static short name_obj[CP_SETTINGS], choice_obj[CP_SETTINGS][CP_CHOICES];
static char now_text[CP_SETTINGS][CP_VALUE_CHARS + 1];
static short now_len[CP_SETTINGS];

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

static short text_len(const char *s)
{
    short n = 0;

    while (s[n])
        n++;
    return n;
}

static short applies(const cp_page *p)
{
    char probe[CP_VALUE_CHARS + 1];
    short k;

    for (k = 0; k < p->nsettings; k++)
        if (plat_setting(p->settings[k].id))
            return 1;
    for (k = 0; k < p->ninfos; k++)
        if (p->infos[k].id != CP_INFO_GAP
            && plat_info(p->infos[k].id, probe, (short)sizeof(probe)))
            return 1;
    return 0;
}

short cp_list_pages(cp_page *const all[], short n)
{
    short i;

    nlisted = 0;
    for (i = 0; i < n && nlisted < CP_MAX_PAGES; i++)
        if (all[i]->abi == CP_PAGE_ABI && all[i]->size == (short)sizeof(cp_page)
            && applies(all[i]))
            listed[nlisted++] = all[i];
    return nlisted;
}

short cp_has_settings(void)
{
    short i, k;

    for (i = 0; i < nlisted; i++)
        for (k = 0; k < listed[i]->nsettings; k++)
            if (plat_setting(listed[i]->settings[k].id))
                return 1;
    return 0;
}

/* Name, running value and buttons of the next setting of the page. */
static void add_setting(const cp_setting *s)
{
    short n = nshown++, y = (short)(BLOCK_Y + n * BLOCK_DY), x = PAGE_X;
    short i, w, cap = CP_VALUE_CHARS + 1;
    short pad = CHOICE_PAD, gap = CHOICE_GAP * 8, end = PAGE_X - CHOICE_GAP * 8;
    long running;

    shown[n] = s;
    name_obj[n] = add_text(0, G_STRING, OF_NONE, s->label, PAGE_X, y,
                           CP_LABEL_CHARS * 8);
    now_len[n] = cp_str(now_text[n], cap, 0, "Now: ");
    switch (plat_running(s->id, &running)) {
    case CP_RUN_VALUE:
        now_len[n] = cp_value_text(now_text[n], cap, now_len[n], s, running);
        break;
    case CP_RUN_NONE:
        now_len[n] = cp_str(now_text[n], cap, now_len[n], "-");
        break;
    case CP_RUN_DENIED:
        now_len[n] = cp_str(now_text[n], cap, now_len[n], "Firmware (max denied)");
        break;
    default:
        now_len[n] = cp_str(now_text[n], cap, now_len[n], "not available");
    }
    add_text(0, G_STRING, OF_NONE, now_text[n], PAGE_X + CP_LABEL_CHARS * 8, y,
             CP_VALUE_CHARS * 8);
    for (i = 0; i < s->nchoices && i < CP_CHOICES; i++)
        end = (short)(end + gap + (text_len(s->choice[i]) + pad) * 8);
    if (end > HELP_X + HELP_W) {
        pad = TIGHT_PAD;
        gap = TIGHT_GAP;
    }
    for (i = 0; i < s->nchoices && i < CP_CHOICES; i++) {
        w = (short)((text_len(s->choice[i]) + pad) * 8);
        choice_obj[n][i] = add_text(0, G_BUTTON,
                                    OF_SELECTABLE | OF_RBUTTON | OF_FL3DACT,
                                    s->choice[i], x, (short)(y + CHOICE_DY), w);
        x = (short)(x + w + gap);
    }
}

/* Below the settings, with a free line; three of them leave no room for that:
 * then right above the help box. */
static short info_y(short lines)
{
    short y = (short)(BLOCK_Y + nshown * BLOCK_DY);
    short last = (short)(HELP_Y - lines * ROW - INFO_FREE);

    return nshown > 0 && y > last ? last : y;
}

void cp_build(short sel)
{
    const cp_page *p = listed[sel];
    const char *line;
    short i, k, y, row, first;

    nobj = 0;
    nshown = 0;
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

    for (i = 0; i < p->nsettings && nshown < CP_SETTINGS; i++)
        if (plat_setting(p->settings[i].id))
            add_setting(&p->settings[i]);

    /* The lines this platform answers. A gap stands only between two lines. */
    first = nobj;
    row = 0;
    for (i = 0; i < p->ninfos && row < CP_INFO_LINES; i++) {
        if (p->infos[i].id == CP_INFO_GAP) {
            if (row > 0)
                row++;
            continue;
        }
        if (!plat_info(p->infos[i].id, value[row], CP_VALUE_CHARS + 1))
            continue;
        k = (short)(row * ROW);
        add_text(0, G_STRING, OF_NONE, p->infos[i].label, PAGE_X, k,
                 CP_LABEL_CHARS * 8);
        add_text(0, G_STRING, OF_NONE, value[row],
                 PAGE_X + CP_LABEL_CHARS * 8, k, CP_VALUE_CHARS * 8);
        row++;
    }
    y = (short)((long)info_y(row) * cell_h / 16);
    for (i = first; i < nobj; i++)
        cp_tree[i].ob_y = (short)(cp_tree[i].ob_y + y);

    help_obj = add_box(0, FRAME_SPEC, HELP_X, HELP_Y, HELP_W, HELP_H);
    for (i = 0; i < CP_HELP_LINES; i++) {
        line = i < p->nintro ? p->intro[i]
               : i > p->nintro ? ""
               : nshown > 0 ? CP_HINT_SETTINGS : CP_HINT_FACTS;
        add_text(help_obj, G_STRING, OF_NONE, line, HELP_PAD,
                 (short)(HELP_PAD_Y + i * ROW), CP_HELP_CHARS * 8);
    }

    save_obj = undo_obj = status_obj = -1;
    if (cp_has_settings()) {
        status_obj = add_text(0, G_STRING, OF_NONE, "", STATUS_X, STATUS_Y,
                              CP_HELP_CHARS * 8);
        save_obj = add_text(0, G_BUTTON, OF_SELECTABLE | OF_FL3DACT, "Save",
                            SAVE_X, BUTTON_Y, BUTTON_W);
        undo_obj = add_text(0, G_BUTTON, OF_SELECTABLE | OF_FL3DACT, "Undo",
                            UNDO_X, BUTTON_Y, BUTTON_W);
    }
    close_obj = add_text(0, G_BUTTON, OF_SELECTABLE | OF_FL3DACT, "Close",
                         CLOSE_X, BUTTON_Y, BUTTON_W);
    cp_tree[nobj - 1].ob_flags |= OF_LASTOB;
    cp_update();
}

void cp_update(void)
{
    short n, i, known = cp_file_ok(), cap = CP_VALUE_CHARS + 1;

    for (n = 0; n < nshown; n++) {
        const cp_setting *s = shown[n];
        long next = known ? cp_next(s->id) : 0;
        short found = 0;

        for (i = 0; i < s->nchoices && i < CP_CHOICES; i++) {
            OBJECT *o = &cp_tree[choice_obj[n][i]];
            o->ob_state = known ? OS_NORMAL : OS_DISABLED;
            if (known && s->value[i] == next) {
                o->ob_state = OS_SELECTED;
                found = 1;
            }
        }
        now_text[n][now_len[n]] = '\0';
        if (known && !found) {
            i = cp_str(now_text[n], cap, now_len[n], ", next: ");
            cp_value_text(now_text[n], cap, i, s, next);
        }
    }
    if (status_obj >= 0) {
        cp_tree[status_obj].ob_spec.free_string = (char *)cp_status(nshown > 0);
        cp_tree[save_obj].ob_state = known ? OS_NORMAL : OS_DISABLED;
    }
}

const cp_setting *cp_shown(short index)
{
    return shown[index];
}

void cp_show_help(short index)
{
    const cp_setting *s = shown[index];
    short i, line = cp_tree[help_obj].ob_head;

    for (i = 0; i < CP_HELP_LINES; i++, line = cp_tree[line].ob_next)
        cp_tree[line].ob_spec.free_string =
            (char *)(i < s->nhelp ? s->help[i] : "");
}

short cp_hit(short obj, short *index, short *choice)
{
    short i, k;

    if (obj <= 0)
        return CP_HIT_NONE;
    if (obj == close_obj)
        return CP_HIT_CLOSE;
    if (obj == save_obj)
        return CP_HIT_SAVE;
    if (obj == undo_obj)
        return CP_HIT_UNDO;
    for (i = 0; i < nlisted; i++) {
        if (obj == topic_obj[i]) {
            *index = i;
            return CP_HIT_TOPIC;
        }
    }
    for (i = 0; i < nshown; i++) {
        *index = i;
        if (obj == name_obj[i])
            return CP_HIT_NAME;
        for (k = 0; k < shown[i]->nchoices && k < CP_CHOICES; k++) {
            if (obj == choice_obj[i][k]) {
                *choice = k;
                return CP_HIT_CHOICE;
            }
        }
    }
    return CP_HIT_NONE;
}

void cp_area(short part, short index, GRECT *r)
{
    short x = HELP_X, y, h;

    if (part == CP_AREA_SETTING) {
        x = PAGE_X - EDGE;
        y = (short)(BLOCK_Y + index * BLOCK_DY);
        h = CHOICE_DY + ROW + EDGE;
    } else if (part == CP_AREA_HELP) {
        y = HELP_Y;
        h = HELP_H;
    } else {
        y = STATUS_Y;
        h = ROW;
    }
    r->g_x = (short)(cp_tree[0].ob_x + (long)x * cell_w / 8);
    r->g_y = (short)(cp_tree[0].ob_y + (long)y * cell_h / 16);
    r->g_w = (short)(cp_tree[0].ob_x + cp_tree[0].ob_width - r->g_x);
    r->g_h = (short)((long)h * cell_h / 16);
}
