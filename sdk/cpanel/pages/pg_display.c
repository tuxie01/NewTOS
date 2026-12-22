/* pg_display.c -- Control Panel, page "Display". */
#include "../core/page.h"

#define COUNT(a) ((short)(sizeof(a) / sizeof((a)[0])))

static const char *intro[] = {
    "What the screen shows and how many colours programs get.",
    "Click a setting's name to read what it does.",
};

static const char *planes_choice[] = {
    "16-plane high colour", "32-plane true colour"
};
static const char *planes_alert[] = { "16 planes", "32 planes" };
static const long planes_value[] = { 16, 32 };
static const char *planes_help[] = {
    "How many colours programs are told the screen has.",
    "16 planes: high colour, like an Atari Falcon.",
    "32 planes: true colour, 8 bits each for red, green, blue.",
    "Change it: to 32 for a program that can use true colour.",
    "Default: 16-plane high colour.",
    "Risk: with 32 planes, a program made only for 16 planes",
    "may show empty areas instead of pictures.",
};

static cp_setting settings[] = {
    { CP_SET_PLANES, CP_UNIT_NONE, COUNT(planes_choice),
      "Colour depth", "Colours",
      planes_choice, planes_alert, planes_value, planes_help,
      COUNT(planes_help) },
};

/* The two gaps keep the room of a second setting for the choice of the
 * resolution (TASK/CPANEL02.md). */
static cp_info infos[] = {
    { CP_INFO_RESOLUTION, "Resolution" },
    { CP_INFO_GAP,        "" },
    { CP_INFO_GAP,        "" },
    { CP_INFO_SCREEN_MEM, "Screen memory" },
    { CP_INFO_GPU_MEM,    "GPU memory" },
};

cp_page pg_display = {
    CP_PAGE_ABI, (short)sizeof(cp_page),
    "Display",
    intro, COUNT(intro),
    settings, COUNT(settings),
    infos, COUNT(infos),
};
