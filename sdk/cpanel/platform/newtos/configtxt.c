/* configtxt.c -- the resolution keys of config.txt, see configtxt.h. */
#include "configtxt.h"
#include "../../core/page.h"

/* DMT modes, all 60 Hz (docs/hardware/config-txt-display.md section 4.1). The
 * panel writes only the offered ones; the others are here to name what a file
 * already says. */
static const struct { short mode, w, h, offered; } dmt[] = {
    {  4,  640,  480, 1 },
    {  9,  800,  600, 0 },
    { 16, 1024,  768, 1 },
    { 28, 1280,  800, 0 },
    { 35, 1280, 1024, 1 },
    { 47, 1440,  900, 0 },
    { 51, 1600, 1200, 0 },
    { 58, 1680, 1050, 0 },
    { 69, 1920, 1200, 0 },
    { 82, 1920, 1080, 1 },
    { 83, 1600,  900, 0 },
    { 85, 1280,  720, 1 },
};
#define DMT_COUNT ((int)(sizeof(dmt) / sizeof(dmt[0])))

#define GROUP_DMT 2

/* Keys that set, change or override the size. A name ending in '_' stands for
 * every key that begins with it. */
static const char display_key[][20] = {
    "hdmi_group", "hdmi_mode", "hdmi_safe", "hdmi_cvt", "hdmi_timings",
    "hdmi_edid_file", "max_framebuffer_", "framebuffer_width",
    "framebuffer_height", "overscan_"
};
#define DISPLAY_KEYS ((int)(sizeof(display_key) / sizeof(display_key[0])))

static char lower(char c)
{
    return c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c;
}

static int blank(char c)
{
    return c == ' ' || c == '\t';
}

/* The text t[0..n) begins with `lit`: its length, else 0. */
static int begins(const char *t, int n, const char *lit, int any_case)
{
    int i;

    for (i = 0; lit[i]; i++)
        if (i >= n || (any_case ? lower(t[i]) : t[i]) != lit[i])
            return 0;
    return i;
}

static int is(const char *t, int n, const char *lit)
{
    return begins(t, n, lit, 0) == n;
}

static void refuse(cf_scan *s, const char *key, int n)
{
    int i;

    if (s->refused)
        return; /* the first reason is the one shown */
    s->refused = 1;
    for (i = 0; i < n && i < CF_KEY_CAP - 1; i++)
        s->key[i] = key[i];
    s->key[i] = '\0';
}

/* The place of a display key in t[0..n), in any spelling; -1 = none. */
static int find_display_key(const char *t, int n)
{
    int i, k;

    for (i = 0; i < n; i++)
        for (k = 0; k < DISPLAY_KEYS; k++)
            if (begins(t + i, n - i, display_key[k], 1))
                return i;
    return -1;
}

/* Characters of a key as it is written, for the alert: ':' and the port too,
 * but none that has a meaning in an alert. */
static int key_length(const char *t, int n)
{
    int i = 0;

    while (i < n && ((lower(t[i]) >= 'a' && lower(t[i]) <= 'z')
                     || (t[i] >= '0' && t[i] <= '9')
                     || t[i] == '_' || t[i] == ':'))
        i++;
    return i;
}

/* The digits of a plain value: 1 to 3, no leading zero. -1 = anything else. */
static int number(const char *t, int n)
{
    int v = 0, i;

    if (n < 1 || n > 3 || (n > 1 && t[0] == '0'))
        return -1;
    for (i = 0; i < n; i++) {
        if (t[i] < '0' || t[i] > '9')
            return -1;
        v = v * 10 + (t[i] - '0');
    }
    return v;
}

/* The section the lines stand in. Filters of one type replace each other,
 * filters of different types combine, [all] ends them (the hardware page,
 * section 3). */
typedef struct {
    int other; /* lines are for another machine, or for none */
    int open;  /* a filter whose effect here is not known    */
} section;

static void enter_section(section *c, const char *t, int n)
{
    c->other = 0;
    if (is(t, n, "[all]")) {
        c->open = 0;
    } else if (is(t, n, "[none]")) {
        /* How a filter after it combines with it is not documented. */
        c->other = 1;
        c->open = 1;
    } else if (is(t, n, "[pi1]") || is(t, n, "[pi2]") || is(t, n, "[pi3]")
               || is(t, n, "[pi5]")) {
        c->other = 1;
    } else if (!is(t, n, "[pi4]")) {
        c->open = 1;
    }
}

static long resolution_of(int group, int mode)
{
    int i;

    if (group == 0)
        return CP_SCREEN_AUTO;
    if (group < 0 || mode < 0)
        return CP_SCREEN_NOT_SET;
    if (group > GROUP_DMT)
        return CP_SCREEN_UNKNOWN;
    if (group == GROUP_DMT)
        for (i = 0; i < DMT_COUNT; i++)
            if (dmt[i].mode == mode)
                return CP_SCREEN(dmt[i].w, dmt[i].h);
    return CP_SCREEN_MODE(group, mode);
}

/* One line without its line end. */
static void scan_line(const char *text, int at, int n, section *c, cf_scan *s,
                      int *group, int *mode)
{
    const char *t = text + at;
    int name, i, k, v, is_group;

    if (n == 0 || t[0] == '#')
        return;
    for (name = 0; name < n && t[name] != '='; name++)
        ;
    for (i = 0; i < name && t[i] != '['; i++)
        ;
    if (i < name) {
        enter_section(c, t, n);
        return;
    }
    for (i = 0; i < n && blank(t[i]); i++)
        ;
    k = begins(t + i, n - i, "include", 1);
    if (k && key_length(t + i, n - i) == k) {
        refuse(s, "include", 7);
        return;
    }

    i = find_display_key(t, name);
    if (i < 0 || c->other)
        return;
    is_group = is(t, name, "hdmi_group");
    v = name < n ? number(t + name + 1, n - name - 1) : -1;
    if (c->open || (!is_group && !is(t, name, "hdmi_mode")) || v < 0
        || (is_group ? s->group_at : s->mode_at) >= 0) {
        refuse(s, t + i, key_length(t + i, name - i));
        return;
    }
    if (is_group) {
        *group = v;
        s->group_at = at + name + 1;
        s->group_len = n - name - 1;
    } else {
        *mode = v;
        s->mode_at = at + name + 1;
        s->mode_len = n - name - 1;
    }
}

void cf_parse(const char *text, int len, cf_scan *s)
{
    static const char control[] = "a control character";
    section c = { 0, 0 };
    int at = 0, i, n, group = -1, mode = -1;

    s->refused = 0;
    s->key[0] = '\0';
    s->group_at = s->mode_at = -1;
    s->group_len = s->mode_len = 0;

    /* Where the firmware ends a line or the text at one of these is not
     * documented; CR counts only as part of CR LF. */
    for (i = 0; i < len; i++)
        if ((unsigned char)text[i] < ' ' && text[i] != '\t' && text[i] != '\n'
            && !(text[i] == '\r' && i + 1 < len && text[i + 1] == '\n'))
            refuse(s, control, (int)sizeof(control) - 1);

    while (at < len) {
        for (n = 0; at + n < len && text[at + n] != '\n'; n++)
            ;
        i = n > 0 && at + n < len && text[at + n - 1] == '\r' ? n - 1 : n;
        scan_line(text, at, i, &c, s, &group, &mode);
        at += n + 1;
    }
    s->resolution = s->refused ? CP_SCREEN_UNKNOWN : resolution_of(group, mode);
}

/* ---- the new text --------------------------------------------------------- */

typedef struct {
    char *b;
    int n, cap, over;
} out_text;

static void put(out_text *o, const char *t, int n)
{
    int i;

    for (i = 0; i < n; i++) {
        if (o->n >= o->cap) {
            o->over = 1;
            return;
        }
        o->b[o->n++] = t[i];
    }
}

static void put_str(out_text *o, const char *t)
{
    int n = 0;

    while (t[n])
        n++;
    put(o, t, n);
}

/* 0 to 99: every mode of the table. */
static void put_number(out_text *o, int v)
{
    char d[2];

    d[0] = (char)('0' + v / 10);
    d[1] = (char)('0' + v % 10);
    put(o, v < 10 ? d + 1 : d, v < 10 ? 1 : 2);
}

int cf_merge(const char *text, int len, const cf_scan *s, long resolution,
             char *out, int cap)
{
    out_text o;
    const char *eol = "\n";
    int i, mode = -1;

    for (i = 0; i < DMT_COUNT; i++)
        if (dmt[i].offered && CP_SCREEN(dmt[i].w, dmt[i].h) == resolution)
            mode = dmt[i].mode;
    if (s->refused || mode < 0)
        return -1;

    o.b = out;
    o.n = 0;
    o.cap = cap;
    o.over = 0;
    for (i = 0; i < len;) {
        if (i == s->group_at) {
            put_number(&o, GROUP_DMT);
            i += s->group_len;
        } else if (i == s->mode_at) {
            put_number(&o, mode);
            i += s->mode_len;
        } else {
            put(&o, &text[i++], 1);
        }
    }
    if (s->group_at < 0 || s->mode_at < 0) {
        for (i = 1; i < len; i++)
            if (text[i] == '\n' && text[i - 1] == '\r')
                eol = "\r\n";
        if (len > 0 && text[len - 1] != '\n')
            put_str(&o, eol);
        put_str(&o, "[all]");
        put_str(&o, eol);
        if (s->group_at < 0) {
            put_str(&o, "hdmi_group=");
            put_number(&o, GROUP_DMT);
            put_str(&o, eol);
        }
        if (s->mode_at < 0) {
            put_str(&o, "hdmi_mode=");
            put_number(&o, mode);
            put_str(&o, eol);
        }
    }
    return o.over ? -1 : o.n;
}
