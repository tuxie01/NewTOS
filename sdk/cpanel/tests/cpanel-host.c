/*
 * cpanel-host.c -- host test of the Control Panel's page listing and object
 * tree (core/draw.c, core/text.c, pages/pg_*.c) against a fake platform. Run by
 * sdk/run-host-tests.sh. No system headers: gemlib's and mintlib's are the
 * ones under test here.
 */
#include <gem.h>
#include "../core/draw.h"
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
    cp_str(dst, cap, 0, "a value that is longer than the whole value column");
    return 1;
}

static cp_page *all[] = { &pg_system };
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

int main(void)
{
    char b[8];
    short i, k, index = -1;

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

    /* limits of every page's texts */
    for (i = 0; i < NPAGES; i++) {
        CHECK(all[i]->abi == CP_PAGE_ABI && all[i]->size == (short)sizeof(cp_page));
        CHECK(len(all[i]->title) <= 16);
        CHECK(all[i]->nintro <= CP_HELP_LINES);
        for (k = 0; k < all[i]->nintro; k++)
            CHECK(len(all[i]->intro[k]) <= CP_HELP_CHARS);
        CHECK(all[i]->ninfos <= CP_INFO_LINES);
        for (k = 0; k < all[i]->ninfos; k++)
            CHECK(len(all[i]->infos[k].label) < CP_LABEL_CHARS);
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

    /* the System page with every line, at both cell heights */
    answers = ~0u;
    CHECK(cp_list_pages(all, NPAGES) == 1);
    for (i = 8; i <= 16; i = (short)(i + 8)) {
        cp_set_cell(8, i);
        cp_build(0);
        CHECK(cp_tree[0].ob_next == -1);
        CHECK(cp_tree[0].ob_width == 632 && cp_tree[0].ob_height == 356 * i / 16);
        CHECK(walk(0) == last_object());
    }
    frames_clear_of_border();
    window_fits(480);
    window_fits(400);
    k = (short)find_text("System");
    CHECK(k > 0 && (cp_tree[k].ob_state & OS_SELECTED));
    CHECK(cp_hit(k, &index) == CP_HIT_TOPIC && index == 0);
    k = (short)find_text("Close");
    CHECK(k > 0 && cp_hit(k, &index) == CP_HIT_CLOSE);
    CHECK(cp_hit(0, &index) == CP_HIT_NONE);
    CHECK(cp_hit((short)find_text("Kernel"), &index) == CP_HIT_NONE);
    CHECK(find_text("SYSTEM") > 0);
    CHECK(cp_tree[find_text("Kernel")].ob_y == 32);
    CHECK(cp_tree[find_text("AES version")].ob_y == 64);
    CHECK(cp_tree[find_text("Free alternate RAM")].ob_y == 128);

    /* a platform without the first line and one in the middle: no hole */
    answers = ~(1u << CP_INFO_KERNEL | 1u << CP_INFO_GEMDOS);
    cp_list_pages(all, NPAGES);
    cp_build(0);
    CHECK(find_text("Kernel") < 0 && find_text("GEMDOS version") < 0);
    CHECK(cp_tree[find_text("AES version")].ob_y == 32);
    CHECK(cp_tree[find_text("Free ST-RAM")].ob_y == 64);

    printf("cpanel-host: %d checks, %d failed\n", checks, failed);
    return failed ? 1 : 0;
}
