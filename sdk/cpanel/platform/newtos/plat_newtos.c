/*
 * plat_newtos.c -- the Control Panel on NewTOS: the standard lines and what
 * the kernel tells through its own Ssystem modes (docs/api/gemdos/
 * 154-ssystem.md, "System-information modes").
 */
#include "../../core/page.h"
#include "../../core/text.h"
#include "../plat.h"

#define SSYSTEM           0x154
#define S_NEWTOS_KVERSION 2019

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

short plat_info(short id, char *dst, short cap)
{
    if (id == CP_INFO_KERNEL) {
        /* The kernel copies at most cap - 1 characters and a NUL. */
        if (ssystem(S_NEWTOS_KVERSION, (long)dst, cap) != 0)
            cp_str(dst, cap, 0, "not available");
        return 1;
    }
    return std_info(id, dst, cap);
}
