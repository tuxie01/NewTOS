/* pg_cpu.c -- Control Panel, page "Processor". */
#include "../core/page.h"

#define COUNT(a) ((short)(sizeof(a) / sizeof((a)[0])))

static const char *intro[] = {
    "Speed and temperature of the processor.",
    "Click a setting's name to read what it does.",
};

static const char *clock_choice[] = { "Fixed at maximum", "Firmware-controlled" };
static const char *clock_alert[] = { "Maximum", "Firmware" };
static const long clock_value[] = { 1, 0 };
static const char *clock_help[] = {
    "How fast the processor runs.",
    "Fixed at maximum: the system sets the highest speed the",
    "Pi allows. Firmware-controlled: the speed stays as the Pi",
    "started it (600 MHz on a Pi 4).",
    "Change it: only to run the Pi slowly on purpose.",
    "Default: Fixed at maximum.",
    "Risk: Firmware-controlled makes everything much slower.",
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
    intro, COUNT(intro),
    settings, COUNT(settings),
    infos, COUNT(infos),
};
