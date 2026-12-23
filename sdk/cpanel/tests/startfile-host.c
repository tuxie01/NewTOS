/*
 * startfile-host.c -- host test of how the Control Panel reads and saves
 * CMDLINE.TXT and CONFIG.TXT (platform/newtos/startfile.c, included below) against a small GEMDOS in
 * memory in place of mint/osbind.h. Run by sdk/run-host-tests.sh.
 */
#include <gem.h>

#define _MINT_OSBIND_H 1 /* keeps the trap macros out */

static long Fopen(const char *name, int mode);
static long Fcreate(const char *name, int attr);
static long Fclose(long h);
static long Fread(long h, long n, void *buf);
static long Fseek(long where, long h, int how);
static long Fwrite(long h, long n, const void *buf);
static long Fdelete(const char *name);
static long Frename(int zero, const char *old, const char *new_name);

#include "../platform/newtos/startfile.c"
#include "../core/model.h"

/* The size the machine runs with; 0 = the system does not say. */
static long running_size;

short plat_running(short id, long *value)
{
    if (id != CP_SET_RESOLUTION || !running_size)
        return CP_RUN_UNKNOWN;
    *value = running_size;
    return CP_RUN_VALUE;
}

extern int printf(const char *fmt, ...);

static int checks, bad;

#define CHECK(c) do { checks++; if (!(c)) { bad++; \
    printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static int length(const char *s)
{
    int n = 0;
    while (s[n])
        n++;
    return n;
}

static int same(const char *a, const char *b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}

/* ---- the GEMDOS: nine files, a handle is the file's number + 6 ---------- */

enum { TXT, BAK, NEW, CFG, CFG_BAK, CFG_NEW, START4, KERNEL8, CFG_OLD, NFILES };
static struct { short exists; long len; char data[6000]; } file[NFILES];
static const char *const file_name[NFILES] = {
    "C:\\CMDLINE.TXT", "C:\\CMDLINE.BAK", "C:\\CMDLINE.NEW",
    "C:\\CONFIG.TXT", "C:\\CONFIG.BAK", "C:\\CONFIG.NEW",
    "C:\\START4.ELF", "C:\\KERNEL8.IMG", "C:\\CONFIG.OLD"
};

/* Every call that changes a file, in order: the first letter of the call and
 * the file's number. */
static char journal[64];
static int njournal;

static void note(char call, int f)
{
    if (njournal < (int)sizeof(journal) - 2) {
        journal[njournal++] = call;
        journal[njournal++] = (char)('0' + f);
        journal[njournal] = '\0';
    }
}

/* The step that fails, its file and its error code; WRITE_SHORT stores half,
 * READ_SHORT and READ_NONE deliver half and nothing without an error. */
enum { NOTHING, OPEN, READ, READ_SHORT, READ_NONE, SEEK, CREATE, WRITE, WRITE_SHORT, CLOSE, DELETE, RENAME };
static short fail_step, fail_file, fail_file2 = -1;
static long fail_code;
static short open_files;

static int index_of(const char *name)
{
    int f;
    for (f = 0; f < NFILES; f++)
        if (same(name, file_name[f]))
            return f;
    CHECK(!"a file the panel has no business with");
    return NEW;
}

static int fails(int step, int f)
{
    return fail_step == step && (fail_file == f || fail_file2 == f);
}

static long Fopen(const char *name, int mode)
{
    int f = index_of(name);
    CHECK(mode == 0);
    if (fails(OPEN, f))
        return fail_code;
    if (!file[f].exists)
        return -33;
    open_files++;
    return f + 6;
}

static long Fcreate(const char *name, int attr)
{
    int f = index_of(name);
    CHECK(attr == 0);
    note('C', f);
    if (fails(CREATE, f))
        return fail_code;
    file[f].exists = 1;
    file[f].len = 0;
    open_files++;
    return f + 6;
}

static long Fclose(long h)
{
    open_files--;
    return fails(CLOSE, (int)h - 6) ? fail_code : 0;
}

static long Fread(long h, long n, void *buf)
{
    int f = (int)h - 6;
    long i;
    if (fails(READ, f))
        return fail_code;
    if (fails(READ_NONE, f))
        return 0;
    if (fails(READ_SHORT, f))
        n = file[f].len / 2;
    for (i = 0; i < n && i < file[f].len; i++)
        ((char *)buf)[i] = file[f].data[i];
    return i;
}

static long Fseek(long where, long h, int how)
{
    int f = (int)h - 6;
    CHECK(where == 0 && how == 2);
    return fails(SEEK, f) ? fail_code : file[f].len;
}

static long Fwrite(long h, long n, const void *buf)
{
    int f = (int)h - 6;
    long i;
    if (fails(WRITE, f))
        return fail_code;
    if (fails(WRITE_SHORT, f))
        n /= 2;
    for (i = 0; i < n; i++)
        file[f].data[i] = ((const char *)buf)[i];
    file[f].len = n;
    return n;
}

static long Fdelete(const char *name)
{
    int f = index_of(name);
    note('D', f);
    if (fails(DELETE, f))
        return fail_code;
    if (!file[f].exists)
        return -33;
    file[f].exists = 0;
    return 0;
}

static long Frename(int zero, const char *old, const char *new_name)
{
    int from = index_of(old), to = index_of(new_name);
    CHECK(zero == 0);
    note('R', from);
    if (fails(RENAME, from))
        return fail_code;
    if (!file[from].exists)
        return -33;
    if (file[to].exists)
        return -36;
    file[to] = file[from];
    file[from].exists = 0;
    return 0;
}

/* ---- the alert ------------------------------------------------------------ */

static char alert[200];
static int alerts;

short aes_global[16];

/* What gem.h's form_alert() calls. */
short mt_form_alert(short def, const char *text, short *global)
{
    int n = 0, i, lines = 1;

    CHECK(def == 1 && global == aes_global);
    alerts++;
    cp_str(alert, (short)sizeof(alert), 0, text);
    for (i = 4; text[i] != ']'; i++) {
        n = text[i] == '|' ? 0 : n + 1;
        lines += text[i] == '|';
        CHECK(n <= CP_ALERT_CHARS);
    }
    CHECK(lines <= 5);
    return 1;
}

/* ---- helpers --------------------------------------------------------------- */

static void put(int f, const char *text)
{
    int i, n = length(text);
    for (i = 0; i < n; i++)
        file[f].data[i] = text[i];
    file[f].len = n;
    file[f].exists = 1;
}

static int holds(int f, const char *text)
{
    int i, n = length(text);
    if (!file[f].exists || file[f].len != n)
        return 0;
    for (i = 0; i < n; i++)
        if (file[f].data[i] != text[i])
            return 0;
    return 1;
}

static void only(const char *txt)
{
    int f;
    for (f = 0; f < NFILES; f++)
        file[f].exists = 0;
    if (txt)
        put(TXT, txt);
    fail_step = NOTHING;
    fail_file2 = -1;
    cmdline.rename_failed = config.rename_failed = 0;
    alerts = 0;
    njournal = 0;
    journal[0] = '\0';
}

static long next[CP_SET_COUNT];
static short status;

#define OLD "console=tty1 cpuclk=firmware memprot=off vdiplanes=32 input=aes x=y serial=on\r\n"
#define NEW_TEXT "console=tty1 cpuclk=firmware memprot=strict vdiplanes=32 input=aes x=y serial=on bcache=8192\r\n"

/* One failing step while OLD is being replaced. */
static void failure(int step, int f, long code, const char *want_alert)
{
    only(OLD);
    CHECK(plat_load(next, &status) && status == CP_FILE_READ);
    next[CP_SET_MEMPROT] = 2;
    next[CP_SET_BCACHE] = 8192;
    fail_step = (short)step;
    fail_file = (short)f;
    fail_code = code;
    CHECK(plat_save(next) == 0);
    CHECK(alerts == 1 && same(alert, want_alert));
    CHECK(open_files == 0);
    CHECK(step == RENAME ? !file[TXT].exists && holds(BAK, OLD) : holds(TXT, OLD));
    CHECK(step == RENAME || !file[NEW].exists);

    /* the cause is gone: reading and saving again brings everything */
    fail_step = NOTHING;
    CHECK(plat_load(next, &status) && status == CP_FILE_READ);
    CHECK(next[CP_SET_MEMPROT] == 0);
    next[CP_SET_MEMPROT] = 2;
    next[CP_SET_BCACHE] = 8192;
    CHECK(plat_save(next) && holds(TXT, NEW_TEXT) && holds(BAK, OLD));
    CHECK(!file[NEW].exists && open_files == 0);
}

/* ---- CONFIG.TXT ------------------------------------------------------------ */

#define CONFIG_OLD "# a comment\r\nhdmi_group=2\r\nhdmi_mode=82\r\ngpu_mem=256\r\n"
#define CONFIG_720 "# a comment\r\nhdmi_group=2\r\nhdmi_mode=85\r\ngpu_mem=256\r\n"
#define CONFIG_480 "# a comment\r\nhdmi_group=2\r\nhdmi_mode=4\r\ngpu_mem=256\r\n"
#define S480  CP_SCREEN(640, 480)
#define S1080 CP_SCREEN(1920, 1080)
#define S720  CP_SCREEN(1280, 720)

static void card(const char *cmdline_text, const char *config_text)
{
    only(cmdline_text);
    put(CFG, config_text);
    put(START4, "");
    put(KERNEL8, "");
    running_size = S1080;
}

/* One failing step while the resolution is being saved, alone or behind a
 * setting of CMDLINE.TXT. */
static void config_failure(int step, int f, int f2, long code, const char *want_alert)
{
    int both, missing = step == RENAME && f2 >= 0;

    for (both = 0; both < 2; both++) {
        card(OLD, CONFIG_OLD);
        CHECK(plat_load(next, &status) && status == CP_FILE_READ);
        next[CP_SET_RESOLUTION] = S720;
        if (both) {
            next[CP_SET_MEMPROT] = 2;
            next[CP_SET_BCACHE] = 8192;
        }
        fail_step = (short)step;
        fail_file = (short)f;
        fail_file2 = (short)f2;
        fail_code = code;
        CHECK(!plat_save(next));
        CHECK(alerts == 1 && same(alert, want_alert) && open_files == 0);
        CHECK(holds(TXT, both ? NEW_TEXT : OLD));
        CHECK(missing ? !file[CFG].exists && holds(CFG_OLD, CONFIG_OLD)
                      : holds(CFG, CONFIG_OLD) && !file[CFG_NEW].exists
                        && !file[CFG_OLD].exists);

        /* the cause is gone: the old value is read, and saving works */
        fail_step = NOTHING;
        CHECK(plat_load(next, &status) && next[CP_SET_RESOLUTION] == S1080);
        CHECK(resolution_in_file());
        if (missing && both) { /* another setting alone brings the file back */
            next[CP_SET_ASID] = 1;
            CHECK(plat_save(next) && holds(CFG, CONFIG_OLD));
            CHECK(plat_load(next, &status));
        }
        next[CP_SET_RESOLUTION] = S720;
        CHECK(plat_save(next) && holds(CFG, CONFIG_720) && holds(CFG_BAK, CONFIG_OLD));
        CHECK(!file[CFG_NEW].exists && !file[CFG_OLD].exists && open_files == 0);
    }
}

/* Read, choose `size` and save. */
static int save_size(long size)
{
    CHECK(plat_load(next, &status));
    next[CP_SET_RESOLUTION] = size;
    return plat_save(next);
}

/* CONFIG.BAK is the last configuration that ran. */
static void test_backup(void)
{
    int f2;

    /* 1080 runs; 720 and then 480 saved without a restart, and once more */
    card(OLD, CONFIG_OLD);
    CHECK(save_size(S720) == CP_SAVED && holds(CFG_BAK, CONFIG_OLD));
    CHECK(save_size(S480) == CP_SAVED_KEPT && holds(CFG, CONFIG_480));
    CHECK(holds(CFG_BAK, CONFIG_OLD));
    CHECK(save_size(S720) == CP_SAVED_KEPT && holds(CFG_BAK, CONFIG_OLD));

    /* restart into 720, then 480: the backup is 720 */
    running_size = S720;
    CHECK(save_size(S480) == CP_SAVED && holds(CFG_BAK, CONFIG_720));
    CHECK(holds(CFG, CONFIG_480) && !file[CFG_OLD].exists && alerts == 0);

    /* no backup: one is always written, whatever runs */
    card(OLD, CONFIG_OLD);
    running_size = S480;
    CHECK(save_size(S720) == CP_SAVED && holds(CFG_BAK, CONFIG_OLD));

    /* sizes that cannot be compared: replaced */
    card(OLD, "hdmi_group=0\n");
    put(CFG_BAK, CONFIG_OLD);
    CHECK(save_size(S720) == CP_SAVED && holds(CFG_BAK, "hdmi_group=0\n"));
    card(OLD, CONFIG_720);
    put(CFG_BAK, CONFIG_OLD);
    running_size = 0;
    CHECK(save_size(S480) == CP_SAVED && holds(CFG_BAK, CONFIG_720));

    /* a backup that is there but cannot be opened stays */
    card(OLD, CONFIG_720);
    put(CFG_BAK, CONFIG_OLD);
    fail_step = OPEN;
    fail_file = CFG_BAK;
    fail_code = -36;
    CHECK(save_size(S480) == CP_SAVED_KEPT && holds(CFG_BAK, CONFIG_OLD));

    /* a leftover of an interrupted save is no obstacle */
    card(OLD, CONFIG_OLD);
    put(CFG_OLD, "leftover");
    CHECK(save_size(S720) == CP_SAVED && !file[CFG_OLD].exists);

    /* the last rename fails while the backup is an older file: the present
     * file comes back, or stands under the name in the alert */
    for (f2 = -1; f2 <= CFG_OLD; f2 += CFG_OLD + 1) {
        card(OLD, CONFIG_720);
        put(CFG_BAK, CONFIG_OLD);
        fail_step = RENAME;
        fail_file = CFG_NEW;
        fail_file2 = (short)f2;
        fail_code = -36;
        CHECK(!save_size(S480) && alerts == 1 && holds(CFG_BAK, CONFIG_OLD));
        CHECK(f2 < 0 ? holds(CFG, CONFIG_720) && !file[CFG_OLD].exists
                     : !file[CFG].exists && holds(CFG_OLD, CONFIG_720));
        /* a second failure loses nothing either */
        CHECK(!save_size(S480) && holds(CFG_BAK, CONFIG_OLD));
        CHECK(holds(f2 < 0 ? CFG : CFG_OLD, CONFIG_720));
        fail_step = NOTHING;
        CHECK(save_size(S480) == CP_SAVED_KEPT && holds(CFG, CONFIG_480));
        CHECK(holds(CFG_BAK, CONFIG_OLD) && !file[CFG_OLD].exists);
        CHECK(!file[CFG_NEW].exists && open_files == 0);
    }
}

/* The resolution cannot be changed: the reason, and saving writes nothing. */
static void config_refused(const char *want)
{
    int i;

    alerts = 0;
    CHECK(plat_load(next, &status) && resolution_in_file());
    CHECK(next[CP_SET_RESOLUTION] == CP_SCREEN_UNKNOWN);
    CHECK(plat_refusal(CP_SET_RESOLUTION) != 0
          && same(plat_refusal(CP_SET_RESOLUTION), want));
    next[CP_SET_RESOLUTION] = S720;
    next[CP_SET_MEMPROT] = 2;
    njournal = 0;
    CHECK(!plat_save(next) && alerts == 1 && same(alert, want));
    CHECK(njournal == 0 && holds(TXT, OLD));

    /* the other settings can still be saved */
    CHECK(plat_load(next, &status));
    next[CP_SET_MEMPROT] = 2;
    next[CP_SET_BCACHE] = 8192;
    njournal = 0;
    CHECK(plat_save(next) && holds(TXT, NEW_TEXT));
    for (i = 1; i < njournal; i += 2)
        CHECK(journal[i] - '0' <= NEW);
}

/* Less than the file's size is read, without an error: at opening, and at Save
 * after a good opening. The core (core/model.c) runs as in the panel. */
static void test_short_read(void)
{
    static const char unreadable[] = "[3][C:\\CONFIG.TXT cannot be|read. Nothing was changed.][ OK ]";
    static const short step[] = { READ_SHORT, READ_NONE, SEEK };
    int k, late, i;

    for (k = 0; k < 3; k++) {
        for (late = 0; late < 2; late++) {
            /* CONFIG.TXT */
            card(OLD, CONFIG_OLD);
            put(CFG_BAK, "an older backup");
            put(BAK, "an older backup");
            fail_file = CFG;
            fail_code = -65;
            if (!late)
                fail_step = step[k];
            cp_undo();
            CHECK(cp_file_ok() && resolution_in_file());
            if (!late)
                CHECK(plat_refusal(CP_SET_RESOLUTION)
                      && same(plat_refusal(CP_SET_RESOLUTION), unreadable));
            else
                CHECK(!plat_refusal(CP_SET_RESOLUTION));
            cp_choose(CP_SET_RESOLUTION, S720);
            cp_choose(CP_SET_MEMPROT, 2);
            fail_step = step[k];
            cp_reload(); /* what Save does first */
            CHECK(cp_changes() == 2 && !cp_save());
            CHECK(alerts == 1 && same(alert, unreadable));
            CHECK(njournal == 0 && open_files == 0);
            CHECK(holds(CFG, CONFIG_OLD) && holds(CFG_BAK, "an older backup"));
            CHECK(holds(TXT, OLD) && holds(BAK, "an older backup"));

            /* CMDLINE.TXT: nothing can be saved, the status line says why */
            card(OLD, CONFIG_OLD);
            put(CFG_BAK, "an older backup");
            put(BAK, "an older backup");
            fail_file = TXT;
            if (!late)
                fail_step = step[k];
            cp_undo();
            CHECK(cp_file_ok() == late);
            cp_choose(CP_SET_RESOLUTION, S720);
            cp_choose(CP_SET_MEMPROT, 2);
            fail_step = step[k];
            cp_reload();
            CHECK(!cp_file_ok() && cp_changes() == 0);
            CHECK(same(cp_status_detail(1), "C:\\CMDLINE.TXT cannot be read: saving is off."));
            CHECK(njournal == 0 && open_files == 0);
            CHECK(holds(CFG, CONFIG_OLD) && holds(CFG_BAK, "an older backup"));
            CHECK(holds(TXT, OLD) && holds(BAK, "an older backup"));
            fail_step = NOTHING;
            cp_undo();
        }
    }

    /* files that really have no bytes are no error */
    card("", "");
    cp_undo();
    CHECK(cp_file_ok() && !plat_refusal(CP_SET_RESOLUTION));
    cp_choose(CP_SET_RESOLUTION, S720);
    cp_choose(CP_SET_ASID, 1);
    CHECK(cp_save() && alerts == 0 && holds(TXT, "asid=on\n"));
    CHECK(holds(CFG, "[all]\nhdmi_group=2\nhdmi_mode=85\n"));
    CHECK(holds(BAK, "") && holds(CFG_BAK, ""));
    for (i = 0; i < NFILES; i++)
        CHECK(i != NEW && i != CFG_NEW && i != CFG_OLD ? 1 : !file[i].exists);
}

static void test_config(void)
{
    int i;

    /* no setting without all three files of the firmware's partition */
    for (i = CFG; i < NFILES; i++) {
        if (i == CFG_BAK || i == CFG_NEW || i == CFG_OLD)
            continue;
        card(OLD, CONFIG_OLD);
        file[i].exists = 0;
        CHECK(plat_load(next, &status) && !resolution_in_file());
        CHECK(next[CP_SET_RESOLUTION] == CP_SCREEN_NOT_SET);
        next[CP_SET_RESOLUTION] = S720;
        CHECK(!plat_save(next) && alerts == 1 && njournal == 0);
    }

    /* only the resolution: CMDLINE.TXT is not touched, not even opened to write */
    card(OLD, CONFIG_OLD);
    CHECK(plat_load(next, &status) && resolution_in_file());
    CHECK(next[CP_SET_RESOLUTION] == S1080 && !plat_refusal(CP_SET_RESOLUTION));
    CHECK(!plat_refusal(CP_SET_BCACHE));
    next[CP_SET_RESOLUTION] = S720;
    CHECK(plat_save(next) && holds(CFG, CONFIG_720) && holds(CFG_BAK, CONFIG_OLD));
    CHECK(holds(TXT, OLD) && !file[BAK].exists && alerts == 0);
    CHECK(same(journal, "C4C5D8R3R5D8")); /* backup, new, aside, in place */

    /* and without a CMDLINE.TXT none is made */
    card(0, CONFIG_OLD);
    CHECK(plat_load(next, &status) && status == CP_FILE_MISSING);
    next[CP_SET_RESOLUTION] = S720;
    CHECK(plat_save(next) && holds(CFG, CONFIG_720) && !file[TXT].exists);

    /* no new resolution: CONFIG.TXT is not touched */
    card(OLD, CONFIG_OLD);
    CHECK(plat_load(next, &status));
    next[CP_SET_MEMPROT] = 2;
    next[CP_SET_BCACHE] = 8192;
    CHECK(plat_save(next) && holds(TXT, NEW_TEXT) && holds(CFG, CONFIG_OLD));
    CHECK(!file[CFG_BAK].exists && same(journal, "C1C2D0R2"));

    /* both: CMDLINE.TXT first */
    card(OLD, CONFIG_OLD);
    CHECK(plat_load(next, &status));
    next[CP_SET_MEMPROT] = 2;
    next[CP_SET_BCACHE] = 8192;
    next[CP_SET_RESOLUTION] = S720;
    CHECK(plat_save(next) && holds(TXT, NEW_TEXT) && holds(CFG, CONFIG_720));
    CHECK(holds(BAK, OLD) && holds(CFG_BAK, CONFIG_OLD));
    CHECK(same(journal, "C1C2D0R2C4C5D8R3R5D8") && alerts == 0 && open_files == 0);

    /* CMDLINE.TXT fails: CONFIG.TXT is not begun */
    card(OLD, CONFIG_OLD);
    CHECK(plat_load(next, &status));
    next[CP_SET_MEMPROT] = 2;
    next[CP_SET_RESOLUTION] = S720;
    fail_step = CREATE;
    fail_file = NEW;
    fail_code = -36;
    CHECK(!plat_save(next) && alerts == 1);
    CHECK(holds(TXT, OLD) && holds(CFG, CONFIG_OLD) && !file[CFG_BAK].exists);

    /* refused, unreadable, too large */
#define REFUSED(key) "[3][CONFIG.TXT has a line the|panel does not change:|" key \
                     "|Nothing was changed.][ OK ]"
    card(OLD, CONFIG_OLD "hdmi_mode:0=4\r\n");
    config_refused(REFUSED("hdmi_mode:0"));
    card(OLD, CONFIG_OLD "max_framebuffer_width_and_a_long_name=1\r\n");
    config_refused(REFUSED("max_framebuffer_width_and_a_lo"));
    card(OLD, CONFIG_OLD "\032");
    config_refused(REFUSED("a control character"));
    card(OLD, CONFIG_OLD);
    fail_step = READ;
    fail_file = CFG;
    fail_code = -11;
    config_refused("[3][C:\\CONFIG.TXT cannot be|read. Nothing was changed.][ OK ]");
    fail_step = OPEN;
    put(TXT, OLD);
    config_refused("[3][C:\\CONFIG.TXT cannot be|read. Nothing was changed.][ OK ]");
    card(OLD, CONFIG_OLD);
    file[CFG].len = 4096;
    config_refused("[3][C:\\CONFIG.TXT is 4 KB or|larger. Nothing was changed.][ OK ]");

    /* 4095 bytes without the keys: the added lines do not fit */
    card(OLD, "");
    for (i = 0; i < 4095; i++)
        file[CFG].data[i] = '#';
    file[CFG].len = 4095;
    CHECK(plat_load(next, &status) && next[CP_SET_RESOLUTION] == CP_SCREEN_NOT_SET);
    next[CP_SET_RESOLUTION] = S720;
    next[CP_SET_MEMPROT] = 2;
    CHECK(!plat_save(next) && alerts == 1 && njournal == 0);
    CHECK(same(alert, "[3][The new C:\\CONFIG.TXT|would be 4 KB or larger.|"
                      "Nothing was saved.][ OK ]"));

    /* every step that can fail */
#define CONFIG_SAME "C:\\CONFIG.TXT is unchanged.][ OK ]"
    config_failure(CREATE, CFG_BAK, -1, -36, "[3][Writing C:\\CONFIG.BAK failed|(GEMDOS error -36).|" CONFIG_SAME);
    config_failure(WRITE_SHORT, CFG_BAK, -1, 0, "[3][Writing C:\\CONFIG.BAK failed|(GEMDOS error -1).|" CONFIG_SAME);
    config_failure(CREATE, CFG_NEW, -1, -36, "[3][Writing C:\\CONFIG.NEW failed|(GEMDOS error -36).|" CONFIG_SAME);
    config_failure(WRITE, CFG_NEW, -1, -13, "[3][Writing C:\\CONFIG.NEW failed|(GEMDOS error -13).|" CONFIG_SAME);
    config_failure(WRITE_SHORT, CFG_NEW, -1, 0, "[3][Writing C:\\CONFIG.NEW failed|(GEMDOS error -1).|" CONFIG_SAME);
    config_failure(CLOSE, CFG_NEW, -1, -1, "[3][Writing C:\\CONFIG.NEW failed|(GEMDOS error -1).|" CONFIG_SAME);
    config_failure(RENAME, CFG, -1, -36, "[3][Renaming C:\\CONFIG.TXT failed|(GEMDOS error -36).|" CONFIG_SAME);
    config_failure(RENAME, CFG_NEW, -1, -36, "[3][Renaming C:\\CONFIG.NEW failed|(GEMDOS error -36).|" CONFIG_SAME);
    config_failure(RENAME, CFG_NEW, CFG_OLD, -36, "[3][Renaming C:\\CONFIG.NEW failed|(GEMDOS error -36).|"
                                                  "The old text is in|C:\\CONFIG.OLD.][ OK ]");

    test_backup();
    test_short_read();
}

int main(void)
{
    int i;

    /* no file: defaults; saving writes no backup */
    only(0);
    CHECK(plat_load(next, &status) && status == CP_FILE_MISSING);
    CHECK(next[CP_SET_MEMPROT] == 1 && next[CP_SET_ASID] == 0);
    CHECK(next[CP_SET_SDMODE] == 0 && next[CP_SET_BCACHE] == 32768);
    CHECK(next[CP_SET_BCACHEPCT] == 5 && next[CP_SET_CPUCLK] == 1);
    CHECK(next[CP_SET_PLANES] == 16 && next[CP_SET_BUSYMOUSE] == 1);
    CHECK(next[CP_SET_SERIAL] == 0);
    next[CP_SET_ASID] = 2;
    next[CP_SET_BCACHEPCT] = 50;
    CHECK(plat_save(next) && holds(TXT, "asid=tiny bcachepct=50\n"));
    CHECK(!file[BAK].exists && !file[NEW].exists && alerts == 0);

    /* every setting on, then back to its default: no token is left */
    CHECK(plat_load(next, &status) && next[CP_SET_ASID] == 2);
    next[CP_SET_ASID] = 0;
    next[CP_SET_BCACHEPCT] = 5;
    next[CP_SET_CPUCLK] = 0;
    next[CP_SET_PLANES] = 32;
    next[CP_SET_BUSYMOUSE] = 0;
    next[CP_SET_SERIAL] = 1;
    CHECK(plat_save(next)
          && holds(TXT, "cpuclk=firmware input=aes serial=on vdiplanes=32\n"));
    CHECK(plat_load(next, &status) && next[CP_SET_CPUCLK] == 0);
    CHECK(next[CP_SET_PLANES] == 32 && next[CP_SET_BUSYMOUSE] == 0);
    CHECK(next[CP_SET_SERIAL] == 1);
    next[CP_SET_CPUCLK] = 1;
    next[CP_SET_PLANES] = 16;
    next[CP_SET_BUSYMOUSE] = 1;
    next[CP_SET_SERIAL] = 0;
    CHECK(plat_save(next) && holds(TXT, "\n"));

    /* replaced: foreign tokens and unchanged settings stay */
    only(OLD);
    put(BAK, "an older backup");
    CHECK(plat_load(next, &status) && status == CP_FILE_READ);
    CHECK(next[CP_SET_MEMPROT] == 0);
    next[CP_SET_MEMPROT] = 2;
    next[CP_SET_BCACHE] = 8192;
    CHECK(plat_save(next) && holds(TXT, NEW_TEXT) && holds(BAK, OLD));
    CHECK(!file[NEW].exists && alerts == 0 && open_files == 0);
    CHECK(plat_load(next, &status) && next[CP_SET_MEMPROT] == 2
          && next[CP_SET_BCACHE] == 8192);

    /* the file goes away: the old text does not come back */
    only(0);
    CHECK(plat_load(next, &status) && status == CP_FILE_MISSING);
    CHECK(plat_save(next) && !file[TXT].exists); /* nothing changed */
    next[CP_SET_ASID] = 1;
    CHECK(plat_save(next) && holds(TXT, "asid=on\n") && !file[BAK].exists);

    /* not readable: next[] untouched */
    only(OLD);
    for (i = 0; i < CP_SET_COUNT; i++)
        next[i] = 77;
    fail_file = TXT;
    fail_step = OPEN;
    fail_code = -36;
    CHECK(!plat_load(next, &status) && status == CP_FILE_UNREADABLE);
    fail_step = READ;
    CHECK(!plat_load(next, &status) && status == CP_FILE_UNREADABLE);
    fail_step = NOTHING;
    file[TXT].len = 4096;
    CHECK(!plat_load(next, &status) && status == CP_FILE_TOO_LARGE);
    CHECK(next[0] == 77 && next[CP_SET_COUNT - 1] == 77 && open_files == 0);

    /* 4095 bytes are read; the new text would be too large */
    for (i = 0; i < 4095; i++)
        file[TXT].data[i] = 'a';
    file[TXT].len = 4095;
    CHECK(plat_load(next, &status) && status == CP_FILE_READ);
    alerts = 0;
    next[CP_SET_ASID] = 1;
    CHECK(!plat_save(next) && alerts == 1);
    CHECK(same(alert, "[3][The new C:\\CMDLINE.TXT|would be 4 KB or larger.|"
                      "Nothing was saved.][ OK ]"));
    CHECK(file[TXT].len == 4095 && !file[BAK].exists && !file[NEW].exists);

    /* every step that can fail */
#define UNCHANGED "C:\\CMDLINE.TXT is unchanged.][ OK ]"
    failure(CREATE, BAK, -36, "[3][Writing C:\\CMDLINE.BAK failed|(GEMDOS error -36).|" UNCHANGED);
    failure(WRITE, BAK, -13, "[3][Writing C:\\CMDLINE.BAK failed|(GEMDOS error -13).|" UNCHANGED);
    failure(WRITE_SHORT, BAK, 0, "[3][Writing C:\\CMDLINE.BAK failed|(GEMDOS error -1).|" UNCHANGED);
    failure(CREATE, NEW, -36, "[3][Writing C:\\CMDLINE.NEW failed|(GEMDOS error -36).|" UNCHANGED);
    failure(WRITE_SHORT, NEW, 0, "[3][Writing C:\\CMDLINE.NEW failed|(GEMDOS error -1).|" UNCHANGED);
    failure(CLOSE, NEW, -1, "[3][Writing C:\\CMDLINE.NEW failed|(GEMDOS error -1).|" UNCHANGED);
    failure(DELETE, TXT, -36, "[3][Deleting C:\\CMDLINE.TXT failed|(GEMDOS error -36).|" UNCHANGED);
    failure(RENAME, NEW, -36, "[3][Renaming C:\\CMDLINE.NEW failed|(GEMDOS error -36).|"
                              "The old text is in|C:\\CMDLINE.BAK.][ OK ]");

    test_config();

    printf("startfile-host: %d checks, %d failed\n", checks, bad);
    return bad ? 1 : 0;
}
