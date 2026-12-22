/*
 * plat_tos.c -- the Control Panel on an Atari TOS (m68k, ColdFire): the
 * standard lines and nothing else. There is no start file to set.
 */
#include "../plat.h"

short plat_info(short id, char *dst, short cap)
{
    return std_info(id, dst, cap);
}

short plat_setting(short id)
{
    (void)id;
    return 0;
}

short plat_running(short id, long *value)
{
    (void)id;
    (void)value;
    return CP_RUN_UNKNOWN;
}

/* Without a setting the core reads and saves nothing. */
short plat_load(long next[], short *status)
{
    (void)next;
    *status = CP_FILE_UNREADABLE;
    return 0;
}

const char *plat_refusal(short id)
{
    (void)id;
    return 0;
}

short plat_save(const long next[])
{
    (void)next;
    return 0;
}
