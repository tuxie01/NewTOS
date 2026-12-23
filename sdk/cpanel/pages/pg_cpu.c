/* pg_cpu.c -- Control Panel, page "Processor". */
#include "../core/page.h"

#define COUNT(a) ((short)(sizeof(a) / sizeof((a)[0])))

/* A chip with its pins */
static const cp_shape icon[] = {
    { 6, 0, 1, 28, CP_NONE, CP_INK, CP_INK },
    { 11, 0, 1, 28, CP_NONE, CP_INK, CP_INK },
    { 16, 0, 1, 28, CP_NONE, CP_INK, CP_INK },
    { 21, 0, 1, 28, CP_NONE, CP_INK, CP_INK },
    { 26, 0, 1, 28, CP_NONE, CP_INK, CP_INK },
    { 1, 3, 30, 1, CP_NONE, CP_INK, CP_INK },
    { 1, 8, 30, 1, CP_NONE, CP_INK, CP_INK },
    { 1, 13, 30, 1, CP_NONE, CP_INK, CP_INK },
    { 1, 18, 30, 1, CP_NONE, CP_INK, CP_INK },
    { 1, 23, 30, 1, CP_NONE, CP_INK, CP_INK },
    { 5, 4, 22, 20, CP_INK, CP_RED, CP_PAPER },
    { 11, 9, 10, 10, CP_INK, CP_PAPER, CP_PAPER },
};

static const char *intro[] = {
    "Speed and temperature of the processor.",
};

static const char *clock_choice[] = { "Fixed at maximum", "Firmware-controlled" };
static const char *clock_alert[] = { "Maximum", "Firmware" };
static const long clock_value[] = { 1, 0 };
static const char *clock_help[] = {
    "How fast the processor runs.",
    "Fixed at maximum: the system sets the highest speed",
    "the Pi allows. Firmware-controlled: the speed stays",
    "as the Pi started it (600 MHz on a Pi 4).",
    "Change it: only to run the Pi slowly on purpose.",
    "Default: Fixed at maximum.",
    "Risk: Firmware-controlled makes everything much",
    "slower.",
};

static cp_setting settings[] = {
    { CP_SET_CPUCLK, CP_UNIT_NONE, COUNT(clock_choice),
      "CPU clock", "CPU",
      clock_choice, clock_alert, clock_value, clock_help, COUNT(clock_help) },
};

static cp_info infos[] = {
    { CP_INFO_CLOCK,    "Clock rate" },
    { CP_INFO_MEASURED, "Measured" },
    { CP_INFO_TEMP,     "Temperature" },
};

cp_page pg_cpu = {
    CP_PAGE_ABI, (short)sizeof(cp_page),
    "Processor",
    icon, COUNT(icon),
    intro, COUNT(intro),
    settings, COUNT(settings),
    infos, COUNT(infos),
};
