/*
 * draw.c -- builds what the Control Panel's window shows from the table of a
 * page: the list on the left, the page on the right. The look is the approved
 * picture in docs/analysis/cpanel09-look-2026-12-22/; the measures are listed
 * in docs/analysis/control-panel-design-2026-12-22.md section 6, "Pixel raster
 * of the work area", for an 8x16 font. The items are plain data, core/paint.c
 * puts them on the screen.
 */
#include "draw.h"
#include "model.h"
#include "text.h"
#include "../platform/plat.h"

#define CHAR 8
#define ROW  16

/* The list. */
#define LIST_W    172
#define TOPIC_H   57
#define TOPIC_DY  58 /* a row and its separator */
#define ICON_X    8
#define ICON_Y    14
#define TOPIC_X   47
#define TOPIC_TY  20

/* The page. */
#define PAGE_X    185
#define PAGE_R    618 /* first pixel right of it */
#define HEAD_Y    4
#define RULE_Y    26
#define BLOCK_Y   34
#define BLOCK_DY  48  /* a setting: name line, bar, free rows         */
#define TIGHT_DY  44  /* the same with three settings on the page     */
#define BAR_DY    18
#define BAR_H     22
#define BAR_PAD   9   /* left of a choice's text; its frames included, */
#define BAR_EXTRA 17  /* a choice is this much wider than its text     */
#define INFO_DY   46  /* from the last setting's name to the first line */
#define NOW_X     417 /* values; a long one begins further left        */

/* The help box follows the lines, but does not begin above HELP_Y. */
#define HELP_Y     158
#define HELP_GAP   6
#define HELP_PAD_X 8
#define HELP_PAD_Y 3
#define HELP_TITLE 17 /* from the title to the first line */
#define HELP_FOOT  6

/* The footer, counted from the lower edge of the work area. */
#define FOOT_RULE 33
#define FOOT_TEXT 24
#define FOOT_BTN  27
#define BUTTON_W  72
#define BUTTON_TY 3
#define SAVE_X    378
#define UNDO_X    462
#define CLOSE_X   546
#define DETAIL_DY 18  /* the status detail, a line above the rule */

#define WORK_H     381
#define WORK_H_LOW 356

/* Ground, divider; per page row, icon, name, separator; heading and rule; per
 * setting name, value and two per choice; two per line; help box, title and
 * lines; status, detail, rule and two per button. */
#define MAX_ITEMS (2 + 4 * CP_MAX_PAGES + 2 + CP_SETTINGS * (2 + 2 * CP_CHOICES) \
                   + 2 * CP_INFO_LINES + 2 + CP_HELP_LINES + 3 + 6)

cp_item cp_items[MAX_ITEMS];
short cp_nitems;

static short cell_w = CHAR, cell_h = ROW, low;

static cp_page *listed[CP_MAX_PAGES];
static short nlisted, page;

static short pressed; /* CP_HIT_... of the button held down */
static short helped;  /* the setting explained, -1 = the page's own text */
static short help_y;

/* The settings of the page that are shown, with what the system runs with. */
static const cp_setting *shown[CP_SETTINGS];
static short nshown;
static char now_text[CP_SETTINGS][CP_VALUE_CHARS + 1];
static short now_len[CP_SETTINGS];

/* Its lines. label 0 = a gap. */
static const char *info_label[CP_INFO_LINES];
static char info_value[CP_INFO_LINES][CP_VALUE_CHARS + 1];
static short ninfos;

void cp_set_cell(short wchar, short hchar)
{
    cell_w = wchar;
    cell_h = hchar;
}

short cp_scale_x(short x)
{
    return (short)((long)x * cell_w / CHAR);
}

short cp_scale_y(short y)
{
    return (short)((long)y * cell_h / ROW);
}

void cp_set_low(short yes)
{
    low = yes;
}

/* In units of the 8x16 raster. */
static short work_h(void)
{
    if (cp_has_settings())
        return WORK_H + DETAIL_DY;
    return low ? WORK_H_LOW : WORK_H;
}

short cp_work_h(void)
{
    return cp_scale_y(work_h());
}

static short text_len(const char *s)
{
    short n = 0;

    while (s[n])
        n++;
    return n;
}

static cp_item *add(short kind, short x, short y, short w, short h)
{
    static const cp_item empty;
    cp_item *o = &cp_items[cp_nitems++];

    *o = empty;
    o->kind = kind;
    o->x = x;
    o->y = y;
    o->w = w;
    o->h = h;
    return o;
}

static cp_item *add_box(short x, short y, short w, short h, short fill, short line)
{
    cp_item *o = add(CP_BOX, x, y, w, h);

    o->fill = fill;
    o->line = line;
    o->thick = 1;
    return o;
}

static cp_item *add_text(short x, short y, const char *s, short colour, short style)
{
    cp_item *o = add(CP_TEXT, x, y, (short)(text_len(s) * CHAR), ROW);

    o->text = s;
    o->colour = colour;
    o->style = style;
    return o;
}

/* A value beside a label. */
static void add_value(short y, const char *s)
{
    short x = (short)(PAGE_R - text_len(s) * CHAR);

    add_text(x < NOW_X ? x : NOW_X, y, s, CP_GREY, 0);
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

/* "Now ...", what the system runs with. */
static void read_running(short n)
{
    const cp_setting *s = shown[n];
    char *t = now_text[n];
    short cap = CP_VALUE_CHARS + 1, j = cp_str(t, cap, 0, "Now ");
    long running;

    switch (plat_running(s->id, &running)) {
    case CP_RUN_VALUE:
        j = cp_value_text(t, cap, j, s, running);
        break;
    case CP_RUN_NONE:
        j = cp_str(t, cap, j, "-");
        break;
    case CP_RUN_DENIED:
        j = cp_str(t, cap, j, "Firmware (max denied)");
        break;
    default:
        j = cp_str(t, cap, j, "not available");
    }
    now_len[n] = j;
}

void cp_build(short sel)
{
    const cp_page *p = listed[sel];
    short i;

    page = sel;
    helped = -1;
    pressed = CP_HIT_NONE;

    nshown = 0;
    for (i = 0; i < p->nsettings && nshown < CP_SETTINGS; i++) {
        if (plat_setting(p->settings[i].id)) {
            shown[nshown] = &p->settings[i];
            read_running(nshown++);
        }
    }

    /* The lines this platform answers. A gap stands only between two lines. */
    ninfos = 0;
    for (i = 0; i < p->ninfos && ninfos < CP_INFO_LINES; i++) {
        if (p->infos[i].id == CP_INFO_GAP) {
            if (ninfos > 0)
                info_label[ninfos++] = 0;
        } else if (plat_info(p->infos[i].id, info_value[ninfos], CP_VALUE_CHARS + 1)) {
            info_label[ninfos++] = p->infos[i].label;
        }
    }
    cp_update();
}

static void add_list(void)
{
    cp_item *o;
    short i, y;

    for (i = 0; i < nlisted; i++) {
        y = (short)(i * TOPIC_DY);
        o = add_box(0, y, LIST_W, TOPIC_H, i == page ? CP_NAVY : CP_WHITE, CP_NONE);
        o->hit = CP_HIT_TOPIC;
        o->index = i;
        o = add(CP_ICON, ICON_X, (short)(y + ICON_Y), CP_ICON_W, CP_ICON_H);
        o->page = listed[i];
        o->style = i == page ? CP_ACTIVE : 0;
        add_text(TOPIC_X, (short)(y + TOPIC_TY), listed[i]->title,
                 i == page ? CP_WHITE : CP_BLACK, 0);
        add_box(0, (short)(y + TOPIC_H), LIST_W, 1, CP_RULE, CP_NONE);
    }
    add_box(LIST_W, 0, 1, work_h(), CP_BLACK, CP_NONE);
}

static short block_y(short n)
{
    return (short)(BLOCK_Y + n * (nshown > 2 ? TIGHT_DY : BLOCK_DY));
}

/* Name, value and the joined bar of choices. */
static void add_setting(short n, short known)
{
    const cp_setting *s = shown[n];
    short y = block_y(n), x = PAGE_X, i, w, found = 0;
    long next = known ? cp_next(s->id) : 0;
    cp_item *o;

    o = add_text(PAGE_X, y, s->label, CP_BLACK, 0);
    o->hit = CP_HIT_NAME;
    o->index = n;
    for (i = 0; i < s->nchoices; i++)
        found |= known && s->value[i] == next;

    now_text[n][now_len[n]] = '\0';
    if (known && !found) {
        i = cp_str(now_text[n], CP_VALUE_CHARS + 1, now_len[n], ", next: ");
        cp_value_text(now_text[n], CP_VALUE_CHARS + 1, i, s, next);
    }
    add_value(y, now_text[n]);

    y = (short)(y + BAR_DY);
    for (i = 0; i < s->nchoices && i < CP_CHOICES; i++) {
        short chosen = known && s->value[i] == next;

        /* neighbours share a frame line */
        w = (short)(text_len(s->choice[i]) * CHAR + BAR_EXTRA);
        o = add_box(x, y, (short)(w + 1), BAR_H, chosen ? CP_NAVY : CP_WHITE, CP_BLACK);
        o->hit = CP_HIT_CHOICE;
        o->index = n;
        o->choice = i;
        add_text((short)(x + BAR_PAD), (short)(y + BUTTON_TY), s->choice[i],
                 chosen ? CP_WHITE : CP_BLACK, known ? 0 : CP_LIGHT);
        x = (short)(x + w);
    }
}

static short info_y(void)
{
    if (nshown == 0)
        return BLOCK_Y;
    return nshown > 2 ? block_y(nshown) : (short)(block_y((short)(nshown - 1)) + INFO_DY);
}

/* As high as its text. */
static void add_help(void)
{
    const cp_page *p = listed[page];
    const cp_setting *s = helped >= 0 ? shown[helped] : 0;
    short n = s ? s->nhelp : (short)(p->nintro + 1);
    short top = s ? HELP_PAD_Y + HELP_TITLE : HELP_PAD_Y, i;
    const char *line;

    add_box(PAGE_X, help_y, PAGE_R - PAGE_X, (short)(top + n * ROW + HELP_FOOT),
            CP_PALE, CP_PALE_FRAME);
    if (s)
        add_text(PAGE_X + HELP_PAD_X, (short)(help_y + HELP_PAD_Y), s->label,
                 CP_BLACK, CP_BOLD);
    for (i = 0; i < n; i++) {
        line = s ? s->help[i]
               : i < p->nintro ? p->intro[i]
               : nshown > 0 ? CP_HINT_SETTINGS : CP_HINT_FACTS;
        add_text(PAGE_X + HELP_PAD_X, (short)(help_y + top + i * ROW), line,
                 CP_BLACK, 0);
    }
}

static void add_button(short x, const char *s, short hit, short thick, short enabled)
{
    short y = (short)(work_h() - FOOT_BTN), down = pressed == hit;
    cp_item *o = add_box(x, y, BUTTON_W, BAR_H, down ? CP_NAVY : CP_WHITE, CP_BLACK);

    o->thick = thick;
    o->hit = hit;
    add_text((short)(x + (BUTTON_W - text_len(s) * CHAR) / 2),
             (short)(y + BUTTON_TY), s, down ? CP_WHITE : CP_BLACK,
             enabled ? 0 : CP_LIGHT);
}

static void add_footer(short known)
{
    short h = work_h();

    if (cp_has_settings()) {
        add_text(PAGE_X, (short)(h - FOOT_RULE - DETAIL_DY),
                 cp_status_detail(nshown > 0), CP_GREY, 0);
        add_text(PAGE_X, (short)(h - FOOT_TEXT), cp_status(), CP_GREY, 0);
        add_button(SAVE_X, "Save", CP_HIT_SAVE, 2, known);
        add_button(UNDO_X, "Undo", CP_HIT_UNDO, 1, 1);
    }
    add_box(LIST_W, (short)(h - FOOT_RULE), CP_WORK_W - LIST_W, 1, CP_BLACK, CP_NONE);
    add_button(CLOSE_X, "Close", CP_HIT_CLOSE, 1, 1);
}

void cp_update(void)
{
    short i, y, known = cp_file_ok();

    cp_nitems = 0;
    add_box(0, 0, CP_WORK_W, work_h(), CP_WHITE, CP_NONE);
    add_list();

    add_text(PAGE_X, HEAD_Y, listed[page]->title, CP_NAVY, CP_BOLD);
    add_box(PAGE_X, RULE_Y, PAGE_R - PAGE_X, 1, CP_BLACK, CP_NONE);
    for (i = 0; i < nshown; i++)
        add_setting(i, known);
    y = info_y();
    for (i = 0; i < ninfos; i++, y = (short)(y + ROW)) {
        if (info_label[i]) {
            add_text(PAGE_X, y, info_label[i], CP_BLACK, 0);
            add_value(y, info_value[i]);
        }
    }
    help_y = (short)(y + HELP_GAP);
    if (help_y < HELP_Y)
        help_y = HELP_Y;
    add_help();
    add_footer(known);
}

const cp_setting *cp_shown(short index)
{
    return shown[index];
}

void cp_show_help(short index)
{
    helped = index;
    cp_update();
}

void cp_press(short hit)
{
    pressed = hit;
    cp_update();
}

short cp_hit(short x, short y, short *index, short *choice)
{
    short i;

    for (i = 0; i < cp_nitems; i++) {
        const cp_item *o = &cp_items[i];

        if (o->hit != CP_HIT_NONE
            && x >= cp_scale_x(o->x) && x < cp_scale_x((short)(o->x + o->w))
            && y >= cp_scale_y(o->y) && y < cp_scale_y((short)(o->y + o->h))) {
            *index = o->index;
            *choice = o->choice;
            return o->hit;
        }
    }
    return CP_HIT_NONE;
}

void cp_area(short part, short index, GRECT *r)
{
    short x = LIST_W + 1, y = 0, w = CP_WORK_W - LIST_W - 1, h = work_h();
    short rule = (short)(h - FOOT_RULE);

    switch (part) {
    case CP_AREA_ALL:
        x = 0;
        w = CP_WORK_W;
        break;
    case CP_AREA_TOPIC:
        x = 0;
        y = (short)(index * TOPIC_DY);
        w = LIST_W;
        h = TOPIC_H;
        break;
    case CP_AREA_SETTING:
        y = block_y(index);
        h = BAR_DY + BAR_H;
        break;
    case CP_AREA_HELP:
        y = help_y;
        h = (short)(rule - (cp_has_settings() ? DETAIL_DY : 0) - help_y);
        break;
    case CP_AREA_DETAIL:
        y = (short)(rule - DETAIL_DY);
        h = DETAIL_DY;
        break;
    case CP_AREA_STATUS: /* left of the buttons */
        y = (short)(rule + 1);
        w = SAVE_X - LIST_W - 1;
        h = FOOT_RULE - 1;
        break;
    case CP_AREA_BUTTON:
        x = index == CP_HIT_SAVE ? SAVE_X : index == CP_HIT_UNDO ? UNDO_X : CLOSE_X;
        y = (short)(h - FOOT_BTN);
        w = BUTTON_W;
        h = BAR_H;
        break;
    }
    r->g_x = cp_scale_x(x);
    r->g_y = cp_scale_y(y);
    r->g_w = (short)(cp_scale_x((short)(x + w)) - r->g_x);
    r->g_h = (short)(cp_scale_y((short)(y + h)) - r->g_y);
}
