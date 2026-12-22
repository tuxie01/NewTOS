/*
 * cpspawn.c -- test program for the Control Panel (TASK/CPANEL03): a GEM
 * program with a menu bar that starts C:\HELLO.NAP (sdk/templates/gem-hello)
 * as its child with Pexec, each time F1 is pressed or "Start child" is chosen,
 * and stays alive under it. Unlike TeraDesk, which calls wind_new() before and
 * after a child (startprg.c, close_windows), it leaves the windows of others
 * alone, so an accessory's window must still be there when the child has ended.
 * "Quit" ends it.
 *
 *   sdk/bin/newtos-cc -nap -o CPSPAWN.NAP sdk/cpanel/tests/cpspawn.c
 */
#include <gem.h>
#include <mint/osbind.h>

#define KEY_F1 0x3B

enum { M_ROOT, M_BAR, M_ACTIVE, M_DESK, M_FILE, M_SCREEN, M_DBOX, M_ABOUT,
       M_LINE, M_ACC1, M_ACC2, M_ACC3, M_ACC4, M_ACC5, M_ACC6, M_FBOX,
       M_START, M_QUIT, M_COUNT };

#define STR(s) { .free_string = (char *)(s) }
#define BOX(l) { .index = (l) }
#define ITEM(next, s, y) { next, -1, -1, G_STRING, 0, 0, STR(s), 0, y, 20, 1 }

static OBJECT menu[M_COUNT] = {
    { -1, M_BAR, M_SCREEN, G_IBOX, 0, 0, BOX(0), 0, 0, 80, 25 },
    { M_SCREEN, M_ACTIVE, M_ACTIVE, G_BOX, 0, 0, BOX(0x1100), 0, 0, 80, 1 },
    { M_BAR, M_DESK, M_FILE, G_IBOX, 0, 0, BOX(0), 2, 0, 12, 1 },
    { M_FILE, -1, -1, G_TITLE, 0, 0, STR(" Desk "), 0, 0, 6, 1 },
    { M_ACTIVE, -1, -1, G_TITLE, 0, 0, STR(" File "), 6, 0, 6, 1 },
    { M_ROOT, M_DBOX, M_FBOX, G_IBOX, 0, 0, BOX(0), 0, 1, 80, 24 },
    { M_FBOX, M_ABOUT, M_ACC6, G_BOX, 0, 0, BOX(0xFF1100), 2, 0, 20, 8 },
    ITEM(M_LINE, "  About spawn", 0),
    { M_ACC1, -1, -1, G_STRING, 0, OS_DISABLED, STR("--------------------"), 0, 1, 20, 1 },
    ITEM(M_ACC2, "  1", 2), ITEM(M_ACC3, "  2", 3), ITEM(M_ACC4, "  3", 4),
    ITEM(M_ACC5, "  4", 5), ITEM(M_ACC6, "  5", 6), ITEM(M_DBOX, "  6", 7),
    { M_SCREEN, M_START, M_QUIT, G_BOX, 0, 0, BOX(0xFF1100), 8, 0, 20, 2 },
    ITEM(M_QUIT, "  Start child   F1", 0),
    { M_FBOX, -1, -1, G_STRING, OF_LASTOB, 0, STR("  Quit"), 0, 1, 20, 1 },
};

static void start_child(void)
{
    static char tail[2] = { 0, 0 };
    long rc;

    menu_bar(menu, 0);
    rc = Pexec(0, "C:\\HELLO.NAP", tail, 0L);
    menu_bar(menu, 1);
    graf_mouse(ARROW, 0L);
    if (rc < 0)
        form_alert(1, "[3][C:\\HELLO.NAP did not start.][ OK ]");
}

int main(void)
{
    short msg[8], d, key, ev, i, quit = 0;

    if (appl_init() < 0)
        return 1;
    for (i = 0; i < M_COUNT; i++)
        rsrc_obfix(menu, i);
    menu[M_ROOT].ob_width = menu[M_BAR].ob_width = 640;
    menu[M_BAR].ob_height += 2;
    menu[M_SCREEN].ob_y += 3;
    graf_mouse(ARROW, 0L);
    menu_bar(menu, 1);

    while (!quit) {
        ev = evnt_multi(MU_MESAG | MU_KEYBD, 0, 0, 0, 0, 0, 0, 0, 0,
                        0, 0, 0, 0, 0, msg, 0L, &d, &d, &d, &d, &key, &d);
        if ((ev & MU_KEYBD) && ((key >> 8) & 0xFF) == KEY_F1)
            start_child();
        if ((ev & MU_MESAG) && msg[0] == MN_SELECTED) {
            menu_tnormal(menu, msg[3], 1);
            if (msg[4] == M_START)
                start_child();
            quit = msg[4] == M_QUIT;
        }
    }
    menu_bar(menu, 0);
    appl_exit();
    return 0;
}
