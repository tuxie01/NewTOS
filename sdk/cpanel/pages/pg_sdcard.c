/* pg_sdcard.c -- Control Panel, page "SD card". */
#include "../core/page.h"

#define COUNT(a) ((short)(sizeof(a) / sizeof((a)[0])))

/* A card with a cut corner, contacts and a label */
static const cp_shape icon[] = {
    { 6, 7, 21, 21, CP_INK, CP_LIGHT_BLUE, CP_PAPER },
    { 6, 1, 15, 1, CP_NONE, CP_INK, CP_INK },
    { 6, 2, 16, 1, CP_NONE, CP_INK, CP_INK },
    { 6, 3, 17, 1, CP_NONE, CP_INK, CP_INK },
    { 6, 4, 18, 1, CP_NONE, CP_INK, CP_INK },
    { 6, 5, 19, 1, CP_NONE, CP_INK, CP_INK },
    { 6, 6, 20, 1, CP_NONE, CP_INK, CP_INK },
    { 7, 2, 14, 1, CP_NONE, CP_LIGHT_BLUE, CP_PAPER },
    { 7, 3, 15, 1, CP_NONE, CP_LIGHT_BLUE, CP_PAPER },
    { 7, 4, 16, 1, CP_NONE, CP_LIGHT_BLUE, CP_PAPER },
    { 7, 5, 17, 1, CP_NONE, CP_LIGHT_BLUE, CP_PAPER },
    { 7, 6, 18, 1, CP_NONE, CP_LIGHT_BLUE, CP_PAPER },
    { 7, 7, 19, 1, CP_NONE, CP_LIGHT_BLUE, CP_PAPER },
    { 9, 3, 2, 5, CP_NONE, CP_GOLD, CP_INK },
    { 12, 3, 2, 5, CP_NONE, CP_GOLD, CP_INK },
    { 15, 3, 2, 5, CP_NONE, CP_GOLD, CP_INK },
    { 18, 3, 2, 5, CP_NONE, CP_GOLD, CP_INK },
    { 9, 14, 15, 9, CP_INK, CP_WHITE, CP_WHITE },
};

static const char *intro[] = {
    "How the system reads and writes the SD card.",
};

static const char *sdmode_choice[] = { "Fast (multi-block)", "Compatibility" };
static const long sdmode_value[] = { 0, 1 };
static const char *sdmode_help[] = {
    "How data moves between the SD card and the system.",
    "Fast: several blocks at once, on four data lines if",
    "the card can. Compatibility: one block at a time,",
    "one line.",
    "Change it: to Compatibility if reading or saving",
    "fails with errors.",
    "Default: Fast.",
    "Risk: Compatibility makes the card much slower.",
};

static const char *bcache_choice[] = { "Off", "8 MB", "16 MB", "32 MB", "64 MB" };
static const long bcache_value[] = { 0, 8192, 16384, 32768, 65536 }; /* KiB */
static const char *bcache_help[] = {
    "Memory that keeps recently read parts of the card,",
    "so they need not be read again. Writes go to the",
    "card at once: this cache never holds unsaved data.",
    "Change it: larger if you work with many large files.",
    "Default: 32 MB.",
    "Risk: the cache is taken from TT-RAM; Off reads the",
    "card every time.",
};

static const char *pct_choice[] = { "5 %", "10 %", "25 %", "50 %" };
static const long pct_value[] = { 5, 10, 25, 50 };
static const char *pct_help[] = {
    "The largest single read that is still kept in the",
    "cache, as a share of its size (5 % of 32 MB is 1.6",
    "MB).",
    "Change it: higher if larger files are read again and",
    "again.",
    "Default: 5 %.",
    "Risk: a high share lets one long read push out most",
    "of what the cache held.",
};

static cp_setting settings[] = {
    { CP_SET_SDMODE, CP_UNIT_NONE, COUNT(sdmode_choice),
      "SD card mode", "SD card",
      sdmode_choice, 0, sdmode_value, sdmode_help, COUNT(sdmode_help) },
    { CP_SET_BCACHE, CP_UNIT_KIB, COUNT(bcache_choice),
      "Block cache", "Cache",
      bcache_choice, 0, bcache_value, bcache_help, COUNT(bcache_help) },
    { CP_SET_BCACHEPCT, CP_UNIT_PERCENT, COUNT(pct_choice),
      "Cache share", "Cache share",
      pct_choice, 0, pct_value, pct_help, COUNT(pct_help) },
};

static cp_info infos[] = {
    { CP_INFO_SD_LINES, "Data lines in use" },
};

cp_page pg_sdcard = {
    CP_PAGE_ABI, (short)sizeof(cp_page),
    "SD card",
    icon, COUNT(icon),
    intro, COUNT(intro),
    settings, COUNT(settings),
    infos, COUNT(infos),
};
