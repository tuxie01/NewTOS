/*
 * plat_tos.c -- the Control Panel on an Atari TOS (m68k, ColdFire): facts the
 * machine reports through standard calls, and no setting. There is no start
 * file to write, so the window has no Save, no Undo and no status line.
 */
#include <gem.h>
#include "../../core/page.h"
#include "../../core/text.h"
#include "../plat.h"

static short width, height, planes, colours; /* 0 = not known */

/* The screen as the VDI describes it: v_opnvwk answers the highest coordinates
 * and the number of colours (docs/api/vdi/workstation/100-v_opnvwk.md, INTOUT
 * 0, 1 and 13), vq_extnd the planes (102-vq_extnd.md, INTOUT 4). Asked once:
 * the AES starts its accessories again when the resolution changes. */
static void ask_vdi(void)
{
    static short asked;
    short in[11], out[57], handle, i, unused;

    if (asked)
        return;
    asked = 1;
    for (i = 0; i < 10; i++)
        in[i] = 1;
    in[10] = 2; /* raster coordinates */
    handle = graf_handle(&unused, &unused, &unused, &unused);
    v_opnvwk(in, &handle, out);
    if (handle == 0)
        return;
    width = (short)(out[0] + 1);
    height = (short)(out[1] + 1);
    colours = out[13];
    vq_extnd(handle, 1, out);
    planes = out[4];
    v_clsvwk(handle);
}

short plat_info(short id, char *dst, short cap)
{
    short j;

    switch (id) {
    case CP_INFO_RESOLUTION:
        ask_vdi();
        if (width <= 0 || height <= 0)
            return 0;
        j = cp_num(dst, cap, 0, (unsigned long)width);
        j = cp_str(dst, cap, j, " x ");
        cp_num(dst, cap, j, (unsigned long)height);
        return 1;
    case CP_INFO_PLANES:
        ask_vdi();
        if (planes <= 0)
            return 0;
        j = cp_num(dst, cap, 0, (unsigned long)planes);
        j = cp_str(dst, cap, j, planes == 1 ? " plane" : " planes");
        /* Above 8 planes INTOUT 13 counts the VDI's pens, not the colours. */
        if (planes <= 8 && colours > 0) {
            j = cp_str(dst, cap, j, ", ");
            j = cp_num(dst, cap, j, (unsigned long)colours);
            cp_str(dst, cap, j, " colours");
        }
        return 1;
    }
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
