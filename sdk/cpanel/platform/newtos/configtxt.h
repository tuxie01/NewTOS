/*
 * configtxt.h -- the two resolution keys of the firmware's config.txt,
 * hdmi_group and hdmi_mode (docs/analysis/cpanel02-resolution-design-2026-12-22.md
 * section 6.2; keys, sections and mode numbers: docs/hardware/
 * config-txt-display.md). Pure byte logic without libc, so the same code runs
 * in the accessory and in the host test (sdk/cpanel/tests/configtxt-host.c).
 *
 * Only the digits of the two values change, or missing lines are added at the
 * end; every other byte stays. A text whose meaning for these keys is not
 * certain is refused, because the firmware's rules for it are not documented.
 */
#ifndef CPANEL_CONFIGTXT_H
#define CPANEL_CONFIGTXT_H

#define CF_KEY_CAP 31 /* a key as an alert shows it, with its NUL */

typedef struct {
    short refused;        /* the text must not be edited                    */
    char key[CF_KEY_CAP]; /* refused: the key that is the reason            */
    long resolution;      /* what the text asks for: CP_SCREEN(w, h) or
                           * CP_SCREEN_... (core/page.h)                    */
    int group_at, group_len; /* place of the two values; at -1 = no line    */
    int mode_at, mode_len;
} cf_scan;

/* Read `len` bytes of config.txt. */
void cf_parse(const char *text, int len, cf_scan *s);

/* Write the text with `resolution` (one of the modes the panel offers) to
 * `out`; `s` is cf_parse()'s result for `text`. Returns the length, or -1 if
 * `cap` is too small, the text is refused or the resolution is not offered. */
int cf_merge(const char *text, int len, const cf_scan *s, long resolution,
             char *out, int cap);

#endif
