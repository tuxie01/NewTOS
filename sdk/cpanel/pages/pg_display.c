/* pg_display.c -- Control Panel, page "Display". */
#include "../core/page.h"

#define COUNT(a) ((short)(sizeof(a) / sizeof((a)[0])))

/* A monitor with colour bars */
static const cp_shape icon[] = {
    { 1, 1, 30, 20, CP_INK, CP_PAPER, CP_PAPER },
    { 4, 4, 6, 14, CP_NONE, CP_BRIGHT_RED, CP_INK },
    { 10, 4, 6, 14, CP_NONE, CP_YELLOW, CP_PAPER },
    { 16, 4, 6, 14, CP_NONE, CP_BRIGHT_GREEN, CP_INK },
    { 22, 4, 6, 14, CP_NONE, CP_BLUE, CP_PAPER },
    { 13, 21, 6, 4, CP_NONE, CP_INK, CP_INK },
    { 8, 25, 16, 2, CP_NONE, CP_INK, CP_INK },
};

static const char *intro[] = {
    "What the screen shows and how many colours programs",
    "get.",
};

static const char *planes_choice[] = {
    "16-plane high colour", "32-plane true colour"
};
static const char *planes_alert[] = { "16 planes", "32 planes" };
static const long planes_value[] = { 16, 32 };
static const char *planes_help[] = {
    "How many colours programs are told the screen has.",
    "16 planes: high colour, like an Atari Falcon.",
    "32 planes: true colour, 8 bits each for red, green,",
    "blue.",
    "Change it: to 32 for a program that can use true",
    "colour.",
    "Default: 16-plane high colour.",
    "Risk: with 32 planes, a program made only for 16",
    "planes may show empty areas instead of pictures.",
};

static const char *size_choice[] = {
    "1920x1080", "1280x1024", "1280x720", "1024x768", "640x480"
};
static const long size_value[] = {
    CP_SCREEN(1920, 1080), CP_SCREEN(1280, 1024), CP_SCREEN(1280, 720),
    CP_SCREEN(1024, 768), CP_SCREEN(640, 480)
};
static const char *size_help[] = {
    "How many dots the screen shows. With fewer dots,",
    "text and windows look larger.",
    "Choose only a size your monitor can show.",
    "Change it: if 1920 x 1080 looks too small.",
    "Default: 1920 x 1080.",
    "Risk: if the screen stays black, copy CONFIG.BAK",
    "over CONFIG.TXT on another computer.",
};

static cp_setting settings[] = {
    { CP_SET_PLANES, CP_UNIT_NONE, COUNT(planes_choice),
      "Colour depth", "Colours",
      planes_choice, planes_alert, planes_value, planes_help,
      COUNT(planes_help) },
    { CP_SET_RESOLUTION, CP_UNIT_SCREEN, COUNT(size_choice),
      "Resolution", "Resolution",
      size_choice, 0, size_value, size_help, COUNT(size_help) },
};

/* Resolution and colour depth are lines where they cannot be chosen
 * (platform/plat.h). */
static cp_info infos[] = {
    { CP_INFO_RESOLUTION, "Resolution" },
    { CP_INFO_PLANES,     "Colour depth" },
    { CP_INFO_SCREEN_MEM, "Screen memory" },
    { CP_INFO_GPU_MEM,    "GPU memory" },
};

cp_page pg_display = {
    CP_PAGE_ABI, (short)sizeof(cp_page),
    "Display",
    icon, COUNT(icon),
    intro, COUNT(intro),
    settings, COUNT(settings),
    infos, COUNT(infos),
};
