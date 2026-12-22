/*
 * configtxt-host.c -- host test of the editor for hdmi_group and hdmi_mode in
 * config.txt (sdk/cpanel/platform/newtos/configtxt.c). Run by
 * sdk/run-host-tests.sh with the path of boot/rpi4/config.txt.
 */
#include <stdio.h>
#include <string.h>

#include "../core/page.h"
#include "../platform/newtos/configtxt.h"

#define CAP 4096

static int fails, checks;

#define CHECK(c) do { checks++; if (!(c)) { fails++; \
    printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static const struct { long size; const char *digits; } modes[] = {
    { CP_SCREEN(1280, 1024), "35" }, { CP_SCREEN(1280, 720), "85" },
    { CP_SCREEN(1024, 768), "16" },  { CP_SCREEN(640, 480), "4" },
    { CP_SCREEN(1920, 1080), "82" },
};

static long size_in(const char *t)
{
    cf_scan s;
    cf_parse(t, (int)strlen(t), &s);
    CHECK(!s.refused && s.key[0] == '\0');
    return s.resolution;
}

/* `t` with `size` chosen becomes `want`, which then says `size`. */
static void edit(int line, const char *t, long size, const char *want)
{
    char out[CAP];
    cf_scan s;
    int n;

    checks++;
    cf_parse(t, (int)strlen(t), &s);
    n = cf_merge(t, (int)strlen(t), &s, size, out, CAP);
    if (n != (int)strlen(want) || memcmp(out, want, (size_t)n)) {
        fails++;
        printf("FAIL line %d\n  got  [%.*s] (%d)\n  want [%s]\n", line,
               n < 0 ? 0 : n, out, n, want);
        return;
    }
    CHECK(size_in(want) == size);
}
#define EDIT(t, size, want) edit(__LINE__, t, size, want)

static void refused_n(int line, const char *t, int len, const char *key)
{
    char out[CAP];
    cf_scan s;

    checks++;
    memset(out, 'x', sizeof(out));
    cf_parse(t, len, &s);
    if (!s.refused || strcmp(s.key, key) || s.resolution != CP_SCREEN_UNKNOWN
        || cf_merge(t, len, &s, CP_SCREEN(1280, 720), out, CAP) != -1 || out[0] != 'x') {
        fails++;
        printf("FAIL line %d: refused %d, key [%s], want [%s]\n", line, s.refused,
               s.key, key);
    }
}
#define REFUSED(t, key) refused_n(__LINE__, t, (int)strlen(t), key)

#define S720  CP_SCREEN(1280, 720)
#define S1080 CP_SCREEN(1920, 1080)

/* The shipped file through every mode and back: only the digits change. */
static void shipped(const char *path, int crlf)
{
    static char first[CAP], now[CAP], out[CAP];
    char raw[CAP];
    int len = 0, n, at, i, k, raw_len;
    cf_scan s;
    FILE *f = fopen(path, "rb");

    CHECK(f != NULL);
    if (!f)
        return;
    raw_len = (int)fread(raw, 1, CAP, f);
    fclose(f);
    CHECK(raw_len > 0 && raw_len < CAP);
    for (i = 0; i < raw_len && len < CAP - 1; i++) {
        if (crlf && raw[i] == '\n')
            first[len++] = '\r';
        first[len++] = raw[i];
    }
    memcpy(now, first, (size_t)len);
    n = len;

    cf_parse(now, n, &s);
    CHECK(!s.refused && s.resolution == S1080);
    CHECK(s.group_at > 0 && s.mode_at > 0 && s.mode_len == 2);
    at = s.mode_at;
    for (k = 0; k < (int)(sizeof(modes) / sizeof(modes[0])); k++) {
        int d = (int)strlen(modes[k].digits);
        cf_parse(now, n, &s);
        CHECK(!s.refused && s.mode_at == at);
        n = cf_merge(now, n, &s, modes[k].size, out, CAP);
        CHECK(n == len - 2 + d);
        CHECK(n > at && !memcmp(out, first, (size_t)at));
        CHECK(!memcmp(out + at, modes[k].digits, (size_t)d));
        CHECK(!memcmp(out + at + d, first + at + 2, (size_t)(len - at - 2)));
        memcpy(now, out, (size_t)n);
        cf_parse(now, n, &s);
        CHECK(!s.refused && s.resolution == modes[k].size);
    }
    CHECK(n == len && !memcmp(now, first, (size_t)len));
}

int main(int argc, char **argv)
{
    char out[CAP];
    cf_scan s;
    int i;
    static const char *const other_keys[] = {
        "hdmi_group:0", "hdmi_mode:0", "hdmi_group:1", "hdmi_mode:1", "hdmi_safe",
        "hdmi_safe:0", "hdmi_cvt", "hdmi_timings", "hdmi_edid_file",
        "framebuffer_width", "framebuffer_height", "max_framebuffer_width",
        "max_framebuffer_height", "max_framebuffers_x", "overscan_left",
        "overscan_right", "overscan_top", "overscan_bottom", "overscan_scale"
    };

    CHECK(argc == 2);
    if (argc == 2) {
        shipped(argv[1], 0);
        shipped(argv[1], 1);
    }

    /* what a file says */
    CHECK(size_in("hdmi_group=2\nhdmi_mode=82\n") == S1080);
    CHECK(size_in("hdmi_mode=4\nhdmi_group=2") == CP_SCREEN(640, 480));
    CHECK(size_in("hdmi_group=2\nhdmi_mode=28\n") == CP_SCREEN(1280, 800));
    CHECK(size_in("hdmi_group=2\nhdmi_mode=87\n") == CP_SCREEN_MODE(2, 87));
    CHECK(size_in("hdmi_group=1\nhdmi_mode=16\n") == CP_SCREEN_MODE(1, 16));
    CHECK(size_in("hdmi_group=0\nhdmi_mode=82\n") == CP_SCREEN_AUTO);
    CHECK(size_in("hdmi_group=0\n") == CP_SCREEN_AUTO);
    CHECK(size_in("hdmi_group=3\nhdmi_mode=4\n") == CP_SCREEN_UNKNOWN);
    CHECK(size_in("hdmi_group=2\n") == CP_SCREEN_NOT_SET);
    CHECK(size_in("hdmi_mode=82\n") == CP_SCREEN_NOT_SET);
    CHECK(size_in("") == CP_SCREEN_NOT_SET);

    /* comments, foreign lines, line ends, bytes above 127 */
    EDIT("#hdmi_mode=16\n# hdmi_group \xE2\x94\x80 text\n\n  \t\nhdmi_group=1\r\n"
         "hdmi_mode=16\narm_64bit=1\r\nhdmi_force_hotplug=1\ndisable_overscan=1\n"
         "hdmi_force_mode=1\nkernel=hdmi_mode",
         S720,
         "#hdmi_mode=16\n# hdmi_group \xE2\x94\x80 text\n\n  \t\nhdmi_group=2\r\n"
         "hdmi_mode=85\narm_64bit=1\r\nhdmi_force_hotplug=1\ndisable_overscan=1\n"
         "hdmi_force_mode=1\nkernel=hdmi_mode");
    EDIT("hdmi_mode=107\nhdmi_group=0", CP_SCREEN(640, 480), "hdmi_mode=4\nhdmi_group=2");

    /* sections that count, and those for other machines */
    EDIT("[all]\nhdmi_group=2\n[pi4]\nhdmi_mode=82\n", S720,
         "[all]\nhdmi_group=2\n[pi4]\nhdmi_mode=85\n");
    EDIT("[pi3]\nhdmi_group=1\nhdmi_mode=4\nhdmi_safe=1\n[pi4]\nhdmi_group=2\nhdmi_mode=82\n",
         S720,
         "[pi3]\nhdmi_group=1\nhdmi_mode=4\nhdmi_safe=1\n[pi4]\nhdmi_group=2\nhdmi_mode=85\n");
    EDIT("hdmi_group=2\nhdmi_mode=82\n[pi1]\nhdmi_mode=1\n[pi2]\nhdmi_mode=2\n"
         "[pi5]\nhdmi_mode=5\n[none]\nhdmi_mode=6\n", S720,
         "hdmi_group=2\nhdmi_mode=85\n[pi1]\nhdmi_mode=1\n[pi2]\nhdmi_mode=2\n"
         "[pi5]\nhdmi_mode=5\n[none]\nhdmi_mode=6\n");
    EDIT("[none]\nhdmi_mode=6\n[all]\nhdmi_group=2\nhdmi_mode=82\n", S720,
         "[none]\nhdmi_mode=6\n[all]\nhdmi_group=2\nhdmi_mode=85\n");
    EDIT("[EDID=VSC-TD2220]\ngpu_mem=64\n[all]\nhdmi_group=2\nhdmi_mode=82\n", S720,
         "[EDID=VSC-TD2220]\ngpu_mem=64\n[all]\nhdmi_group=2\nhdmi_mode=85\n");

    /* missing keys: only the missing lines, at the end, with the file's line end */
    EDIT("", S720, "[all]\nhdmi_group=2\nhdmi_mode=85\n");
    EDIT("a=1", S720, "a=1\n[all]\nhdmi_group=2\nhdmi_mode=85\n");
    EDIT("a=1\r\nb=2", S720, "a=1\r\nb=2\r\n[all]\r\nhdmi_group=2\r\nhdmi_mode=85\r\n");
    EDIT("hdmi_group=1\n[pi3]\n", S720, "hdmi_group=2\n[pi3]\n[all]\nhdmi_mode=85\n");
    EDIT("hdmi_mode=4\n", S720, "hdmi_mode=85\n[all]\nhdmi_group=2\n");
    EDIT("[pi3]\nhdmi_group=2\nhdmi_mode=4\n", S720,
         "[pi3]\nhdmi_group=2\nhdmi_mode=4\n[all]\nhdmi_group=2\nhdmi_mode=85\n");

    /* refused: active twice */
    REFUSED("hdmi_group=2\nhdmi_mode=82\nhdmi_mode=4\n", "hdmi_mode");
    REFUSED("hdmi_group=2\nhdmi_group=2\nhdmi_mode=4\n", "hdmi_group");
    REFUSED("hdmi_group=2\nhdmi_mode=82\n[pi4]\nhdmi_mode=82\n", "hdmi_mode");
    /* sections whose effect is not known */
    REFUSED("[EDID=VSC-TD2220]\nhdmi_mode=4\n", "hdmi_mode");
    REFUSED("[HDMI:1]\nhdmi_group=2\n", "hdmi_group");
    REFUSED("[pi400]\noverscan_left=4\n", "overscan_left");
    REFUSED("[HDMI:0]\n[pi4]\nhdmi_mode=4\n", "hdmi_mode");
    REFUSED("[none]\n[pi4]\nhdmi_mode=4\n", "hdmi_mode");
    REFUSED("[PI3]\nhdmi_mode=4\n", "hdmi_mode");
    REFUSED(" [pi3]\nhdmi_mode=4\n", "hdmi_mode");
    REFUSED("[pi3] # old\nhdmi_mode=4\n", "hdmi_mode");
    /* include */
    REFUSED("hdmi_group=2\nhdmi_mode=82\ninclude extra.txt\n", "include");
    REFUSED(" Include extra.txt\n", "include");
    REFUSED("[pi3]\ninclude extra.txt\n", "include");
    /* spellings the documentation does not decide */
    REFUSED(" hdmi_mode=82\n", "hdmi_mode");
    REFUSED("hdmi_mode =82\n", "hdmi_mode");
    REFUSED("hdmi_mode= 82\n", "hdmi_mode");
    REFUSED("hdmi_mode=82 \n", "hdmi_mode");
    REFUSED("hdmi_mode=82 # 1080p\n", "hdmi_mode");
    REFUSED("HDMI_MODE=82\n", "HDMI_MODE");
    REFUSED("hdmi_mode=0x52\n", "hdmi_mode");
    REFUSED("hdmi_mode=082\n", "hdmi_mode");
    REFUSED("hdmi_mode=1000\n", "hdmi_mode");
    REFUSED("hdmi_mode=\n", "hdmi_mode");
    REFUSED("hdmi_mode\n", "hdmi_mode");
    REFUSED(" # hdmi_mode=82\n", "hdmi_mode");
    REFUSED("\xEF\xBB\xBFhdmi_mode=82\n", "hdmi_mode");
    /* line ends and text ends the documentation does not decide */
    REFUSED("hdmi_group=2\rhdmi_mode=82\r", "a control character");
    REFUSED("hdmi_group=2\r\nhdmi_mode=82\r\r\n", "a control character");
    REFUSED("hdmi_group=2\nhdmi_mode=82\n\032", "a control character");
    refused_n(__LINE__, "hdmi_group=2\n\0hdmi_mode=82\n", 27, "a control character");
    /* every key that sets or overrides the size, also with a harmless value */
    for (i = 0; i < (int)(sizeof(other_keys) / sizeof(other_keys[0])); i++) {
        snprintf(out, sizeof(out), "hdmi_group=2\nhdmi_mode=82\n%s=0\n", other_keys[i]);
        if (!strcmp(other_keys[i], "max_framebuffers_x")) /* another key */
            CHECK(size_in(out) == S1080);
        else
            REFUSED(out, other_keys[i]);
    }

    /* only the five modes are written; the buffer's end holds */
    cf_parse("hdmi_group=2\nhdmi_mode=4\n", 25, &s);
    CHECK(cf_merge("hdmi_group=2\nhdmi_mode=4\n", 25, &s, CP_SCREEN(1280, 800), out, CAP) == -1);
    CHECK(cf_merge("hdmi_group=2\nhdmi_mode=4\n", 25, &s, CP_SCREEN_AUTO, out, CAP) == -1);
    CHECK(cf_merge("hdmi_group=2\nhdmi_mode=4\n", 25, &s, S720, out, 25) == -1);
    CHECK(cf_merge("hdmi_group=2\nhdmi_mode=4\n", 25, &s, S720, out, 26) == 26);

    printf("configtxt-host: %d checks, %d failed\n", checks, fails);
    return fails ? 1 : 0;
}
