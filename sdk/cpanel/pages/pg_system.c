/* pg_system.c -- Control Panel, page "System": read-only facts. */
#include "../core/page.h"

/* A computer with its keyboard */
static const cp_shape icon[] = {
    { 4, 2, 24, 17, CP_INK, CP_PAPER, CP_PAPER },
    { 7, 5, 18, 11, CP_NONE, CP_BLUE, CP_INK },
    { 1, 21, 30, 6, CP_INK, CP_PAPER, CP_PAPER },
    { 20, 24, 8, 1, CP_NONE, CP_INK, CP_INK },
};

static const char *intro[] = {
    "Facts about this computer and its system software.",
};

static cp_info infos[] = {
    { CP_INFO_KERNEL,   "Kernel" },
    { CP_INFO_GAP,      "" },
    { CP_INFO_AES,      "AES version" },
    { CP_INFO_GEMDOS,   "GEMDOS version" },
    { CP_INFO_GAP,      "" },
    { CP_INFO_FREE_ST,  "Free ST-RAM" },
    { CP_INFO_FREE_ALT, "Free alternate RAM" },
};

cp_page pg_system = {
    CP_PAGE_ABI, (short)sizeof(cp_page),
    "System",
    icon, (short)(sizeof(icon) / sizeof(icon[0])),
    intro, (short)(sizeof(intro) / sizeof(intro[0])),
    0, 0,
    infos, (short)(sizeof(infos) / sizeof(infos[0])),
};
