/*
 * cpanel-host.c -- host test of the Control Panel's page listing, window items
 * and settings (core/draw.c, core/model.c, core/text.c, pages/pg_*.c) against a
 * fake platform. Run by
 * sdk/run-host-tests.sh. No system headers: gemlib's and mintlib's are the
 * ones under test here.
 */
#include <gem.h>
#include "../core/draw.h"
#include "../core/model.h"
#include "../core/text.h"
#include "../platform/plat.h"

extern int printf(const char *fmt, ...);

static int checks, failed;

#define CHECK(c) do { checks++; if (!(c)) { failed++; \
    printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static int same(const char *a, const char *b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}

static int len(const char *s)
{
    int n = 0;
    while (s[n])
        n++;
    return n;
}

/* The fake platform answers the ids whose bit is set. */
static unsigned answers;

short plat_info(short id, char *dst, short cap)
{
    if (!(answers & (1u << id)))
        return 0;
    if ((id == CP_INFO_RESOLUTION && plat_setting(CP_SET_RESOLUTION))
        || (id == CP_INFO_PLANES && plat_setting(CP_SET_PLANES)))
        return 0; /* as on NewTOS: the setting shows it */
    cp_str(dst, cap, 0, "a value that is longer than the whole value column");
    return 1;
}

/* The fake platform's settings: which exist, the running values, the file. */
static unsigned has;
static short run_state = CP_RUN_VALUE;
static long running[CP_SET_COUNT], in_file[CP_SET_COUNT];
static short load_status, save_ok, saves;

short plat_setting(short id)
{
    return (has >> id) & 1;
}

short plat_running(short id, long *v)
{
    if (run_state == CP_RUN_VALUE)
        *v = running[id];
    return run_state;
}

short plat_load(long next[], short *status)
{
    int i;

    *status = load_status;
    if (load_status != CP_FILE_READ && load_status != CP_FILE_MISSING)
        return 0;
    for (i = 0; i < CP_SET_COUNT; i++)
        next[i] = in_file[i];
    return 1;
}

short plat_save(const long next[])
{
    int i;

    saves++;
    if (!save_ok)
        return 0;
    for (i = 0; i < CP_SET_COUNT; i++)
        in_file[i] = next[i];
    load_status = CP_FILE_READ;
    return save_ok;
}

static cp_page *all[] = {
    &pg_system, &pg_cpu, &pg_display, &pg_memory, &pg_sdcard, &pg_input
};
enum { PG_SYSTEM, PG_CPU, PG_DISPLAY, PG_MEMORY, PG_SDCARD, PG_INPUT };
#define NPAGES ((short)(sizeof(all) / sizeof(all[0])))

/* The work area at 8x16 (design section 6, "Pixel raster of the work area"). */
#define LIST_W 172
#define PAGE_X 185
#define PAGE_R 618

static int right(const cp_item *o) { return o->x + o->w; }
static int below(const cp_item *o) { return o->y + o->h; }

static int inside(const cp_item *in, const cp_item *o)
{
    return in->x >= o->x && right(in) <= right(o) && in->y >= o->y
           && below(in) <= below(o);
}

static int apart(const cp_item *a, const cp_item *b, int free)
{
    return right(a) + free <= b->x || right(b) + free <= a->x
           || below(a) + free <= b->y || below(b) + free <= a->y;
}

#define FREE 2 /* pixels between a frame and a text or another frame */

static int button(const cp_item *o)
{
    return o->hit == CP_HIT_SAVE || o->hit == CP_HIT_UNDO || o->hit == CP_HIT_CLOSE;
}

/* Every item lies in the work area, a text in one of the columns. A text (taken
 * as its whole cells, descenders use the last row) has FREE pixels to every
 * frame and line, whether it stands inside or outside, and never meets another
 * text. Frames have the same distance from each other; the choices of a setting
 * share a line. Only "Save" has a frame of 2 pixels: above it is the empty top
 * row of the cell, and none of the button texts has a descender. */
static void geometry(void)
{
    const cp_item *ground = &cp_items[0];
    short i, k;

    CHECK(ground->x == 0 && ground->y == 0 && ground->w == CP_WORK_W);
    CHECK(ground->h == cp_work_h());
    for (i = 1; i < cp_nitems; i++) {
        const cp_item *a = &cp_items[i];

        CHECK(inside(a, ground));
        if (a->kind == CP_TEXT) {
            CHECK(a->w == len(a->text) * 8 && a->h == 16);
            CHECK((a->x >= 47 && right(a) <= LIST_W - FREE)
                  || (a->x >= PAGE_X && right(a) <= PAGE_R));
        }
        for (k = (short)(i + 1); k < cp_nitems; k++) {
            const cp_item *b = &cp_items[k];
            const cp_item *t = a->kind == CP_TEXT ? a : b, *o = t == a ? b : a;

            if (t->kind == CP_TEXT && t->w == 0)
                continue;
            if (a->kind == CP_TEXT && b->kind == CP_TEXT) {
                CHECK(apart(a, b, 0));
            } else if (t->kind == CP_TEXT && o->kind == CP_BOX) {
                int e = o->line == CP_NONE ? 0 : o->thick;
                if (o->hit == CP_HIT_TOPIC)
                    CHECK(inside(t, o) || apart(t, o, FREE));
                else if (inside(t, o))
                    CHECK(t->x - o->x >= e + FREE && right(o) - right(t) >= e + FREE
                          && t->y - o->y >= e + (e > 1 ? 1 : FREE)
                          && below(o) - below(t) >= e + (e > 1 ? 1 : FREE));
                else
                    CHECK(apart(t, o, FREE));
            } else if (a->kind == CP_BOX && b->kind == CP_BOX
                       && a->line != CP_NONE && b->line != CP_NONE) {
                if (a->hit == CP_HIT_CHOICE && b->hit == CP_HIT_CHOICE
                    && a->index == b->index)
                    CHECK(b->choice != a->choice + 1 || b->x == right(a) - 1);
                else
                    CHECK(apart(a, b, FREE));
            }
        }
    }
}

/* The outer window fits a 640 pixel wide screen of `lines` lines below the menu
 * bar. NewTOS with the 8x16 font: the menu bar is gl_hbox = 16 + 3 lines
 * (tos-api/src/aes/graf.rs, gl_hbox), a window with name, closer and mover has
 * a border of 1 pixel left, right and below, and gl_hbox + 2 * ADJ3DSTD = 23 on
 * top (tos-api/src/aes/window.rs, borders). */
static void window_fits(int lines)
{
    CHECK(1 + CP_WORK_W + 1 <= 640);
    CHECK(23 + cp_work_h() + 1 <= lines - 19);
}

/* The page's text `s` (not one of the list), 0 = none. */
static const cp_item *text(const char *s)
{
    short i;

    for (i = 1; i < cp_nitems; i++)
        if (cp_items[i].kind == CP_TEXT && cp_items[i].x >= PAGE_X
            && same(cp_items[i].text, s))
            return &cp_items[i];
    return 0;
}

static int at(const char *s, int x, int y)
{
    const cp_item *t = text(s);

    return t && t->x == x && t->y == y;
}

/* A click in the middle of text `s`. */
static int click(const char *s, short *index, short *choice)
{
    const cp_item *t = text(s);

    return t ? cp_hit((short)(t->x + t->w / 2), (short)(t->y + 8), index, choice) : -1;
}

static const cp_item *help_box(void)
{
    short i;

    for (i = 0; i < cp_nitems; i++)
        if (cp_items[i].fill == CP_PALE)
            return &cp_items[i];
    return 0;
}

static const cp_setting *setting(short id)
{
    short i, k;

    for (i = 0; i < NPAGES; i++)
        for (k = 0; k < all[i]->nsettings; k++)
            if (all[i]->settings[k].id == id)
                return &all[i]->settings[k];
    return 0;
}

/* The longest line of an alert's text; its lines are counted. */
static int longest_line(const char *a, int *lines)
{
    int n = 0, max = 0;

    *lines = 1;
    for (a += 4; *a != ']'; a++) { /* behind "[2][" */
        if (*a == '|') {
            ++*lines;
            n = 0;
        } else if (++n > max) {
            max = n;
        }
    }
    return max;
}

/* The page's n-th setting: the number of the filled choice, -1 = none. */
static int selected(short n)
{
    int sel = -1;
    short i;

    for (i = 0; i < cp_nitems; i++) {
        if (cp_items[i].hit == CP_HIT_CHOICE && cp_items[i].index == n
            && cp_items[i].fill == CP_NAVY) {
            CHECK(sel == -1);
            sel = cp_items[i].choice;
        }
    }
    return sel;
}

static int same_item(const cp_item *a, const cp_item *b)
{
    return a->kind == b->kind && a->x == b->x && a->y == b->y && a->w == b->w
           && a->h == b->h && a->line == b->line && a->fill == b->fill
           && a->colour == b->colour && a->style == b->style
           && (a->text == b->text || (a->text && b->text && same(a->text, b->text)));
}

/* Every item of a[] that b[] does not have lies in one of the areas. */
static void difference_inside(const cp_item *a, short na, const cp_item *b, short nb,
                              const GRECT *area, int nareas)
{
    short i, k;

    for (i = 0; i < na; i++) {
        for (k = 0; k < nb && !same_item(&a[i], &b[k]); k++)
            ;
        if (k == nb) {
            const cp_item *o = &a[i];
            for (k = 0; k < nareas; k++)
                if (o->x >= area[k].g_x && right(o) <= area[k].g_x + area[k].g_w
                    && o->y >= area[k].g_y && below(o) <= area[k].g_y + area[k].g_h)
                    break;
            CHECK(k < nareas);
        }
    }
}

/* What a click on choice c of setting n draws again (core/panel.c, on_button)
 * covers all that changes. */
static void choice_is_redrawn(short n, short c)
{
    static cp_item old[200];
    static const short part[] = {
        CP_AREA_SETTING, CP_AREA_DETAIL, CP_AREA_STATUS, CP_AREA_HELP
    };
    const cp_setting *s = cp_shown(n);
    long before = cp_next(s->id);
    GRECT area[4];
    short i, k, nold;

    for (k = 0; k < cp_nitems; k++)
        old[k] = cp_items[k];
    nold = cp_nitems;
    cp_choose(s->id, s->value[c]);
    cp_show_help(n);
    for (i = 0; i < 4; i++)
        cp_area(part[i], n, &area[i]);
    difference_inside(cp_items, cp_nitems, old, nold, area, 4);
    difference_inside(old, nold, cp_items, cp_nitems, area, 4);
    cp_choose(s->id, before);
    cp_show_help(n);
}

/* The status in the footer and the line above it, as a page with settings shows
 * them after cp_update(). */
static int status(const char *state, const char *detail)
{
    cp_update();
    geometry();
    return same(cp_status(), state) && same(cp_status_detail(1), detail)
           && at(state, PAGE_X, cp_work_h() - 24)
           && at(detail, PAGE_X, cp_work_h() - 51);
}

/* The Display page: the resolution as a setting and as a line. */
static void test_display(void)
{
    static const struct { long next; const char *text; } other[] = {
        { CP_SCREEN(1920, 1200),   "Now 1920 x 1080, next: 1920 x 1200" },
        { CP_SCREEN_AUTO,          "Now 1920 x 1080, next: automatic" },
        { CP_SCREEN_UNKNOWN,       "Now 1920 x 1080, next: unknown" },
        { CP_SCREEN_NOT_SET,       "Now 1920 x 1080, next: not set" },
        { CP_SCREEN_MODE(1, 107),  "Now 1920 x 1080, next: CEA 107" },
        { CP_SCREEN_MODE(2, 87),   "Now 1920 x 1080, next: DMT 87" },
        { CP_SCREEN_MODE(2, 0),    "Now 1920 x 1080, next: DMT 0" },
    };
    const cp_setting *s = setting(CP_SET_RESOLUTION);
    const cp_item *t;
    int x = PAGE_X;
    short i;

    cp_build(PG_DISPLAY);
    CHECK(at("Display", PAGE_X, 4));
    CHECK(at("Colour depth", PAGE_X, 34));
    CHECK(at("Now 16-plane high colour", 417, 34));
    CHECK(at("Resolution", PAGE_X, 82));
    CHECK(at("Screen memory", PAGE_X, 128));
    CHECK(at("GPU memory", PAGE_X, 144));
    CHECK(selected(0) == 0 && selected(1) == 0);
    CHECK(at("Now 1920 x 1080", 417, 82));

    /* the joined bar of the picture */
    CHECK(s->nchoices == 5);
    for (i = 0; i < s->nchoices; i++) {
        t = text(s->choice[i]);
        CHECK(t && t->x == x + 9 && t->y == 103);
        x += len(s->choice[i]) * 8 + 17;
    }
    CHECK(x + 1 == PAGE_X + 414);

    /* what the file says and no button does */
    for (i = 0; i < (short)(sizeof(other) / sizeof(other[0])); i++) {
        in_file[CP_SET_RESOLUTION] = other[i].next;
        cp_undo();
        cp_build(PG_DISPLAY);
        CHECK(selected(1) == -1 && text(other[i].text));
        geometry();
    }

    /* saving: the status line names the file that was replaced */
    in_file[CP_SET_RESOLUTION] = CP_SCREEN(1920, 1080);
    cp_undo();
    cp_choose(CP_SET_RESOLUTION, CP_SCREEN(1280, 720));
    cp_build(PG_DISPLAY);
    CHECK(selected(1) == 2 && cp_changes() == 1);
    CHECK(cp_save() && status("Saved.", "The old file is C:\\CONFIG.BAK."));
    cp_choose(CP_SET_RESOLUTION, CP_SCREEN(1024, 768));
    cp_choose(CP_SET_PLANES, 32);
    CHECK(cp_save() && status("Saved.", "Old files: C:\\CMDLINE.BAK and C:\\CONFIG.BAK."));

    /* the backup stayed: never "the old file is C:\\CONFIG.BAK" */
    save_ok = CP_SAVED_KEPT;
    cp_choose(CP_SET_RESOLUTION, CP_SCREEN(640, 480));
    CHECK(cp_save() && status("Saved.", "C:\\CONFIG.BAK keeps the last size that ran."));
    cp_choose(CP_SET_RESOLUTION, CP_SCREEN(1024, 768));
    cp_choose(CP_SET_PLANES, 16);
    CHECK(cp_save() && status("Saved.", "C:\\CONFIG.BAK keeps the last size that ran."));
    save_ok = CP_SAVED;
    load_status = CP_FILE_MISSING;
    cp_undo();
    cp_choose(CP_SET_RESOLUTION, CP_SCREEN(1920, 1080));
    cp_choose(CP_SET_PLANES, 32);
    CHECK(cp_save() && status("Saved.", "The old file is C:\\CONFIG.BAK."));
    in_file[CP_SET_PLANES] = 16;
    load_status = CP_FILE_MISSING;
    cp_reload();

    /* a card without the firmware's files: a line, as before */
    has &= ~(1u << CP_SET_RESOLUTION);
    cp_build(PG_DISPLAY);
    CHECK(at("Resolution", PAGE_X, 80) && at("Screen memory", PAGE_X, 96));
    CHECK(!text("1280x720") && selected(1) == -1);
    geometry();
    has |= 1u << CP_SET_RESOLUTION;
}

static void test_settings(void)
{
    char alert[CP_ALERT_SIZE];
    short i, k, c, index = -1, choice = -1;
    int lines;
    GRECT r;

    answers = ~0u;
    has = ~0u;
    cp_set_cell(8, 16);
    CHECK(cp_list_pages(all, NPAGES) == NPAGES);
    CHECK(cp_has_settings());

    /* defaults, no file */
    running[CP_SET_MEMPROT] = in_file[CP_SET_MEMPROT] = 1;
    running[CP_SET_BCACHE] = in_file[CP_SET_BCACHE] = 32768;
    running[CP_SET_BCACHEPCT] = in_file[CP_SET_BCACHEPCT] = 5;
    running[CP_SET_CPUCLK] = in_file[CP_SET_CPUCLK] = 1;
    running[CP_SET_PLANES] = in_file[CP_SET_PLANES] = 16;
    running[CP_SET_BUSYMOUSE] = in_file[CP_SET_BUSYMOUSE] = 1;
    running[CP_SET_RESOLUTION] = in_file[CP_SET_RESOLUTION] = CP_SCREEN(1920, 1080);
    load_status = CP_FILE_MISSING;
    save_ok = 1;
    cp_reload();
    CHECK(cp_file_ok() && cp_changes() == 0);
    CHECK(same(cp_status_detail(1), "No C:\\CMDLINE.TXT yet: the defaults apply."));

    /* the window with settings: a line more than the picture, never lower */
    cp_set_low(1);
    CHECK(cp_work_h() == 399);
    cp_set_low(0);
    CHECK(cp_work_h() == 399);
    window_fits(480);

    /* every page: geometry, then every help text */
    for (i = 0; i < NPAGES; i++) {
        cp_build(i);
        geometry();
        CHECK(cp_hit(0, (short)(58 * i), &index, &choice) == CP_HIT_TOPIC && index == i);
        CHECK(cp_hit(171, (short)(58 * i + 56), &index, &choice) == CP_HIT_TOPIC
              && index == i);
        CHECK(cp_hit(0, (short)(58 * i + 57), &index, &choice) == CP_HIT_NONE);
        CHECK(!!text(CP_HINT_SETTINGS) == (all[i]->nsettings > 0));
        CHECK(!!text(CP_HINT_FACTS) == (all[i]->nsettings == 0));
        for (k = 0; k < all[i]->nsettings; k++) {
            CHECK(selected(k) >= 0);
            cp_show_help(k);
            geometry();
            for (c = 0; c < all[i]->settings[k].nhelp; c++)
                CHECK(text(all[i]->settings[k].help[c]));
            for (c = 0; c < all[i]->settings[k].nchoices; c++)
                choice_is_redrawn(k, c);
            /* the setting's name is the title */
            CHECK(inside(&cp_items[help_box() - cp_items + 1], help_box())
                  && same(cp_items[help_box() - cp_items + 1].text,
                          all[i]->settings[k].label));
            /* the part drawn again covers the largest box and the smallest */
            cp_area(CP_AREA_HELP, 0, &r);
            CHECK(r.g_x == 173 && r.g_y == help_box()->y && r.g_x + r.g_w == CP_WORK_W);
            CHECK(r.g_y + r.g_h == cp_work_h() - 33 - 18);
            CHECK(below(help_box()) + FREE <= r.g_y + r.g_h);
        }
    }
    cp_build(0);
    CHECK(text("Save") && text("Undo"));
    CHECK(same(cp_status_detail(0), "No C:\\CMDLINE.TXT yet: the defaults apply."));

    /* the SD card page: places of the approved raster */
    cp_build(PG_SDCARD);
    CHECK(at("SD card mode", PAGE_X, 34));
    CHECK(at("Compatibility", PAGE_X + 161 + 9, 55));
    CHECK(at("Block cache", PAGE_X, 78));
    CHECK(at("Cache share", PAGE_X, 122));
    CHECK(at("Data lines in use", PAGE_X, 166));
    CHECK(help_box()->y == 188 && help_box()->w == 433);
    CHECK(selected(0) == 0 && selected(1) == 3 && selected(2) == 0);
    CHECK(at("Now 32 MB", 417, 78));
    CHECK(click("Block cache", &index, &choice) == CP_HIT_NAME && index == 1);
    CHECK(click("8 MB", &index, &choice) == CP_HIT_CHOICE && index == 1 && choice == 1);
    CHECK(click("Save", &index, &choice) == CP_HIT_SAVE);
    CHECK(click("Undo", &index, &choice) == CP_HIT_UNDO);
    cp_area(CP_AREA_SETTING, 1, &r);
    CHECK(r.g_x == 173 && r.g_y == 78 && r.g_h == 40 && r.g_x + r.g_w == CP_WORK_W);
    cp_area(CP_AREA_STATUS, 0, &r);
    CHECK(r.g_x == 173 && r.g_y == 367 && r.g_y + r.g_h == cp_work_h());

    /* Save, Undo, Close as in the picture; the one held down is filled */
    for (i = CP_HIT_SAVE; i <= CP_HIT_CLOSE; i++) {
        static const char *name[] = { "Save", "Undo", "Close" };
        const cp_item *o;

        cp_press(i);
        for (k = 0; k < cp_nitems; k++) {
            o = &cp_items[k];
            if (!button(o))
                continue;
            CHECK((o->fill == CP_NAVY) == (o->hit == i));
            CHECK(o->x == 378 + 84 * (o->hit - CP_HIT_SAVE) && o->w == 72);
            CHECK(o->y == cp_work_h() - 27 && o->h == 22);
            CHECK(o->thick == (o->hit == CP_HIT_SAVE ? 2 : 1));
            CHECK(same(o[1].text, name[o->hit - CP_HIT_SAVE]));
            cp_area(CP_AREA_BUTTON, o->hit, &r);
            CHECK(r.g_x == o->x && r.g_y == o->y && r.g_w == o->w && r.g_h == o->h);
        }
    }
    cp_press(CP_HIT_NONE);

    /* the Processor page, and a maximum the firmware refused */
    cp_build(PG_CPU);
    CHECK(at("CPU clock", PAGE_X, 34) && at("Clock rate", PAGE_X, 80));
    CHECK(at("Temperature", PAGE_X, 112) && help_box()->y == 158);
    CHECK(selected(0) == 0 && text("Now Fixed at maximum"));
    run_state = CP_RUN_DENIED;
    cp_build(PG_CPU);
    CHECK(selected(0) == 0 && at("Now Firmware (max denied)", 417, 34));
    run_state = CP_RUN_VALUE;

    test_display();

    /* the Input & console page */
    cp_build(PG_INPUT);
    CHECK(at("Input & console", PAGE_X, 4) && at("Mouse while busy", PAGE_X, 34));
    CHECK(at("Serial console", PAGE_X, 82) && at("Keyboard", PAGE_X, 128));
    CHECK(selected(0) == 0 && selected(1) == 1);
    CHECK(text("Now On") && text("Now Off"));

    /* choose, change the page, undo */
    cp_choose(CP_SET_BCACHE, 8192);
    cp_update();
    CHECK(selected(1) == 1 && cp_changes() == 1);
    CHECK(status("Not saved yet.", "Takes effect at the next cold start."));
    cp_build(0);
    CHECK(status("Not saved yet.", "Takes effect at the next cold start."));
    cp_build(PG_SDCARD);
    CHECK(selected(1) == 1);
    cp_undo();
    cp_update();
    CHECK(selected(1) == 3 && cp_changes() == 0);

    /* save without and with an old file */
    cp_choose(CP_SET_BCACHE, 8192);
    CHECK(cp_save() && in_file[CP_SET_BCACHE] == 8192 && cp_changes() == 0);
    CHECK(status("Saved.", ""));
    cp_choose(CP_SET_BCACHE, 0);
    CHECK(cp_save() && in_file[CP_SET_BCACHE] == 0);
    CHECK(status("Saved.", "The old file is C:\\CMDLINE.BAK."));
    cp_reload();
    CHECK(status("", "Takes effect at the next cold start."));
    CHECK(same(cp_status_detail(0), ""));

    /* a failed save keeps the choice */
    save_ok = 0;
    cp_choose(CP_SET_BCACHE, 65536);
    CHECK(!cp_save() && cp_changes() == 1 && cp_next(CP_SET_BCACHE) == 65536);
    CHECK(in_file[CP_SET_BCACHE] == 0);
    save_ok = 1;

    /* the file changes behind the panel: the choice stays, the rest follows */
    in_file[CP_SET_ASID] = 1;
    in_file[CP_SET_BCACHE] = 16384;
    cp_reload();
    CHECK(cp_next(CP_SET_BCACHE) == 65536 && cp_next(CP_SET_ASID) == 1);
    CHECK(cp_changes() == 1);
    cp_discard();
    CHECK(cp_changes() == 0 && cp_next(CP_SET_BCACHE) == 16384);

    /* a value without a button: none selected, shown, saved unchanged */
    in_file[CP_SET_BCACHE] = 12288;
    in_file[CP_SET_BCACHEPCT] = 7;
    cp_undo();
    cp_build(PG_SDCARD);
    CHECK(selected(1) == -1 && selected(2) == -1);
    CHECK(text("Now 32 MB, next: 12 MB"));
    CHECK(text("Now 5 %, next: 7 %"));
    cp_choose(CP_SET_SDMODE, 1);
    CHECK(cp_save() && in_file[CP_SET_BCACHE] == 12288 && in_file[CP_SET_BCACHEPCT] == 7);
    cp_choose(CP_SET_BCACHE, 32768);
    cp_update();
    CHECK(selected(1) == 3 && text("Now 32 MB"));

    /* the longest value text there can be is not cut */
    in_file[CP_SET_BCACHE] = 262143;
    cp_undo();
    run_state = CP_RUN_UNKNOWN;
    cp_build(PG_SDCARD);
    CHECK(text("Now not available, next: 262143 KB"));
    run_state = CP_RUN_NONE;
    cp_build(PG_SDCARD);
    CHECK(text("Now -, next: 7 %"));
    run_state = CP_RUN_VALUE;

    /* unreadable: nothing selected, Save and the choices off, choices kept */
    in_file[CP_SET_BCACHE] = 32768;
    cp_undo();
    cp_choose(CP_SET_BCACHE, 8192);
    load_status = CP_FILE_UNREADABLE;
    cp_reload();
    cp_build(PG_SDCARD);
    CHECK(!cp_file_ok() && cp_changes() == 0 && selected(1) == -1);
    CHECK(text("Save")->style == CP_LIGHT && text("8 MB")->style == CP_LIGHT);
    CHECK(status("", "C:\\CMDLINE.TXT cannot be read: saving is off."));
    load_status = CP_FILE_TOO_LARGE;
    cp_reload();
    CHECK(status("", "C:\\CMDLINE.TXT is 4 KB or larger: saving is off."));
    load_status = CP_FILE_READ;
    cp_reload();
    CHECK(cp_changes() == 1 && cp_next(CP_SET_BCACHE) == 8192);
    cp_discard();

    /* the question before saving: every choice of every setting */
    for (i = 0; i < CP_SET_COUNT; i++) {
        const cp_setting *s = setting(i);
        CHECK(s != 0);
        for (c = 0; c < s->nchoices; c++) {
            in_file[i] = s->value[c] + 1000; /* so that the choice is a change */
            cp_undo();
            cp_choose(i, s->value[c]);
            cp_save_alert(alert, CP_ALERT_SIZE, all, NPAGES);
            CHECK(longest_line(alert, &lines) <= CP_ALERT_CHARS && lines == 2);
        }
        in_file[i] = s->value[0];
    }
    cp_undo();
    cp_choose(CP_SET_BCACHEPCT, 10);
    cp_choose(CP_SET_MEMPROT, 2);
    cp_choose(CP_SET_ASID, 2);
    cp_choose(CP_SET_SDMODE, 1);
    cp_save_alert(alert, CP_ALERT_SIZE, all, NPAGES);
    CHECK(same(alert, "[2][For the next start:|Protection: Strict|Address IDs: Test"
                      "|SD card: Compatibility|Cache share: 10 %][Save|Cancel]"));
    cp_choose(CP_SET_BCACHE, 65536);
    cp_save_alert(alert, CP_ALERT_SIZE, all, NPAGES);
    CHECK(same(alert, "[2][For the next start:|Protection: Strict|Address IDs: Test"
                      "|SD card: Compatibility|... and 2 more][Save|Cancel]"));
    CHECK(longest_line(alert, &lines) <= CP_ALERT_CHARS && lines == 5);
    in_file[CP_SET_SERIAL] = 0;
    cp_undo();
    cp_choose(CP_SET_SERIAL, 1);
    cp_choose(CP_SET_BUSYMOUSE, 0);
    cp_choose(CP_SET_PLANES, 32);
    cp_choose(CP_SET_CPUCLK, 0);
    cp_save_alert(alert, CP_ALERT_SIZE, all, NPAGES);
    CHECK(same(alert, "[2][For the next start:|CPU: Firmware|Colours: 32 planes"
                      "|Busy mouse: Off|Serial: On][Save|Cancel]"));
    CHECK(saves == 9);
    has = 0;
}

int main(void)
{
    char b[8];
    short i, k, c, index = -1, unused;

    /* text */
    CHECK(cp_num(b, 8, 0, 0) == 1 && same(b, "0"));
    CHECK(cp_num(b, 8, 0, 123456789UL) == 7 && same(b, "1234567"));
    CHECK(cp_str(b, 8, cp_str(b, 8, 0, "abcdef"), "ghi") == 7 && same(b, "abcdefg"));
    cp_size(b, 8, 0, 1023UL * 1024);
    CHECK(same(b, "1023 KB"));
    cp_size(b, 8, 0, 1024UL * 1024);
    CHECK(same(b, "1 MB"));
    cp_size(b, 8, 0, 4095UL * 1024 * 1024 + 5);
    CHECK(same(b, "4095 MB"));
    cp_kib(b, 8, 0, 12288);
    CHECK(same(b, "12 MB"));
    cp_kib(b, 8, 0, 1536);
    CHECK(same(b, "1536 KB"));

    {
        char f[24];
        cp_fix1(f, 24, 0, 1500000000L, 1000000L);
        CHECK(same(f, "1500.0"));
        cp_fix1(f, 24, 0, 599999999L, 1000000L);
        CHECK(same(f, "599.9"));
        cp_fix1(f, 24, 0, 48686L, 1000L);
        CHECK(same(f, "48.6"));
        cp_fix1(f, 24, 0, -512L, 1000L);
        CHECK(same(f, "-0.5"));
        CHECK(cp_fix1(b, 8, 0, 1500000000L, 1000L) == 7); /* cut, no overrun */
    }

    /* limits of every page's texts */
    for (i = 0; i < NPAGES; i++) {
        CHECK(all[i]->abi == CP_PAGE_ABI && all[i]->size == (short)sizeof(cp_page));
        CHECK(len(all[i]->title) <= 16);
        CHECK(all[i]->nintro < CP_HELP_LINES); /* the core adds a line */
        CHECK(all[i]->nicon > 0);
        for (k = 0; k < all[i]->nicon; k++) {
            const cp_shape *s = &all[i]->icon[k];
            CHECK(s->x + s->w <= CP_ICON_W && s->y + s->h <= CP_ICON_H);
            CHECK(s->line <= CP_PAPER && s->fill < CP_COLOURS && s->fill != CP_NONE);
            CHECK(s->mono == CP_INK || s->mono == CP_PAPER || s->mono == CP_WHITE);
        }
        for (k = 0; k < all[i]->nintro; k++)
            CHECK(len(all[i]->intro[k]) <= CP_HELP_CHARS);
        CHECK(all[i]->ninfos <= CP_INFO_LINES);
        for (k = 0; k < all[i]->ninfos; k++)
            CHECK(len(all[i]->infos[k].label) < CP_LABEL_CHARS);
        CHECK(all[i]->nsettings <= CP_SETTINGS);
        for (k = 0; k < all[i]->nsettings; k++) {
            const cp_setting *s = &all[i]->settings[k];
            CHECK(len(s->label) < CP_LABEL_CHARS);
            CHECK(s->nchoices <= CP_CHOICES && s->nhelp <= CP_HELP_LINES);
            for (c = 0; c < s->nhelp; c++)
                CHECK(len(s->help[c]) <= CP_HELP_CHARS);
        }
    }

    /* listing */
    answers = 0;
    CHECK(cp_list_pages(all, NPAGES) == 0);
    answers = 1u << CP_INFO_GAP; /* a gap is no line */
    CHECK(cp_list_pages(all, NPAGES) == 0);
    answers = 1u << CP_INFO_AES;
    CHECK(cp_list_pages(all, NPAGES) == 1);
    pg_system.abi++;
    CHECK(cp_list_pages(all, NPAGES) == 0);
    pg_system.abi--;
    pg_system.size--;
    CHECK(cp_list_pages(all, NPAGES) == 0);
    pg_system.size++;

    /* a page is listed for a setting alone */
    answers = 0;
    has = 1u << CP_SET_BCACHE;
    CHECK(cp_list_pages(all, NPAGES) == 1);
    cp_build(0);
    CHECK(at("Block cache", PAGE_X, 34) && !text("SD card mode"));
    has = 0;

    /* the System page with every line, without settings: the picture's height, or
     * the low form for 400 lines; other cell sizes scale all of it */
    answers = (1u << (CP_INFO_FREE_ALT + 1)) - 1;
    CHECK(cp_list_pages(all, NPAGES) == 1);
    CHECK(cp_work_h() == 381);
    window_fits(480);
    cp_build(0);
    geometry();
    cp_set_low(1);
    CHECK(cp_work_h() == 356);
    window_fits(400);
    cp_build(0);
    geometry();
    cp_set_cell(16, 8);
    CHECK(cp_work_h() == 178 && cp_scale_x(CP_WORK_W) == 1260);
    CHECK(cp_hit(343, 27, &index, &unused) == CP_HIT_TOPIC);
    CHECK(cp_hit(344, 27, &index, &unused) == CP_HIT_NONE);
    cp_set_cell(8, 16);
    cp_set_low(0);
    cp_build(0);
    CHECK(cp_hit(80, 20, &index, &unused) == CP_HIT_TOPIC && index == 0);
    CHECK(cp_items[1].fill == CP_NAVY && same(cp_items[3].text, "System")
          && cp_items[3].colour == CP_WHITE);
    CHECK(click("Close", &index, &unused) == CP_HIT_CLOSE);
    CHECK(cp_hit(300, 300, &index, &unused) == CP_HIT_NONE);
    CHECK(click("Kernel", &index, &unused) == CP_HIT_NONE);
    CHECK(at("System", PAGE_X, 4) && text("System")->style == CP_BOLD);
    CHECK(!cp_has_settings() && !text("Save") && !text("Undo"));
    CHECK(at("Kernel", PAGE_X, 34) && at("AES version", PAGE_X, 66));
    CHECK(at("Free alternate RAM", PAGE_X, 130) && help_box()->y == 158);

    /* a platform without the first line and one in the middle: no hole */
    answers = ~(1u << CP_INFO_KERNEL | 1u << CP_INFO_GEMDOS);
    cp_list_pages(all, NPAGES);
    cp_build(0);
    CHECK(!text("Kernel") && !text("GEMDOS version"));
    CHECK(at("AES version", PAGE_X, 34) && at("Free ST-RAM", PAGE_X, 66));

    /* what an Atari TOS answers (platform/tos): two pages, facts only */
    answers = 1u << CP_INFO_AES | 1u << CP_INFO_GEMDOS | 1u << CP_INFO_FREE_ST
              | 1u << CP_INFO_FREE_ALT | 1u << CP_INFO_RESOLUTION
              | 1u << CP_INFO_PLANES;
    CHECK(cp_list_pages(all, NPAGES) == 2 && !cp_has_settings());
    for (i = 0; i < 2; i++) {
        cp_set_low(i);
        cp_build(1);
        geometry();
        CHECK(at("Display", PAGE_X, 4) && !text("Processor"));
        CHECK(at("Resolution", PAGE_X, 34) && at("Colour depth", PAGE_X, 50));
        CHECK(!text("Screen memory") && !text("GPU memory"));
        CHECK(text(CP_HINT_FACTS) && !text(CP_HINT_SETTINGS));
        CHECK(!text("Save") && !text("Undo") && text("Close"));
    }
    cp_set_low(0);

    test_settings();

    printf("cpanel-host: %d checks, %d failed\n", checks, failed);
    return failed ? 1 : 0;
}
