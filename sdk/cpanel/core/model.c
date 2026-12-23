/* model.c -- the settings of the Control Panel, see model.h. */
#include "model.h"
#include "text.h"
#include "../platform/plat.h"

#define ALERT_LINES 4 /* an alert has five lines, the first is the heading */

static long file_value[CP_SET_COUNT]; /* what the start file says      */
static long next_value[CP_SET_COUNT]; /* the same with the choices     */
static short loaded;                  /* the two above are valid       */
static short file_status = CP_FILE_UNREADABLE;

static enum {
    NOTE_NONE,
    NOTE_SAVED,
    NOTE_BACKUP,        /* the start file was replaced       */
    NOTE_BACKUP_SCREEN, /* the file with the resolution was  */
    NOTE_BACKUP_BOTH,
    NOTE_BACKUP_KEPT    /* ... and its backup stayed         */
} note;

void cp_reload(void)
{
    long now[CP_SET_COUNT];
    short i;

    note = NOTE_NONE;
    if (!plat_load(now, &file_status))
        return;
    for (i = 0; i < CP_SET_COUNT; i++) {
        if (!loaded || next_value[i] == file_value[i])
            next_value[i] = now[i];
        file_value[i] = now[i];
    }
    loaded = 1;
}

short cp_file_ok(void)
{
    return file_status == CP_FILE_READ || file_status == CP_FILE_MISSING;
}

long cp_next(short id)
{
    return next_value[id];
}

void cp_choose(short id, long value)
{
    next_value[id] = value;
    note = NOTE_NONE;
}

short cp_changes(void)
{
    short i, n = 0;

    if (!cp_file_ok())
        return 0;
    for (i = 0; i < CP_SET_COUNT; i++)
        n = (short)(n + (next_value[i] != file_value[i]));
    return n;
}

void cp_discard(void)
{
    short i;

    for (i = 0; i < CP_SET_COUNT; i++)
        next_value[i] = file_value[i];
    note = NOTE_NONE;
}

void cp_undo(void)
{
    cp_reload();
    cp_discard();
}

short cp_save(void)
{
    short had_file = file_status == CP_FILE_READ;
    short screen = next_value[CP_SET_RESOLUTION] != file_value[CP_SET_RESOLUTION];
    short others = cp_changes() > screen;
    short ok = plat_save(next_value);

    /* What the panel shows from here on is what the file says. */
    cp_reload();
    if (ok)
        note = screen && ok == CP_SAVED_KEPT ? NOTE_BACKUP_KEPT
               : had_file && others ? screen ? NOTE_BACKUP_BOTH : NOTE_BACKUP
                                  : screen ? NOTE_BACKUP_SCREEN : NOTE_SAVED;
    return ok;
}

const char *cp_status(void)
{
    if (cp_changes() > 0)
        return "Not saved yet.";
    return cp_file_ok() && note != NOTE_NONE ? "Saved." : "";
}

const char *cp_status_detail(short with_settings)
{
    if (file_status == CP_FILE_UNREADABLE)
        return "C:\\CMDLINE.TXT cannot be read: saving is off.";
    if (file_status == CP_FILE_TOO_LARGE)
        return "C:\\CMDLINE.TXT is 4 KB or larger: saving is off.";
    if (cp_changes() > 0)
        return "Takes effect at the next cold start.";
    switch (note) {
    case NOTE_BACKUP:
        return "The old file is C:\\CMDLINE.BAK.";
    case NOTE_BACKUP_SCREEN:
        return "The old file is C:\\CONFIG.BAK.";
    case NOTE_BACKUP_KEPT:
        return "C:\\CONFIG.BAK keeps the last size that ran.";
    case NOTE_BACKUP_BOTH:
        return "Old files: C:\\CMDLINE.BAK and C:\\CONFIG.BAK.";
    case NOTE_SAVED:
        return "";
    case NOTE_NONE:
        break;
    }
    if (file_status == CP_FILE_MISSING)
        return "No C:\\CMDLINE.TXT yet: the defaults apply.";
    return with_settings ? "Takes effect at the next cold start." : "";
}

static short screen_text(char *dst, short cap, short j, long value)
{
    if (value == CP_SCREEN_AUTO)
        return cp_str(dst, cap, j, "automatic");
    if (value == CP_SCREEN_NOT_SET)
        return cp_str(dst, cap, j, "not set");
    if (value == CP_SCREEN_UNKNOWN)
        return cp_str(dst, cap, j, "unknown");
    if (value < 0) { /* CP_SCREEN_MODE */
        j = cp_str(dst, cap, j, -value < 2000 ? "CEA " : "DMT ");
        return cp_num(dst, cap, j, (unsigned long)(-value % 1000));
    }
    j = cp_num(dst, cap, j, (unsigned long)(value / 65536L));
    j = cp_str(dst, cap, j, " x ");
    return cp_num(dst, cap, j, (unsigned long)(value % 65536L));
}

short cp_value_text(char *dst, short cap, short j, const cp_setting *s, long value)
{
    short i;

    if (s->unit == CP_UNIT_SCREEN)
        return screen_text(dst, cap, j, value);
    for (i = 0; i < s->nchoices; i++)
        if (s->value[i] == value)
            return cp_str(dst, cap, j, s->choice[i]);
    if (s->unit == CP_UNIT_KIB)
        return cp_kib(dst, cap, j, (unsigned long)value);
    j = cp_num(dst, cap, j, (unsigned long)value);
    return s->unit == CP_UNIT_PERCENT ? cp_str(dst, cap, j, " %") : j;
}

void cp_save_alert(char *dst, short cap, cp_page *const pages[], short npages)
{
    short n = cp_changes(), shown = 0, i, k, c, j;

    j = cp_str(dst, cap, 0, "[2][For the next start:");
    for (i = 0; i < npages; i++) {
        for (k = 0; k < pages[i]->nsettings; k++) {
            const cp_setting *s = &pages[i]->settings[k];
            long v = next_value[s->id];

            if (v == file_value[s->id])
                continue;
            if (n > ALERT_LINES && shown >= ALERT_LINES - 1) {
                shown++;
                continue;
            }
            j = cp_str(dst, cap, j, "|");
            j = cp_str(dst, cap, j, s->alert_label);
            j = cp_str(dst, cap, j, ": ");
            for (c = 0; c < s->nchoices && s->value[c] != v; c++)
                ;
            if (s->alert_choice && c < s->nchoices)
                j = cp_str(dst, cap, j, s->alert_choice[c]);
            else
                j = cp_value_text(dst, cap, j, s, v);
            shown++;
        }
    }
    if (n > ALERT_LINES) {
        j = cp_str(dst, cap, j, "|... and ");
        j = cp_num(dst, cap, j, (unsigned long)(n - (ALERT_LINES - 1)));
        j = cp_str(dst, cap, j, " more");
    }
    cp_str(dst, cap, j, "][Save|Cancel]");
}
