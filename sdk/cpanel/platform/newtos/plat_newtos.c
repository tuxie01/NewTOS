/*
 * plat_newtos.c -- the Control Panel on NewTOS: the standard lines and what
 * the kernel tells through its own Ssystem modes (docs/api/gemdos/
 * 154-ssystem.md, "System-information modes").
 */
#include "../../core/page.h"
#include "../../core/text.h"
#include "../plat.h"

#define SSYSTEM            0x154
#define S_NEWTOS_MEMPROT   2005
#define S_NEWTOS_ASID      2006
#define S_NEWTOS_SDMODE    2007
#define S_NEWTOS_SDBUS     2008 /* data lines in use      */
#define S_NEWTOS_BCACHE    2009 /* KiB, 0 = no cache      */
#define S_NEWTOS_BCACHEPCT 2010 /* an error without cache */
#define S_NEWTOS_STRAM     2011 /* KiB                    */
#define S_NEWTOS_TTRAM     2012 /* KiB, 0 = none          */
#define S_NEWTOS_KVERSION  2019

/* GEMDOS Ssystem by the native trap ABI (id in x8, arguments in x0..x2, LONG
 * result in x0); a kernel call may change the caller-saved vector registers
 * (the clobber list of mintlib's osbind.h). */
static long ssystem(long mode, long arg1, long arg2)
{
    register long x8 __asm__("x8") = SSYSTEM;
    register long x0 __asm__("x0") = mode;
    register long x1 __asm__("x1") = arg1;
    register long x2 __asm__("x2") = arg2;

    __asm__ volatile("svc #1"
                     : "+r"(x0)
                     : "r"(x8), "r"(x1), "r"(x2)
                     : "memory", "v0", "v1", "v2", "v3", "v4", "v5", "v6",
                       "v7", "v16", "v17", "v18", "v19", "v20", "v21", "v22",
                       "v23", "v24", "v25", "v26", "v27", "v28", "v29", "v30",
                       "v31");
    return x0;
}

/* A mode with a number as its answer. The kernel stores 32 bits. 0 = it does
 * not know the value. */
static short sys_value(long mode, long *value)
{
    int answer;

    if (ssystem(mode, (long)&answer, 0) != 0)
        return 0;
    *value = answer;
    return 1;
}

short plat_setting(short id)
{
    return id >= 0 && id < CP_SET_COUNT;
}

short plat_running(short id, long *value)
{
    long cache;

    switch (id) {
    case CP_SET_MEMPROT:
        return sys_value(S_NEWTOS_MEMPROT, value) ? CP_RUN_VALUE : CP_RUN_UNKNOWN;
    case CP_SET_ASID:
        return sys_value(S_NEWTOS_ASID, value) ? CP_RUN_VALUE : CP_RUN_UNKNOWN;
    case CP_SET_SDMODE:
        return sys_value(S_NEWTOS_SDMODE, value) ? CP_RUN_VALUE : CP_RUN_UNKNOWN;
    case CP_SET_BCACHE:
        return sys_value(S_NEWTOS_BCACHE, value) ? CP_RUN_VALUE : CP_RUN_UNKNOWN;
    case CP_SET_BCACHEPCT:
        if (sys_value(S_NEWTOS_BCACHEPCT, value))
            return CP_RUN_VALUE;
        return sys_value(S_NEWTOS_BCACHE, &cache) && cache == 0
                   ? CP_RUN_NONE : CP_RUN_UNKNOWN;
    }
    return CP_RUN_UNKNOWN;
}

short plat_info(short id, char *dst, short cap)
{
    long v;

    switch (id) {
    case CP_INFO_KERNEL:
        /* The kernel copies at most cap - 1 characters and a NUL. */
        if (ssystem(S_NEWTOS_KVERSION, (long)dst, cap) != 0)
            cp_str(dst, cap, 0, "not available");
        return 1;
    case CP_INFO_ST_RAM:
    case CP_INFO_TT_RAM:
        if (!sys_value(id == CP_INFO_ST_RAM ? S_NEWTOS_STRAM : S_NEWTOS_TTRAM, &v))
            cp_str(dst, cap, 0, "not available");
        else if (v == 0)
            cp_str(dst, cap, 0, "none");
        else
            cp_size(dst, cap, 0, (unsigned long)v << 10);
        return 1;
    case CP_INFO_SD_LINES:
        if (sys_value(S_NEWTOS_SDBUS, &v))
            cp_str(dst, cap, cp_num(dst, cap, 0, (unsigned long)v), "-bit");
        else
            cp_str(dst, cap, 0, "not available");
        return 1;
    }
    return std_info(id, dst, cap);
}
