/* pg_memory.c -- Control Panel, page "Memory". */
#include "../core/page.h"

#define COUNT(a) ((short)(sizeof(a) / sizeof((a)[0])))

/* A memory module: board, four chips, contacts */
static const cp_shape icon[] = {
    { 1, 6, 30, 14, CP_INK, CP_GREEN, CP_PAPER },
    { 4, 9, 5, 7, CP_NONE, CP_BLACK, CP_INK },
    { 11, 9, 5, 7, CP_NONE, CP_BLACK, CP_INK },
    { 18, 9, 5, 7, CP_NONE, CP_BLACK, CP_INK },
    { 25, 9, 5, 7, CP_NONE, CP_BLACK, CP_INK },
    { 3, 20, 1, 4, CP_NONE, CP_INK, CP_INK },
    { 6, 20, 1, 4, CP_NONE, CP_INK, CP_INK },
    { 9, 20, 1, 4, CP_NONE, CP_INK, CP_INK },
    { 12, 20, 1, 4, CP_NONE, CP_INK, CP_INK },
    { 15, 20, 1, 4, CP_NONE, CP_INK, CP_INK },
    { 18, 20, 1, 4, CP_NONE, CP_INK, CP_INK },
    { 21, 20, 1, 4, CP_NONE, CP_INK, CP_INK },
    { 24, 20, 1, 4, CP_NONE, CP_INK, CP_INK },
    { 27, 20, 1, 4, CP_NONE, CP_INK, CP_INK },
};

static const char *intro[] = {
    "How much memory there is and how it is guarded.",
};

static const char *memprot_choice[] = { "Off", "On", "Strict" };
static const long memprot_value[] = { 0, 1, 2 };
static const char *memprot_help[] = {
    "Keeps each program out of other programs' memory. A",
    "program that breaks in is stopped with a crash",
    "report.",
    "Strict: a started program also loses access to the",
    "memory of the program that started it.",
    "Change it: Off only for a program you need that is",
    "stopped by this protection. Default: On.",
    "Risk: Off, a faulty program can damage others",
    "unnoticed.",
};

static const char *asid_choice[] = { "Off", "On", "Test (rollover)" };
static const char *asid_alert[] = { "Off", "On", "Test" };
static const long asid_value[] = { 0, 1, 2 };
static const char *asid_help[] = {
    "Lets the processor keep what it knows about a",
    "program's memory when it switches to another",
    "program. Meant to make switching faster. Test: a",
    "mode for testing the system.",
    "Change it: only if you want to try it out.",
    "Default: Off.",
    "Risk: On has not yet been proven on a real Raspberry",
    "Pi.",
};

static cp_setting settings[] = {
    { CP_SET_MEMPROT, CP_UNIT_NONE, COUNT(memprot_choice),
      "Memory protection", "Protection",
      memprot_choice, 0, memprot_value, memprot_help, COUNT(memprot_help) },
    { CP_SET_ASID, CP_UNIT_NONE, COUNT(asid_choice),
      "Address-space IDs", "Address IDs",
      asid_choice, asid_alert, asid_value, asid_help, COUNT(asid_help) },
};

static cp_info infos[] = {
    { CP_INFO_ST_RAM, "ST-RAM" },
    { CP_INFO_TT_RAM, "TT-RAM" },
};

cp_page pg_memory = {
    CP_PAGE_ABI, (short)sizeof(cp_page),
    "Memory",
    icon, COUNT(icon),
    intro, COUNT(intro),
    settings, COUNT(settings),
    infos, COUNT(infos),
};
