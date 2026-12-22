/*
 * cpanel-host.c -- host test of the Control Panel's page listing, object tree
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

/* Walks the children of `parent`; returns the number of objects below it. */
static int walk(short parent)
{
    const OBJECT *p = &cp_tree[parent];
    int n = 0;
    short i = p->ob_head;

    if (i < 0) {
        CHECK(p->ob_tail < 0);
        return 0;
    }
    for (;;) {
        const OBJECT *o = &cp_tree[i];
        CHECK(o->ob_x >= 0 && o->ob_y >= 0);
        CHECK(o->ob_x + o->ob_width <= p->ob_width);
        CHECK(o->ob_y + o->ob_height <= p->ob_height);
        if ((o->ob_type & 0xFF) == G_STRING)
            CHECK(len(o->ob_spec.free_string) * 8 <= o->ob_width);
        n += 1 + walk(i);
        if (o->ob_next == parent)
            break;
        i = o->ob_next;
    }
    CHECK(i == p->ob_tail);
    return n;
}

/* What a frame reaches past its object: a 3D button grows by ADJ3DSTD (2) and
 * has a 1-pixel outline around that; a box's frame lies inside. */
#define BUTTON_EDGE 3

/* No button and no box touches the edge of the work area (8x16 cells). */
static void frames_clear_of_border(void)
{
    const OBJECT *root = &cp_tree[0];
    int seen = 0;
    short i;

    for (i = root->ob_head; i != 0; i = cp_tree[i].ob_next) {
        const OBJECT *o = &cp_tree[i];
        int type = o->ob_type & 0xFF, e = type == G_BUTTON ? BUTTON_EDGE : 0;
        if (type == G_STRING)
            continue;
        seen++;
        CHECK(o->ob_x - e >= 4 && o->ob_y - e >= 4);
        CHECK(o->ob_x + o->ob_width + e <= root->ob_width - 4);
        CHECK(o->ob_y + o->ob_height + e <= root->ob_height - 4);
    }
    CHECK(seen >= 3); /* a topic, the help box, Close */
}

/* No two objects of the window overlap, buttons with their edges. */
static void nothing_overlaps(void)
{
    short i, k;

    for (i = cp_tree[0].ob_head; i != 0; i = cp_tree[i].ob_next) {
        for (k = cp_tree[i].ob_next; k != 0; k = cp_tree[k].ob_next) {
            const OBJECT *a = &cp_tree[i], *b = &cp_tree[k];
            int ta = a->ob_type & 0xFF, tb = b->ob_type & 0xFF;
            int e = ((ta == G_BUTTON) + (tb == G_BUTTON)) * BUTTON_EDGE;
            CHECK(a->ob_x + a->ob_width + e <= b->ob_x
                  || b->ob_x + b->ob_width + e <= a->ob_x
                  || a->ob_y + a->ob_height + e <= b->ob_y
                  || b->ob_y + b->ob_height + e <= a->ob_y);
        }
    }
}

/* At least FREE pixels between every frame and every text or other frame, a text
 * taken as its whole cell (descenders use the last row). Holds for each page
 * listed with all others; a page added later must pass it too. */
#define FREE 2

static void frames_keep_distance(void)
{
    short i, k;

    for (i = cp_tree[0].ob_head; i != 0; i = cp_tree[i].ob_next) {
        const OBJECT *a = &cp_tree[i];
        int ta = a->ob_type & 0xFF;
        for (k = cp_tree[i].ob_next; k != 0; k = cp_tree[k].ob_next) {
            const OBJECT *b = &cp_tree[k];
            int tb = b->ob_type & 0xFF;
            int e = ((ta == G_BUTTON) + (tb == G_BUTTON)) * BUTTON_EDGE + FREE;
            if (ta == G_STRING && tb == G_STRING)
                continue;
            CHECK(a->ob_x + a->ob_width + e <= b->ob_x
                  || b->ob_x + b->ob_width + e <= a->ob_x
                  || a->ob_y + a->ob_height + e <= b->ob_y
                  || b->ob_y + b->ob_height + e <= a->ob_y);
        }
        if (ta != G_BOX)
            continue;
        /* the help box: its frame is the outermost pixel, the lines inside */
        for (k = a->ob_head; k != i; k = cp_tree[k].ob_next) {
            const OBJECT *t = &cp_tree[k];
            CHECK(t->ob_x >= 1 + FREE && t->ob_y >= 1 + FREE);
            CHECK(t->ob_x + t->ob_width <= a->ob_width - 1 - FREE);
            CHECK(t->ob_y + t->ob_height <= a->ob_height - 1 - FREE);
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
    CHECK(1 + cp_tree[0].ob_width + 1 <= 640);
    CHECK(23 + cp_tree[0].ob_height + 1 <= lines - 19);
}

static int find_text(const char *s)
{
    int i;
    for (i = 1;; i++) {
        if ((cp_tree[i].ob_type & 0xFF) != G_BOX && same(cp_tree[i].ob_spec.free_string, s))
            return i;
        if (cp_tree[i].ob_flags & OF_LASTOB)
            return -1;
    }
}

static int last_object(void)
{
    int i = 0;
    while (!(cp_tree[i].ob_flags & OF_LASTOB))
        i++;
    return i;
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

/* The page's n-th setting: the number of the selected button, -1 = none. */
static int selected(short n)
{
    int sel = -1;
    short i = 1, index = 0, choice = 0;

    for (;; i++) {
        if (cp_hit(i, &index, &choice) == CP_HIT_CHOICE && index == n
            && (cp_tree[i].ob_state & OS_SELECTED)) {
            CHECK(sel == -1);
            sel = choice;
        }
        if (cp_tree[i].ob_flags & OF_LASTOB)
            return sel;
    }
}

/* The Display page: the resolution as a setting and as a line. */
static void test_display(void)
{
    static const struct { long next; const char *text; } other[] = {
        { CP_SCREEN(1920, 1200),   "Now: 1920 x 1080, next: 1920 x 1200" },
        { CP_SCREEN_AUTO,          "Now: 1920 x 1080, next: automatic" },
        { CP_SCREEN_UNKNOWN,       "Now: 1920 x 1080, next: unknown" },
        { CP_SCREEN_NOT_SET,       "Now: 1920 x 1080, next: not set" },
        { CP_SCREEN_MODE(1, 107),  "Now: 1920 x 1080, next: CEA 107" },
        { CP_SCREEN_MODE(2, 87),   "Now: 1920 x 1080, next: DMT 87" },
        { CP_SCREEN_MODE(2, 0),    "Now: 1920 x 1080, next: DMT 0" },
    };
    const cp_setting *s = setting(CP_SET_RESOLUTION);
    int x = 160;
    short i, o;

    cp_build(PG_DISPLAY);
    CHECK(cp_tree[find_text("Colour depth")].ob_y == 24);
    CHECK(cp_tree[find_text("Resolution")].ob_y == 72);
    CHECK(cp_tree[find_text("Screen memory")].ob_y == 120);
    CHECK(cp_tree[find_text("GPU memory")].ob_y == 136);
    CHECK(selected(0) == 0 && selected(1) == 0);
    CHECK(find_text("Now: 1920 x 1080") > 0);

    /* five buttons, narrower than usual and still wider than their text */
    CHECK(s->nchoices == 5);
    for (i = 0; i < s->nchoices; i++) {
        o = (short)find_text(s->choice[i]);
        CHECK(o > 0 && cp_tree[o].ob_x == x && cp_tree[o].ob_y == 93);
        CHECK(cp_tree[o].ob_width == (len(s->choice[i]) + 2) * 8);
        x += cp_tree[o].ob_width + 12;
    }
    CHECK(x - 12 == 616); /* flush with Close */
    o = (short)find_text("Close");
    CHECK(cp_tree[o].ob_x + cp_tree[o].ob_width == 616);

    /* what the file says and no button does */
    for (i = 0; i < (short)(sizeof(other) / sizeof(other[0])); i++) {
        in_file[CP_SET_RESOLUTION] = other[i].next;
        cp_undo();
        cp_build(PG_DISPLAY);
        CHECK(selected(1) == -1 && find_text(other[i].text) > 0);
    }

    /* saving: the status line names the file that was replaced */
    in_file[CP_SET_RESOLUTION] = CP_SCREEN(1920, 1080);
    cp_undo();
    cp_choose(CP_SET_RESOLUTION, CP_SCREEN(1280, 720));
    cp_build(PG_DISPLAY);
    CHECK(selected(1) == 2 && cp_changes() == 1);
    CHECK(cp_save() && same(cp_status(1), "Saved. The old file is C:\\CONFIG.BAK."));
    cp_choose(CP_SET_RESOLUTION, CP_SCREEN(1024, 768));
    cp_choose(CP_SET_PLANES, 32);
    CHECK(cp_save() && same(cp_status(1),
                            "Saved. Old files: C:\\CMDLINE.BAK and C:\\CONFIG.BAK."));
    CHECK(len(cp_status(1)) <= CP_HELP_CHARS);

    /* the backup stayed: never "the old file is C:\\CONFIG.BAK" */
    save_ok = CP_SAVED_KEPT;
    cp_choose(CP_SET_RESOLUTION, CP_SCREEN(640, 480));
    CHECK(cp_save() && same(cp_status(1),
                            "Saved. C:\\CONFIG.BAK keeps the last size that ran."));
    cp_choose(CP_SET_RESOLUTION, CP_SCREEN(1024, 768));
    cp_choose(CP_SET_PLANES, 16);
    CHECK(cp_save() && same(cp_status(1),
                            "Saved. C:\\CONFIG.BAK keeps the last size that ran."));
    save_ok = CP_SAVED;
    load_status = CP_FILE_MISSING;
    cp_undo();
    cp_choose(CP_SET_RESOLUTION, CP_SCREEN(1920, 1080));
    cp_choose(CP_SET_PLANES, 32);
    CHECK(cp_save() && same(cp_status(1), "Saved. The old file is C:\\CONFIG.BAK."));
    in_file[CP_SET_PLANES] = 16;
    load_status = CP_FILE_MISSING;
    cp_reload();

    /* a card without the firmware's files: a line, as before */
    has &= ~(1u << CP_SET_RESOLUTION);
    cp_build(PG_DISPLAY);
    CHECK(cp_tree[find_text("Resolution")].ob_y == 72);
    CHECK(cp_tree[find_text("Screen memory")].ob_y == 88);
    CHECK(find_text("1280x720") < 0 && selected(1) == -1);
    frames_keep_distance();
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
    CHECK(same(cp_status(1), "No C:\\CMDLINE.TXT yet: the defaults apply."));

    /* every page: geometry, then every help text */
    for (i = 0; i < NPAGES; i++) {
        cp_build(i);
        CHECK(walk(0) == last_object());
        frames_clear_of_border();
        nothing_overlaps();
        frames_keep_distance();
        k = (short)find_text(all[i]->title);
        CHECK(cp_tree[k].ob_x == 8 && cp_tree[k].ob_width == 128);
        CHECK(cp_tree[k].ob_y == 16 + 32 * i);
        CHECK(len(all[i]->title) * 8 < cp_tree[k].ob_width);
        CHECK((find_text(CP_HINT_SETTINGS) > 0) == (all[i]->nsettings > 0));
        CHECK((find_text(CP_HINT_FACTS) > 0) == (all[i]->nsettings == 0));
        for (k = 0; k < all[i]->nsettings; k++) {
            CHECK(selected(k) >= 0);
            cp_show_help(k);
            CHECK(walk(0) == last_object());
            for (c = 0; c < all[i]->settings[k].nhelp; c++)
                CHECK(find_text(all[i]->settings[k].help[c]) > 0);
        }
    }
    cp_build(0);
    CHECK(find_text("Save") > 0 && find_text("Undo") > 0);
    CHECK(same(cp_status(0), "No C:\\CMDLINE.TXT yet: the defaults apply."));

    /* the SD card page: places of the approved raster */
    cp_build(PG_SDCARD);
    CHECK(cp_tree[find_text("SD card mode")].ob_y == 24);
    CHECK(cp_tree[find_text("Compatibility")].ob_y == 45);
    CHECK(cp_tree[find_text("Block cache")].ob_y == 72);
    CHECK(cp_tree[find_text("Cache share")].ob_y == 120);
    CHECK(cp_tree[find_text("Data lines in use")].ob_y == 164);
    CHECK(cp_tree[find_text(cp_status(1))].ob_y == 310);
    CHECK(selected(0) == 0 && selected(1) == 3 && selected(2) == 0);
    CHECK(find_text("Now: 32 MB") > 0);
    CHECK(cp_hit((short)find_text("Block cache"), &index, &choice) == CP_HIT_NAME
          && index == 1);
    CHECK(cp_hit((short)find_text("8 MB"), &index, &choice) == CP_HIT_CHOICE
          && index == 1 && choice == 1);
    CHECK(cp_hit((short)find_text("Save"), &index, &choice) == CP_HIT_SAVE);
    CHECK(cp_hit((short)find_text("Undo"), &index, &choice) == CP_HIT_UNDO);
    cp_tree[0].ob_x = 100;
    cp_tree[0].ob_y = 50;
    cp_area(CP_AREA_SETTING, 1, &r);
    CHECK(r.g_x == 100 + 157 && r.g_y == 50 + 72 && r.g_h == 40);
    CHECK(r.g_x + r.g_w == 100 + 632);
    cp_area(CP_AREA_HELP, 0, &r);
    CHECK(r.g_x == 100 + 144 && r.g_y == 50 + 184 && r.g_h == 124);

    /* the Processor page, and a maximum the firmware refused */
    cp_build(PG_CPU);
    CHECK(cp_tree[find_text("CPU clock")].ob_y == 24);
    CHECK(cp_tree[find_text("Clock rate")].ob_y == 72);
    CHECK(cp_tree[find_text("Temperature")].ob_y == 104);
    CHECK(selected(0) == 0 && find_text("Now: Fixed at maximum") > 0);
    run_state = CP_RUN_DENIED;
    cp_build(PG_CPU);
    CHECK(selected(0) == 0 && find_text("Now: Firmware (max denied)") > 0);
    run_state = CP_RUN_VALUE;

    test_display();

    /* the Input & console page */
    cp_build(PG_INPUT);
    CHECK(cp_tree[find_text("INPUT & CONSOLE")].ob_y == 0);
    CHECK(cp_tree[find_text("Mouse while busy")].ob_y == 24);
    CHECK(cp_tree[find_text("Serial console")].ob_y == 72);
    CHECK(cp_tree[find_text("Keyboard")].ob_y == 120);
    CHECK(selected(0) == 0 && selected(1) == 1);
    CHECK(find_text("Now: On") > 0 && find_text("Now: Off") > 0);

    /* choose, change the page, undo */
    cp_choose(CP_SET_BCACHE, 8192);
    cp_update();
    CHECK(selected(1) == 1 && cp_changes() == 1);
    CHECK(find_text("Not saved yet. Takes effect at the next cold start.") > 0);
    cp_build(0);
    CHECK(find_text("Not saved yet. Takes effect at the next cold start.") > 0);
    cp_build(PG_SDCARD);
    CHECK(selected(1) == 1);
    cp_undo();
    cp_update();
    CHECK(selected(1) == 3 && cp_changes() == 0);

    /* save without and with an old file */
    cp_choose(CP_SET_BCACHE, 8192);
    CHECK(cp_save() && in_file[CP_SET_BCACHE] == 8192 && cp_changes() == 0);
    CHECK(same(cp_status(1), "Saved."));
    cp_choose(CP_SET_BCACHE, 0);
    CHECK(cp_save() && in_file[CP_SET_BCACHE] == 0);
    CHECK(same(cp_status(1), "Saved. The old file is C:\\CMDLINE.BAK."));
    cp_reload();
    CHECK(same(cp_status(1), "Takes effect at the next cold start."));
    CHECK(same(cp_status(0), ""));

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
    CHECK(find_text("Now: 32 MB, next: 12 MB") > 0);
    CHECK(find_text("Now: 5 %, next: 7 %") > 0);
    cp_choose(CP_SET_SDMODE, 1);
    CHECK(cp_save() && in_file[CP_SET_BCACHE] == 12288 && in_file[CP_SET_BCACHEPCT] == 7);
    cp_choose(CP_SET_BCACHE, 32768);
    cp_update();
    CHECK(selected(1) == 3 && find_text("Now: 32 MB") > 0);

    /* the longest value text there can be is not cut */
    in_file[CP_SET_BCACHE] = 262143;
    cp_undo();
    run_state = CP_RUN_UNKNOWN;
    cp_build(PG_SDCARD);
    CHECK(find_text("Now: not available, next: 262143 KB") > 0);
    run_state = CP_RUN_NONE;
    cp_build(PG_SDCARD);
    CHECK(find_text("Now: -, next: 7 %") > 0);
    run_state = CP_RUN_VALUE;

    /* unreadable: nothing selected, Save and the choices off, choices kept */
    in_file[CP_SET_BCACHE] = 32768;
    cp_undo();
    cp_choose(CP_SET_BCACHE, 8192);
    load_status = CP_FILE_UNREADABLE;
    cp_reload();
    cp_build(PG_SDCARD);
    CHECK(!cp_file_ok() && cp_changes() == 0 && selected(1) == -1);
    CHECK(cp_tree[find_text("Save")].ob_state & OS_DISABLED);
    CHECK(cp_tree[find_text("8 MB")].ob_state & OS_DISABLED);
    CHECK(find_text("C:\\CMDLINE.TXT cannot be read: saving is off.") > 0);
    load_status = CP_FILE_TOO_LARGE;
    cp_reload();
    CHECK(same(cp_status(0), "C:\\CMDLINE.TXT is 4 KB or larger: saving is off."));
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
    CHECK(find_text("Block cache") > 0 && find_text("SD card mode") < 0);
    CHECK(cp_tree[find_text("Block cache")].ob_y == 24);
    has = 0;

    /* the System page with every line, at both cell heights */
    answers = (1u << (CP_INFO_FREE_ALT + 1)) - 1;
    CHECK(cp_list_pages(all, NPAGES) == 1);
    for (i = 8; i <= 16; i = (short)(i + 8)) {
        cp_set_cell(8, i);
        cp_build(0);
        CHECK(cp_tree[0].ob_next == -1);
        CHECK(cp_tree[0].ob_width == 632 && cp_tree[0].ob_height == 356 * i / 16);
        CHECK(walk(0) == last_object());
    }
    frames_clear_of_border();
    frames_keep_distance();
    window_fits(480);
    window_fits(400);
    k = (short)find_text("System");
    CHECK(k > 0 && (cp_tree[k].ob_state & OS_SELECTED));
    CHECK(cp_hit(k, &index, &unused) == CP_HIT_TOPIC && index == 0);
    k = (short)find_text("Close");
    CHECK(k > 0 && cp_hit(k, &index, &unused) == CP_HIT_CLOSE);
    CHECK(cp_hit(0, &index, &unused) == CP_HIT_NONE);
    CHECK(cp_hit((short)find_text("Kernel"), &index, &unused) == CP_HIT_NONE);
    CHECK(find_text("SYSTEM") > 0);
    CHECK(!cp_has_settings() && find_text("Save") < 0 && find_text("Undo") < 0);
    CHECK(cp_tree[find_text("Kernel")].ob_y == 24);
    CHECK(cp_tree[find_text("AES version")].ob_y == 56);
    CHECK(cp_tree[find_text("Free alternate RAM")].ob_y == 120);

    /* a platform without the first line and one in the middle: no hole */
    answers = ~(1u << CP_INFO_KERNEL | 1u << CP_INFO_GEMDOS);
    cp_list_pages(all, NPAGES);
    cp_build(0);
    CHECK(find_text("Kernel") < 0 && find_text("GEMDOS version") < 0);
    CHECK(cp_tree[find_text("AES version")].ob_y == 24);
    CHECK(cp_tree[find_text("Free ST-RAM")].ob_y == 56);

    /* what an Atari TOS answers (platform/tos): two pages, facts only */
    answers = 1u << CP_INFO_AES | 1u << CP_INFO_GEMDOS | 1u << CP_INFO_FREE_ST
              | 1u << CP_INFO_FREE_ALT | 1u << CP_INFO_RESOLUTION
              | 1u << CP_INFO_PLANES;
    CHECK(cp_list_pages(all, NPAGES) == 2 && !cp_has_settings());
    cp_build(1);
    CHECK(walk(0) == last_object());
    nothing_overlaps();
    CHECK(find_text("DISPLAY") > 0 && find_text("Processor") < 0);
    CHECK(cp_tree[find_text("Resolution")].ob_y == 24);
    CHECK(cp_tree[find_text("Colour depth")].ob_y == 40);
    CHECK(find_text("Screen memory") < 0 && find_text("GPU memory") < 0);
    CHECK(find_text(CP_HINT_FACTS) > 0 && find_text(CP_HINT_SETTINGS) < 0);
    CHECK(find_text("Save") < 0 && find_text("Undo") < 0 && find_text("Close") > 0);

    test_settings();

    printf("cpanel-host: %d checks, %d failed\n", checks, failed);
    return failed ? 1 : 0;
}
