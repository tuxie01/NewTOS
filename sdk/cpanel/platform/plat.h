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

/* The settings half. No page has a setting yet, so the core does not call
 * these and no platform defines them; they arrive with TASK/CPANEL04.md. */
short plat_setting(short id);                /* 1 = this platform has it     */
short plat_running(short id, long *value);   /* 0 = not available            */
short plat_load(long next[], short *status); /* next-start values            */
short plat_save(const long next[]);          /* 0 = failed, alert shown      */

/* The lines every TOS answers with standard calls (std_info.c); the
 * platforms' plat_info() hand over to it. */
short std_info(short id, char *dst, short cap);

#endif
