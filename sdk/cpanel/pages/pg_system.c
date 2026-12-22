/* pg_system.c -- Control Panel, page "System": read-only facts. */
#include "../core/page.h"

static const char *intro[] = {
    "Facts about this computer and its system software.",
    "Nothing on this page can be changed.",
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
    intro, (short)(sizeof(intro) / sizeof(intro[0])),
    0, 0,
    infos, (short)(sizeof(infos) / sizeof(infos[0])),
};
