/*
 * panel.c -- "Control Panel", the desk accessory: menu entry, window and
 * event loop (docs/analysis/control-panel-design-2026-12-22.md sections 3
 * and 4; the accessory contract is docs/api/aes/accessories.md section 4).
 *
 * The window stays open beside the running program. The accessory only ever
 * waits in evnt_multi() (and in the alerts of saving and closing); it takes the
 * screen lock to draw and never the mouse.
 */
#include <gem.h>
#include "draw.h"
#include "model.h"
#include "../platform/plat.h"

#define WIN_KIND (NAME | CLOSER | MOVER)

#define KEY_UP   0x48 /* scan codes, high byte of the key word */
#define KEY_DOWN 0x50

/* The AES may keep the pointers to these two: they live as long as we do. */
static char menu_title[] = "  Control Panel";
static char win_title[] = "Control Panel";

static cp_page *pages[] = {
    &pg_system, &pg_cpu, &pg_display, &pg_memory, &pg_sdcard, &pg_input
};

static short ap_id, menu_id;
static short npages;
static short page;        /* the page shown                               */
static short win = -1;    /* our window, -1 = none                        */
static short knows_owner; /* this AES answers wind_get(WF_OWNER)          */
static short placed;      /* win_x/win_y hold the last position           */
static short win_x, win_y;

/* What the AES says about window `win`. */
static short is_ours(void)
{
    short owner = -1, open = 0, top, bottom;

    return wind_get(win, WF_OWNER, &owner, &open, &top, &bottom)
           && owner == ap_id && open;
}

/* After a program the shell removes every window, ours included, and tells no
 * owner. After a program's child (Pexec) only the child's windows go and ours
 * stays. AC_CLOSE arrives in both cases, before the windows are removed, so it
 * does not say which one it is. Therefore the AES is asked each time the
 * handle is about to be used: the window is still ours if it is open and its
 * owner is this accessory. */
static void check_window(void)
{
    if (win >= 0 && knows_owner && !is_ours())
        win = -1;
}

/* Draw the visible parts of the window inside `dirty`. */
static void redraw(const GRECT *dirty)
{
    GRECT work, r;

    wind_update(BEG_UPDATE);
    wind_get_grect(win, WF_WORKXYWH, &work);
    graf_mouse(M_OFF, 0L);
    if (cp_paint_open()) {
        wind_get_grect(win, WF_FIRSTXYWH, &r);
        while (r.g_w > 0 && r.g_h > 0) {
            if (rc_intersect(dirty, &r))
                cp_paint(work.g_x, work.g_y, &r);
            wind_get_grect(win, WF_NEXTXYWH, &r);
        }
        cp_paint_close();
    }
    graf_mouse(M_ON, 0L);
    wind_update(END_UPDATE);
}

static void redraw_part(short part, short index)
{
    GRECT work, r;

    wind_get_grect(win, WF_WORKXYWH, &work);
    cp_area(part, index, &r);
    r.g_x = (short)(r.g_x + work.g_x);
    r.g_y = (short)(r.g_y + work.g_y);
    redraw(&r);
}

/* Other values in the settings: show them. The window may have gone away
 * while an alert was waiting for its answer. */
static void settings_changed(void)
{
    cp_update();
    check_window();
    if (win >= 0)
        redraw_part(CP_AREA_PAGE, 0);
}

static void show_page(short n)
{
    short before = page;

    page = n;
    cp_build(page);
    if (page != before) {
        redraw_part(CP_AREA_TOPIC, before);
        redraw_part(CP_AREA_TOPIC, page);
    }
    redraw_part(CP_AREA_PAGE, 0);
}

/* The window for the present height of the work area; 0 = too large. */
static short window_fits(const GRECT *desk, GRECT *outer)
{
    GRECT work;

    work.g_x = desk->g_x;
    work.g_y = desk->g_y;
    work.g_w = cp_scale_x(CP_WORK_W);
    work.g_h = cp_work_h();
    wind_calc_grect(WC_BORDER, WIN_KIND, &work, outer);
    return outer->g_w <= desk->g_w && outer->g_h <= desk->g_h;
}

static void open_window(void)
{
    GRECT desk, outer;

    check_window();
    if (win >= 0) {
        wind_set(win, WF_TOP, 0, 0, 0, 0);
        return;
    }

    if (cp_has_settings())
        cp_reload();
    wind_get_grect(0, WF_WORKXYWH, &desk);
    cp_set_low(0);
    if (!window_fits(&desk, &outer)) {
        cp_set_low(1);
        if (!window_fits(&desk, &outer)) {
            form_alert(1, cp_has_settings()
                              ? "[1][The Control Panel needs|a screen of 640 x 480|"
                                "or more.][ OK ]"
                              : "[1][The Control Panel needs|a screen of 640 x 400|"
                                "or more.][ OK ]");
            return;
        }
    }
    cp_build(page);
    if (!placed) {
        win_x = (short)(desk.g_x + (desk.g_w - outer.g_w) / 2);
        win_y = (short)(desk.g_y + (desk.g_h - outer.g_h) / 2);
        placed = 1;
    }
    outer.g_x = win_x;
    outer.g_y = win_y;

    win = wind_create_grect(WIN_KIND, &outer);
    if (win < 0) {
        win = -1;
        form_alert(1, "[1][There is no free window.|Close one and try again.]"
                      "[ OK ]");
        return;
    }
    wind_set_str(win, WF_NAME, win_title);
    if (!wind_open_grect(win, &outer)) {
        wind_delete(win);
        win = -1;
        return;
    }
    /* This window is ours and open. An AES that says otherwise does not know
     * the field and left the answer to chance. */
    if (knows_owner)
        knows_owner = is_ours();
}

static void close_window(void)
{
    wind_close(win);
    wind_delete(win);
    win = -1;
}

/* The file is read again first: another program may have changed it since the
 * window was opened, and nothing it wrote may be lost. */
static void save(void)
{
    char question[CP_ALERT_SIZE];

    cp_reload();
    if (cp_changes() > 0) {
        cp_save_alert(question, (short)sizeof(question), pages,
                      (short)(sizeof(pages) / sizeof(pages[0])));
        if (form_alert(1, question) == 1)
            cp_save();
    }
    settings_changed();
}

/* The Close button and the closer: ask about unsaved choices. This question is
 * the confirmation, Save does not ask a second time. */
static void ask_and_close(void)
{
    short answer;

    if (cp_changes() > 0) {
        answer = form_alert(1, "[2][Save the changes for|the next start?]"
                               "[Save|Discard|Cancel]");
        if (answer == 1) {
            cp_reload();
            if (!cp_file_ok() || (cp_changes() > 0 && !cp_save())) {
                settings_changed();
                return;
            }
        } else if (answer == 2) {
            cp_discard();
        } else {
            settings_changed();
            return;
        }
    }
    check_window();
    if (win >= 0)
        close_window();
}

static void on_message(const short msg[8])
{
    if (msg[0] == AC_OPEN) {
        if (msg[4] == menu_id)
            open_window();
        return;
    }
    if (msg[0] == AC_CLOSE) {
        /* Never close or delete the window here. An AES that cannot tell the
         * owner of a window leaves only the usual assumption: it is gone. */
        if (msg[3] == menu_id && !knows_owner)
            win = -1;
        return;
    }

    check_window();
    if (win < 0 || msg[3] != win)
        return;
    switch (msg[0]) {
    case WM_REDRAW:
        redraw((const GRECT *)&msg[4]);
        break;
    case WM_TOPPED:
        wind_set(win, WF_TOP, 0, 0, 0, 0);
        break;
    case WM_MOVED:
        wind_set_grect(win, WF_CURRXYWH, (const GRECT *)&msg[4]);
        win_x = msg[4];
        win_y = msg[5];
        break;
    case WM_CLOSED:
        ask_and_close();
        break;
    }
}

static void on_button(short mx, short my)
{
    GRECT work;
    const char *refusal = 0;
    short hit, n = 0, choice = 0, unused;

    check_window();
    if (win < 0 || wind_find(mx, my) != win)
        return;
    wind_get_grect(win, WF_WORKXYWH, &work);
    hit = cp_hit((short)(mx - work.g_x), (short)(my - work.g_y), &n, &choice);

    switch (hit) {
    case CP_HIT_TOPIC:
        show_page(n); /* also the current one: its values are read again */
        break;
    case CP_HIT_CHOICE:
        if (cp_file_ok())
            refusal = plat_refusal(cp_shown(n)->id);
        if (cp_file_ok() && !refusal) {
            cp_choose(cp_shown(n)->id, cp_shown(n)->value[choice]);
            cp_show_help(n);
            redraw_part(CP_AREA_SETTING, n);
            redraw_part(CP_AREA_DETAIL, 0);
            redraw_part(CP_AREA_STATUS, 0);
        }
        /* fall through */
    case CP_HIT_NAME:
        cp_show_help(n);
        redraw_part(CP_AREA_HELP, 0);
        break;
    case CP_HIT_SAVE:
        if (!cp_file_ok()) {
            hit = CP_HIT_NONE;
            break;
        }
        /* fall through */
    case CP_HIT_UNDO:
    case CP_HIT_CLOSE:
        cp_press(hit);
        redraw_part(CP_AREA_BUTTON, hit);
        break;
    }
    evnt_button(1, 1, 0, &unused, &unused, &unused, &unused);
    if (refusal)
        form_alert(1, refusal);
    if (hit != CP_HIT_SAVE && hit != CP_HIT_UNDO && hit != CP_HIT_CLOSE)
        return;

    cp_press(CP_HIT_NONE);
    check_window();
    if (win < 0)
        return;
    redraw_part(CP_AREA_BUTTON, hit);
    if (hit == CP_HIT_SAVE) {
        save();
    } else if (hit == CP_HIT_UNDO) {
        cp_undo();
        settings_changed();
    } else {
        ask_and_close();
    }
}

static void on_key(short key)
{
    short scan = (short)((key >> 8) & 0xFF);

    check_window();
    if (win < 0)
        return;
    if (scan == KEY_UP && page > 0)
        show_page((short)(page - 1));
    else if (scan == KEY_DOWN && page < npages - 1)
        show_page((short)(page + 1));
}

int main(void)
{
    short msg[8];
    short wchar, hchar, wbox, hbox, w1, w2, w3, w4;
    short mx, my, mb, ks, key, clicks, ev;

    ap_id = appl_init();
    if (ap_id < 0)
        return 1;
    graf_handle(&wchar, &hchar, &wbox, &hbox);
    cp_set_cell(wchar, hchar);
    knows_owner = wind_get(0, WF_OWNER, &w1, &w2, &w3, &w4) != 0;
    npages = cp_list_pages(pages, (short)(sizeof(pages) / sizeof(pages[0])));

    menu_id = npages > 0 ? menu_register(ap_id, menu_title) : -1;
    if (menu_id < 0) {
        /* Nothing to show or no free entry in the Desk menu. An accessory
         * must not end (accessories.md section 4, point 6). */
        for (;;)
            evnt_mesag(msg);
    }

    for (;;) {
        ev = evnt_multi((short)(win >= 0 ? MU_MESAG | MU_BUTTON | MU_KEYBD : MU_MESAG),
                        1, 1, 1,
                        0, 0, 0, 0, 0,
                        0, 0, 0, 0, 0,
                        msg, 0L,
                        &mx, &my, &mb, &ks, &key, &clicks);
        if (ev & MU_MESAG)
            on_message(msg);
        if (ev & MU_BUTTON)
            on_button(mx, my);
        if (ev & MU_KEYBD)
            on_key(key);
    }
}
