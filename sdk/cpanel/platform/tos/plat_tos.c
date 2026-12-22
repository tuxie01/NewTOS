/*
 * plat_tos.c -- the Control Panel on an Atari TOS (m68k, ColdFire): the
 * standard lines and nothing else. There is no start file to set.
 */
#include "../plat.h"

short plat_info(short id, char *dst, short cap)
{
    return std_info(id, dst, cap);
}
