/*
 * plat.h -- what the Control Panel's core asks of the machine it runs on
 * (docs/analysis/control-panel-design-2026-12-22.md section 5.3). One
 * directory per platform: newtos/ and tos/.
 */
#ifndef CPANEL_PLAT_H
#define CPANEL_PLAT_H

/* The text of information line `id` (CP_INFO_..., core/page.h) as it is at
 * this moment, at most cap - 1 characters and a NUL. 0 = this platform has no
 * such line; dst is then unchanged. */
short plat_info(short id, char *dst, short cap);

/* 1 = this platform has setting `id` (CP_SET_..., core/page.h). */
short plat_setting(short id);

/* The value of setting `id` the system runs with now. */
enum {
    CP_RUN_UNKNOWN, /* the system does not report it, *value unchanged     */
    CP_RUN_VALUE,   /* in *value                                           */
    CP_RUN_NONE,    /* it has no meaning now (share of a cache that is off) */
    CP_RUN_DENIED   /* CPU clock: the maximum was asked for, the firmware
                     * refused it and controls the clock                   */
};
short plat_running(short id, long *value);

/* Read the start file: the values of the next start in next[CP_SET_...].
 * Returns 1, or 0 when the file could not be read completely: next[] is then
 * unchanged and nothing can be saved. *status says what was found. */
enum {
    CP_FILE_READ,       /* read completely                                 */
    CP_FILE_MISSING,    /* there is none: the defaults apply               */
    CP_FILE_UNREADABLE,
    CP_FILE_TOO_LARGE
};
short plat_load(long next[], short *status);

/* Why setting `id` cannot be changed now, in the state the last plat_load()
 * found: the alert to show. 0 = it can be changed. */
const char *plat_refusal(short id);

/* Write next[] to the start file, in the state the last plat_load() found it.
 * The resolution stands in a second file; only a file with a changed setting is
 * written. 0 = failed: the platform has shown an alert that says which step. */
enum {
    CP_SAVED = 1,
    CP_SAVED_KEPT /* CONFIG.BAK was not replaced: it holds the last size that
                   * ran, and the old file asked for another one */
};
short plat_save(const long next[]);

/* The lines every TOS answers with standard calls (std_info.c); the
 * platforms' plat_info() hand over to it. */
short std_info(short id, char *dst, short cap);

#endif
