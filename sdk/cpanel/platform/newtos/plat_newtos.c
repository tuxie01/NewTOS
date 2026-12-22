/*
 * plat_newtos.c -- the Control Panel on NewTOS: the standard lines and what
 * the kernel tells through its own Ssystem modes (docs/api/gemdos/
 * 154-ssystem.md, "System-information modes").
 */
#include <gem.h>
#include "../../core/page.h"
#include "../../core/text.h"
#include "../plat.h"
#include "startfile.h"

#define SSYSTEM            0x154
#define S_NEWTOS_CPUCLOCK  2000 /* requested, Hz          */
#define S_NEWTOS_CPUTEMP   2001 /* 1/1000 degree C        */
#define S_NEWTOS_CPUMEAS   2003 /* measured, Hz           */
#define S_NEWTOS_CPUPOLICY 2004 /* 2 = maximum refused    */
#define S_NEWTOS_MEMPROT   2005
#define S_NEWTOS_ASID      2006
#define S_NEWTOS_SDMODE    2007
#define S_NEWTOS_SDBUS     2008 /* data lines in use      */
#define S_NEWTOS_BCACHE    2009 /* KiB, 0 = no cache      */
#define S_NEWTOS_BCACHEPCT 2010 /* an error without cache */
#define S_NEWTOS_STRAM     2011 /* KiB                    */
#define S_NEWTOS_TTRAM     2012 /* KiB, 0 = none          */
#define S_NEWTOS_SCRWIDTH  2013 /* pixels                 */
#define S_NEWTOS_SCRHEIGHT 2014 /* pixels                 */
#define S_NEWTOS_SCRDEPTH  2015 /* bits per pixel         */
#define S_NEWTOS_GPUMEM    2016 /* KiB                    */
#define S_NEWTOS_KEYBOARD  2017
#define S_NEWTOS_SERIAL    2018
#define S_NEWTOS_KVERSION  2019
#define S_NEWTOS_INPUTMODE 2020 /* 1 = pointer stands while busy */

/* The planes of the VDI, which appl_init() stores (docs/api/aes/
 * application.md, ap_planes); there is no Ssystem mode for them. */
#define AP_PLANES          10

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
    if (id == CP_SET_RESOLUTION)
        return resolution_in_file();
    return id >= 0 && id < CP_SET_COUNT;
}

short plat_running(short id, long *value)
{
    long cache, v, w;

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
    case CP_SET_CPUCLK:
        if (!sys_value(S_NEWTOS_CPUPOLICY, &v))
            return CP_RUN_UNKNOWN;
        if (v == 2)
            return CP_RUN_DENIED;
        *value = v;
        return CP_RUN_VALUE;
    case CP_SET_PLANES:
        if (aes_global[AP_PLANES] <= 0)
            return CP_RUN_UNKNOWN;
        *value = aes_global[AP_PLANES];
        return CP_RUN_VALUE;
    case CP_SET_BUSYMOUSE:
        if (!sys_value(S_NEWTOS_INPUTMODE, &v))
            return CP_RUN_UNKNOWN;
        *value = v == 0;
        return CP_RUN_VALUE;
    case CP_SET_SERIAL:
        return sys_value(S_NEWTOS_SERIAL, value) ? CP_RUN_VALUE : CP_RUN_UNKNOWN;
    case CP_SET_RESOLUTION:
        if (!sys_value(S_NEWTOS_SCRWIDTH, &w) || !sys_value(S_NEWTOS_SCRHEIGHT, &v))
            return CP_RUN_UNKNOWN;
        *value = CP_SCREEN(w, v);
        return CP_RUN_VALUE;
    }
    return CP_RUN_UNKNOWN;
}

/* A line with a clock rate in Hz. */
static void clock_line(char *dst, short cap, long mode, const char *unit)
{
    long hz;

    if (sys_value(mode, &hz))
        cp_str(dst, cap, cp_fix1(dst, cap, 0, hz, 1000000L), unit);
    else
        cp_str(dst, cap, 0, "not available");
}

short plat_info(short id, char *dst, short cap)
{
    static const char *keyboard[] = { /* not const: see core/page.h */
        "US (built-in)", "German (built-in)", "KEYBOARD.KBD",
        "Changed by program"
    };
    long v, w;
    short j;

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
    case CP_INFO_CLOCK:
        clock_line(dst, cap, S_NEWTOS_CPUCLOCK, " MHz requested");
        return 1;
    case CP_INFO_MEASURED:
        clock_line(dst, cap, S_NEWTOS_CPUMEAS, " MHz");
        return 1;
    case CP_INFO_TEMP: /* 0xF8: degree sign of the Atari character set */
        if (sys_value(S_NEWTOS_CPUTEMP, &v))
            cp_str(dst, cap, cp_fix1(dst, cap, 0, v, 1000L), " \xF8""C");
        else
            cp_str(dst, cap, 0, "not available");
        return 1;
    case CP_INFO_RESOLUTION: /* the setting shows it, if there is one */
        if (resolution_in_file())
            return 0;
        if (sys_value(S_NEWTOS_SCRWIDTH, &w) && sys_value(S_NEWTOS_SCRHEIGHT, &v)) {
            j = cp_num(dst, cap, 0, (unsigned long)w);
            j = cp_str(dst, cap, j, " x ");
            cp_num(dst, cap, j, (unsigned long)v);
        } else {
            cp_str(dst, cap, 0, "not available");
        }
        return 1;
    case CP_INFO_SCREEN_MEM:
        if (sys_value(S_NEWTOS_SCRDEPTH, &v)) {
            j = cp_num(dst, cap, 0, (unsigned long)v);
            j = cp_str(dst, cap, j, "-bit");
            if (aes_global[AP_PLANES] > 0) {
                j = cp_str(dst, cap, j, ", VDI ");
                j = cp_num(dst, cap, j, (unsigned long)aes_global[AP_PLANES]);
                cp_str(dst, cap, j, " planes");
            }
        } else {
            cp_str(dst, cap, 0, "not available");
        }
        return 1;
    case CP_INFO_GPU_MEM:
        if (sys_value(S_NEWTOS_GPUMEM, &v))
            cp_size(dst, cap, 0, (unsigned long)v << 10);
        else
            cp_str(dst, cap, 0, "not available");
        return 1;
    case CP_INFO_KEYBOARD:
        if (sys_value(S_NEWTOS_KEYBOARD, &v) && v >= 0 && v <= 3)
            cp_str(dst, cap, 0, keyboard[v]);
        else
            cp_str(dst, cap, 0, "not available");
        return 1;
    }
    return std_info(id, dst, cap);
}
