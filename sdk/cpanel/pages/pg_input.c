/* pg_input.c -- Control Panel, page "Input & console". */
#include "../core/page.h"

#define COUNT(a) ((short)(sizeof(a) / sizeof((a)[0])))

static const char *intro[] = {
    "Mouse, keyboard and the serial line.",
    "Click a setting's name to read what it does.",
};

static const char *on_off[] = { "On", "Off" };
static const long on_off_value[] = { 1, 0 };

static const char *mouse_help[] = {
    "On: the pointer keeps moving while a program computes.",
    "Off: it moves only when the program asks the system for",
    "input. Clicks and keys behave the same either way.",
    "Change it: Off if a program has trouble with the pointer.",
    "Default: On.",
    "Risk: Off, the pointer stands still while a program works.",
};

static const char *serial_help[] = {
    "Also sends system messages and programs' text output to",
    "the serial pins of the Pi (GPIO 14 and 15, 115200 baud).",
    "Crash reports go there even when this is Off.",
    "Change it: On to look for a fault with a serial cable.",
    "Default: Off.",
    "Risk: On slows programs that print a lot of text.",
};

static cp_setting settings[] = {
    { CP_SET_BUSYMOUSE, CP_UNIT_NONE, COUNT(on_off),
      "Mouse while busy", "Busy mouse",
      on_off, 0, on_off_value, mouse_help, COUNT(mouse_help) },
    { CP_SET_SERIAL, CP_UNIT_NONE, COUNT(on_off),
      "Serial console", "Serial",
      on_off, 0, on_off_value, serial_help, COUNT(serial_help) },
};

static cp_info infos[] = {
    { CP_INFO_KEYBOARD, "Keyboard" },
};

cp_page pg_input = {
    CP_PAGE_ABI, (short)sizeof(cp_page),
    "Input & console",
    intro, COUNT(intro),
    settings, COUNT(settings),
    infos, COUNT(infos),
};
