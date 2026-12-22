/* tester's own cases for design section 6.2, linked against configtxt.c of the tree */
#include <stdio.h>
#include <string.h>
#include "configtxt.h"
#include "core/page.h"
static int fails, n;
static void ref(const char *name, const char *t, int len)
{
    cf_scan s; char out[8192]; int m;
    if (len < 0) len = (int)strlen(t);
    cf_parse(t, len, &s);
    m = cf_merge(t, len, &s, CP_SCREEN(1280, 720), out, sizeof out);
    n++;
    if (!s.refused || m != -1) { fails++; printf("FAIL "); } else printf("ok   ");
    printf("refuse %-26s key='%s'\n", name, s.key);
}
static void acc(const char *name, const char *t, const char *want)
{
    cf_scan s; char out[8192]; int m, len = (int)strlen(t);
    cf_parse(t, len, &s);
    m = cf_merge(t, len, &s, CP_SCREEN(1280, 720), out, sizeof out);
    n++;
    if (s.refused || m != (int)strlen(want) || memcmp(out, want, m)) {
        fails++; printf("FAIL accept %s refused=%d key='%s' m=%d\n%.*s<<\n", name, s.refused, s.key, m, m > 0 ? m : 0, out);
    } else printf("ok   accept %s\n", name);
}
int main(void)
{
#define R(a, b) ref(a, b, -1)
    R("[EDID=x] key", "[EDID=VSC-TD2220]\nhdmi_mode=16\n");
    R("[HDMI:0] key", "[HDMI:0]\nhdmi_group=2\n");
    R("[pi400] key", "[pi400]\nhdmi_mode=4\n");
    R("group twice", "hdmi_group=2\nhdmi_group=2\n");
    R("mode twice", "hdmi_mode=82\n[pi4]\nhdmi_mode=16\n");
    R("include", "include a.txt\n");
    R("include in [pi3]", "[pi3]\ninclude a.txt\n");
    R("hdmi_group:0", "hdmi_group:0=2\n");
    R("hdmi_mode:0", "hdmi_mode:0=4\n");
    R("hdmi_safe", "hdmi_safe=1\n");
    R("hdmi_cvt", "hdmi_cvt=800 480 60\n");
    R("hdmi_timings", "hdmi_timings=1 2 3\n");
    R("hdmi_edid_file", "hdmi_edid_file=1\n");
    R("framebuffer_width", "framebuffer_width=800\n");
    R("framebuffer_height", "framebuffer_height=480\n");
    R("max_framebuffer_width", "max_framebuffer_width=800\n");
    R("max_framebuffer_height", "max_framebuffer_height=480\n");
    R("overscan_left", "overscan_left=16\n");
    R("overscan_scale", "overscan_scale=1\n");
    acc("comments, commented key, non-ASCII, LF",
        "# \xc3\xa4 hdmi_mode=4\n#hdmi_mode=16\nhdmi_group=2\nhdmi_mode=82\nx=\xc3\xbc\n",
        "# \xc3\xa4 hdmi_mode=4\n#hdmi_mode=16\nhdmi_group=2\nhdmi_mode=85\nx=\xc3\xbc\n");
    acc("CR LF kept", "a=1\r\nhdmi_group=1\r\nhdmi_mode=16\r\n", "a=1\r\nhdmi_group=2\r\nhdmi_mode=85\r\n");
    acc("[pi1]/[pi2]/[pi3]/[pi5]/[none] ignored, [all] changed",
        "[pi1]\nhdmi_mode=1\n[pi2]\nhdmi_mode=2\n[pi3]\nhdmi_mode=3\n[pi5]\nhdmi_mode=5\n[none]\nhdmi_mode=6\n[all]\nhdmi_group=2\nhdmi_mode=82\n",
        "[pi1]\nhdmi_mode=1\n[pi2]\nhdmi_mode=2\n[pi3]\nhdmi_mode=3\n[pi5]\nhdmi_mode=5\n[none]\nhdmi_mode=6\n[all]\nhdmi_group=2\nhdmi_mode=85\n");
    acc("[pi4] changed", "[pi4]\nhdmi_group=2\nhdmi_mode=82\n", "[pi4]\nhdmi_group=2\nhdmi_mode=85\n");
    acc("keys missing", "a=1\n", "a=1\n[all]\nhdmi_group=2\nhdmi_mode=85\n");
    acc("mode missing, no final newline, CR LF", "a=1\r\nhdmi_group=2", "a=1\r\nhdmi_group=2\r\n[all]\r\nhdmi_mode=85\r\n");
    printf("%d cases, %d failed\n", n, fails);
    return fails != 0;
}
