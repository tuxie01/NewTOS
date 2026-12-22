/*
 * std_info.c -- the information lines the Control Panel gets from standard
 * TOS calls, the same on every platform.
 */
#include <gem.h>
#include <mint/osbind.h>
#include "../core/page.h"
#include "../core/text.h"
#include "plat.h"

#define ALL_FREE (-1L)
#define EINVFN_L (-32L) /* GEMDOS: no such function */

/* "<major>.<minor>", the minor number with two digits. */
static void version(char *dst, short cap, short major, short minor, short base)
{
    short j = cp_num(dst, cap, 0, (unsigned long)major);

    j = cp_str(dst, cap, j, ".");
    j = cp_num(dst, cap, j, (unsigned long)(minor / base));
    cp_num(dst, cap, j, (unsigned long)(minor % base));
}

/* The largest free block of a memory pool (docs/api/gemdos/memory/
 * 44-mxalloc.md, the -1 query), a LONG read as unsigned. A GEMDOS without
 * Mxalloc has ST-RAM only and tells it through Malloc. */
static short free_mem(short alt, unsigned long *bytes)
{
    long r = Mxalloc(ALL_FREE, alt ? 1 : 0);

    if (r == EINVFN_L) {
        if (alt)
            return 0;
        r = (long)Malloc(ALL_FREE);
    }
    *bytes = (unsigned long)r & 0xFFFFFFFFUL;
    return 1;
}

short std_info(short id, char *dst, short cap)
{
    unsigned long bytes;
    unsigned short v;

    switch (id) {
    case CP_INFO_AES: /* 0x0340 is 3.40 (docs/api/aes/application.md) */
        v = (unsigned short)_AESversion;
        version(dst, cap, (short)(v >> 8), (short)(v & 0xFF), 16);
        return 1;
    case CP_INFO_GEMDOS: /* minor number in the high byte, major in the low
                          * one: 0x3000 is 0.48 (30-sversion.md) */
        v = (unsigned short)Sversion();
        version(dst, cap, (short)(v & 0xFF), (short)(v >> 8), 10);
        return 1;
    case CP_INFO_FREE_ST:
        if (!free_mem(0, &bytes))
            return 0;
        cp_size(dst, cap, 0, bytes);
        return 1;
    case CP_INFO_FREE_ALT:
        if (!free_mem(1, &bytes))
            return 0;
        if (bytes == 0)
            cp_str(dst, cap, 0, "none");
        else
            cp_size(dst, cap, 0, bytes);
        return 1;
    }
    return 0;
}
