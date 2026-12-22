/*
 * startfile.c -- the Control Panel's settings in the two files NewTOS starts
 * with:
 *   C:\CMDLINE.TXT  the boot arguments (docs/analysis/
 *                   control-panel-design-2026-12-22.md section 5.3; the token
 *                   rules are cmdline.h's);
 *   C:\CONFIG.TXT   the firmware's configuration, of which only the
 *                   resolution is ours (TASK/CPANEL02.md, ADR-017 revision 4;
 *                   the editing rules are configtxt.h's).
 *
 * Saving: both new texts are made first, so a refusal writes nothing. Then
 * CMDLINE.TXT and after it CONFIG.TXT, each only if one of its settings
 * changed:
 *   1. <name>.BAK = the old file, if there was one;
 *   2. <name>.NEW = the new text;
 *   3. <name>.TXT deleted, <name>.NEW renamed to it (Frename does not
 *      replace an existing file).
 * CONFIG.TXT differs in two steps, because a wrong size can leave the screen
 * black and what a Pi does without the file is not documented:
 *   1. CONFIG.BAK is the way back, so it keeps the last size that ran: a file
 *      whose size is not the running one does not replace it;
 *   3. the old file is renamed to CONFIG.OLD, renamed back if the new one
 *      cannot take its place, and deleted at the end.
 * A failure ends the sequence with an alert; the old text is then still in
 * place, or in the file the alert names. A file that cannot be read completely
 * is never rewritten.
 */
#include <gem.h>
#include <mint/osbind.h>
#include "../../core/page.h"
#include "../../core/text.h"
#include "../plat.h"
#include "cmdline.h"
#include "configtxt.h"
#include "startfile.h"

#define FILE_CAP 4096    /* from this size on the file is not taken */
#define EFILNF_L (-33L)  /* GEMDOS: file not found                  */
#define ERROR_L  (-1L)   /* GEMDOS: general error                   */

typedef struct {
    const char *txt, *bak, *new_name;
    const char *aside;   /* step 3: the old file's name meanwhile, 0 = delete */
    short have;          /* text[] is the file                               */
    short len;
    short rename_failed; /* ... which step 3 deleted without replacement     */
    char text[FILE_CAP];
} start_file;

static start_file cmdline = {
    "C:\\CMDLINE.TXT", "C:\\CMDLINE.BAK", "C:\\CMDLINE.NEW", 0, 0, 0, 0, { 0 }
};

static start_file config = {
    "C:\\CONFIG.TXT", "C:\\CONFIG.BAK", "C:\\CONFIG.NEW", "C:\\CONFIG.OLD",
    0, 0, 0, { 0 }
};

static cl_settings in_cmdline;
static cf_scan in_config;
static short config_status = CP_FILE_MISSING;
static short config_shown; /* the resolution is a setting */

/* CP_SET_... -> CL_..., the settings before CP_SET_RESOLUTION */
static const short cl_index[CP_SET_RESOLUTION] = {
    CL_MEMPROT, CL_ASID, CL_SDMODE, CL_BCACHE, CL_BCACHEPCT,
    CL_CPUCLK, CL_VDIPLANES, CL_INPUT, CL_SERIAL,
};

static short read_file(start_file *f)
{
    long h, n, size;

    h = Fopen(f->txt, 0);
    if (h == EFILNF_L) {
        /* After a failed rename the text is only here and in the backup: keep
         * it, so that saving again brings everything back. */
        if (!f->rename_failed) {
            f->have = 0;
            f->len = 0;
        }
        return f->have ? CP_FILE_READ : CP_FILE_MISSING;
    }
    f->rename_failed = 0;
    f->have = 0;
    f->len = 0;
    if (h < 0)
        return CP_FILE_UNREADABLE;
    n = Fread(h, (long)FILE_CAP, f->text);
    size = Fseek(0L, h, 2); /* the end: the size in the directory */
    Fclose(h);
    if (n < 0)
        return CP_FILE_UNREADABLE;
    if (n >= FILE_CAP)
        return CP_FILE_TOO_LARGE;
    /* On a damaged file system Fread can end early without an error; saving
     * would then write the rest of the file away. */
    if (n != size)
        return CP_FILE_UNREADABLE;
    f->len = (short)n;
    f->have = 1;
    return CP_FILE_READ;
}

static short exists(const char *name)
{
    long h = Fopen(name, 0);

    if (h < 0)
        return 0;
    Fclose(h);
    return 1;
}

short resolution_in_file(void)
{
    return config_shown;
}

short plat_load(long next[], short *status)
{
    short i;

    /* CONFIG.TXT is the firmware's only beside the firmware and the kernel
     * (docs/analysis/cpanel02-resolution-design-2026-12-22.md section 6.1). */
    config_status = read_file(&config);
    config_shown = config_status != CP_FILE_MISSING
                   && exists("C:\\START4.ELF") && exists("C:\\KERNEL8.IMG");
    if (config_status == CP_FILE_READ)
        cf_parse(config.text, config.len, &in_config);
    else
        in_config.resolution = CP_SCREEN_UNKNOWN;
    if (!config_shown)
        in_config.resolution = CP_SCREEN_NOT_SET;

    *status = read_file(&cmdline);
    if (*status == CP_FILE_UNREADABLE || *status == CP_FILE_TOO_LARGE)
        return 0;
    cl_parse(cmdline.text, cmdline.len, &in_cmdline);
    for (i = 0; i < CP_SET_RESOLUTION; i++)
        next[i] = in_cmdline.v[cl_index[i]];
    next[CP_SET_RESOLUTION] = in_config.resolution;
    return 1;
}

const char *plat_refusal(short id)
{
    static char text[120];
    short cap = (short)sizeof(text), j;

    if (id != CP_SET_RESOLUTION)
        return 0;
    if (!config_shown || config_status == CP_FILE_UNREADABLE)
        return "[3][C:\\CONFIG.TXT cannot be|read. Nothing was changed.][ OK ]";
    if (config_status == CP_FILE_TOO_LARGE)
        return "[3][C:\\CONFIG.TXT is 4 KB or|larger. Nothing was changed.][ OK ]";
    if (!in_config.refused)
        return 0;
    j = cp_str(text, cap, 0, "[3][CONFIG.TXT has a line the|panel does not change:|");
    j = cp_str(text, cap, j, in_config.key);
    cp_str(text, cap, j, "|Nothing was changed.][ OK ]");
    return text;
}

/* Create `name` with `len` bytes. 0 or a GEMDOS error. */
static long write_file(const char *name, const char *text, short len)
{
    long h, written, closed;

    h = Fcreate(name, 0);
    if (h < 0)
        return h;
    written = Fwrite(h, (long)len, text);
    closed = Fclose(h);
    if (written < 0)
        return written;
    if (written != len)
        return ERROR_L; /* the disk is full */
    return closed < 0 ? closed : 0;
}

/* Every line within CP_ALERT_CHARS: the longest step has 23 characters. The
 * last line says where the old text is: in `f`, or behind `hint`. */
static short failed(const char *step, const char *name, long err,
                    const start_file *f, const char *hint)
{
    char text[160];
    short cap = (short)sizeof(text), j;

    j = cp_str(text, cap, 0, "[3][");
    j = cp_str(text, cap, j, step);
    j = cp_str(text, cap, j, name);
    j = cp_str(text, cap, j, " failed|(GEMDOS error -");
    j = cp_num(text, cap, j, (unsigned long)-err);
    j = cp_str(text, cap, j, ").|");
    if (hint) {
        j = cp_str(text, cap, j, hint);
    } else {
        j = cp_str(text, cap, j, f->txt);
        j = cp_str(text, cap, j, " is unchanged.");
    }
    cp_str(text, cap, j, "][ OK ]");
    form_alert(1, text);
    return 0;
}

/* 1 = the file must not replace the CONFIG.BAK there is: both sizes are known,
 * and the file's is not the one that runs. */
static short keep_backup(void)
{
    long running, h;

    if (in_config.resolution < 0
        || plat_running(CP_SET_RESOLUTION, &running) != CP_RUN_VALUE
        || running == in_config.resolution)
        return 0;
    h = Fopen(config.bak, 0);
    if (h >= 0)
        Fclose(h);
    return h != EFILNF_L;
}

static short replace_file(start_file *f, const char *text, short len, short backup)
{
    char hint[40];
    long r;

    if (f->have && backup) {
        r = write_file(f->bak, f->text, f->len);
        if (r < 0)
            return failed("Writing ", f->bak, r, f, 0);
    }
    r = write_file(f->new_name, text, len);
    if (r < 0) {
        Fdelete(f->new_name);
        return failed("Writing ", f->new_name, r, f, 0);
    }
    if (f->have && f->aside) {
        /* After a failed rename there is no file, and the old one may still
         * stand under the other name. */
        if (!f->rename_failed)
            Fdelete(f->aside);
        r = Frename(0, f->txt, f->aside);
        if (r < 0 && r != EFILNF_L) {
            Fdelete(f->new_name);
            return failed("Renaming ", f->txt, r, f, 0);
        }
    } else if (f->have) {
        r = Fdelete(f->txt);
        if (r < 0 && r != EFILNF_L) {
            Fdelete(f->new_name);
            return failed("Deleting ", f->txt, r, f, 0);
        }
    }
    r = Frename(0, f->new_name, f->txt);
    if (r < 0) {
        if (f->have && f->aside && Frename(0, f->aside, f->txt) >= 0) {
            f->rename_failed = 0;
            Fdelete(f->new_name);
            return failed("Renaming ", f->new_name, r, f, 0);
        }
        f->rename_failed = f->have;
        cp_str(hint, (short)sizeof(hint),
               cp_str(hint, (short)sizeof(hint),
                      cp_str(hint, (short)sizeof(hint), 0, "The old text is in|"),
                      f->aside ? f->aside : f->bak), ".");
        return failed("Renaming ", f->new_name, r, f,
                      f->have ? hint : "Nothing else was changed.");
    }
    f->rename_failed = 0;
    if (f->aside)
        Fdelete(f->aside); /* if it stays, the next save removes it */
    return 1;
}

static short too_large(const start_file *f)
{
    char text[100];
    short cap = (short)sizeof(text), j;

    j = cp_str(text, cap, 0, "[3][The new ");
    j = cp_str(text, cap, j, f->txt);
    cp_str(text, cap, j, "|would be 4 KB or larger.|Nothing was saved.][ OK ]");
    form_alert(1, text);
    return 0;
}

short plat_save(const long next[])
{
    static char new_cmdline[FILE_CAP], new_config[FILE_CAP];
    cl_settings s = in_cmdline;
    int cmdline_len = 0, config_len = 0;
    short save_cmdline = cmdline.rename_failed, new_size, kept, i;
    const char *refusal, *config_text = config.text;

    for (i = 0; i < CP_SET_RESOLUTION; i++) {
        if (s.v[cl_index[i]] != next[i])
            save_cmdline = 1;
        s.v[cl_index[i]] = next[i];
    }
    new_size = next[CP_SET_RESOLUTION] != in_config.resolution;

    if (save_cmdline) {
        cmdline_len = cl_merge(cmdline.have ? cmdline.text : 0, cmdline.len, &s,
                               new_cmdline, FILE_CAP - 1);
        if (cmdline_len < 0)
            return too_large(&cmdline);
    }
    if (new_size) {
        refusal = plat_refusal(CP_SET_RESOLUTION);
        if (refusal) {
            form_alert(1, refusal);
            return 0;
        }
        config_len = cf_merge(config.text, config.len, &in_config,
                              next[CP_SET_RESOLUTION], new_config, FILE_CAP - 1);
        if (config_len < 0)
            return too_large(&config);
        config_text = new_config;
    } else {
        config_len = config.len;
    }

    if (save_cmdline && !replace_file(&cmdline, new_cmdline, (short)cmdline_len, 1))
        return 0;
    /* Without a new size only a file that a failed rename left missing. */
    if (!new_size && !config.rename_failed)
        return CP_SAVED;
    kept = keep_backup();
    if (!replace_file(&config, config_text, (short)config_len, !kept))
        return 0;
    return kept ? CP_SAVED_KEPT : CP_SAVED;
}
