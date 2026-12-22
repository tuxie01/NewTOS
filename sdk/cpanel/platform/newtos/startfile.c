/*
 * startfile.c -- the Control Panel's settings in the start file of NewTOS,
 * C:\CMDLINE.TXT (docs/analysis/control-panel-design-2026-12-22.md section
 * 5.3; the token rules are cmdline.h's).
 *
 * Saving:
 *   1. the new text: every token the accessories do not manage stays in its
 *      order; settings no page shows keep the value the file gives them;
 *   2. C:\CMDLINE.BAK = the old file, if there was one;
 *   3. C:\CMDLINE.NEW = the new text;
 *   4. C:\CMDLINE.TXT deleted, C:\CMDLINE.NEW renamed to it (Frename does not
 *      replace an existing file).
 * A failure ends the sequence with an alert; the old text is then still in
 * place or in C:\CMDLINE.BAK. A file that cannot be read completely is never
 * rewritten.
 */
#include <gem.h>
#include <mint/osbind.h>
#include "../../core/page.h"
#include "../../core/text.h"
#include "../plat.h"
#include "cmdline.h"

#define FILE_CAP 4096    /* from this size on the file is not taken */
#define EFILNF_L (-33L)  /* GEMDOS: file not found                  */
#define ERROR_L  (-1L)   /* GEMDOS: general error                   */

static const char path_txt[] = "C:\\CMDLINE.TXT";
static const char path_bak[] = "C:\\CMDLINE.BAK";
static const char path_new[] = "C:\\CMDLINE.NEW";

static char old_text[FILE_CAP];
static short old_len;
static short have_old;      /* old_text is the start file                   */
static short rename_failed; /* ... which step 4 deleted without replacement */
static cl_settings in_file;

/* CP_SET_... -> CL_... */
static const short cl_index[CP_SET_COUNT] = {
    CL_MEMPROT, CL_ASID, CL_SDMODE, CL_BCACHE, CL_BCACHEPCT,
};

short plat_load(long next[], short *status)
{
    long h, n;
    short i;

    h = Fopen(path_txt, 0);
    if (h == EFILNF_L) {
        /* After a failed rename the text is only here and in the backup: keep
         * it, so that saving again brings everything back. */
        if (!rename_failed) {
            have_old = 0;
            old_len = 0;
        }
    } else {
        rename_failed = 0;
        have_old = 0;
        old_len = 0;
        *status = CP_FILE_UNREADABLE;
        if (h < 0)
            return 0;
        n = Fread(h, (long)FILE_CAP, old_text);
        Fclose(h);
        if (n < 0)
            return 0;
        if (n >= FILE_CAP) {
            *status = CP_FILE_TOO_LARGE;
            return 0;
        }
        old_len = (short)n;
        have_old = 1;
    }

    cl_parse(old_text, old_len, &in_file);
    for (i = 0; i < CP_SET_COUNT; i++)
        next[i] = in_file.v[cl_index[i]];
    *status = have_old ? CP_FILE_READ : CP_FILE_MISSING;
    return 1;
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

/* Every line within CP_ALERT_CHARS: the longest step has 23 characters. */
static short failed(const char *step, long err, const char *unchanged)
{
    char text[160];
    short cap = (short)sizeof(text), j;

    j = cp_str(text, cap, 0, "[3][");
    j = cp_str(text, cap, j, step);
    j = cp_str(text, cap, j, " failed|(GEMDOS error -");
    j = cp_num(text, cap, j, (unsigned long)-err);
    j = cp_str(text, cap, j, ").|");
    j = cp_str(text, cap, j, unchanged);
    cp_str(text, cap, j, "][ OK ]");
    form_alert(1, text);
    return 0;
}

short plat_save(const long next[])
{
    static char new_text[FILE_CAP];
    static const char txt_unchanged[] = "C:\\CMDLINE.TXT is unchanged.";
    cl_settings s = in_file;
    int len;
    short i;
    long r;

    for (i = 0; i < CP_SET_COUNT; i++)
        s.v[cl_index[i]] = next[i];
    len = cl_merge(have_old ? old_text : 0, old_len, &s, new_text, FILE_CAP - 1);
    if (len < 0) {
        form_alert(1, "[3][The new C:\\CMDLINE.TXT|would be 4 KB or larger.|"
                      "Nothing was saved.][ OK ]");
        return 0;
    }

    if (have_old) {
        r = write_file(path_bak, old_text, old_len);
        if (r < 0)
            return failed("Writing C:\\CMDLINE.BAK", r, txt_unchanged);
    }
    r = write_file(path_new, new_text, (short)len);
    if (r < 0) {
        Fdelete(path_new);
        return failed("Writing C:\\CMDLINE.NEW", r, txt_unchanged);
    }
    if (have_old) {
        r = Fdelete(path_txt);
        if (r < 0 && r != EFILNF_L) {
            Fdelete(path_new);
            return failed("Deleting C:\\CMDLINE.TXT", r, txt_unchanged);
        }
    }
    r = Frename(0, path_new, path_txt);
    if (r < 0) {
        rename_failed = have_old;
        return failed("Renaming C:\\CMDLINE.NEW", r,
                      have_old ? "The old text is in|C:\\CMDLINE.BAK."
                               : "Nothing else was changed.");
    }
    rename_failed = 0;
    return 1;
}
