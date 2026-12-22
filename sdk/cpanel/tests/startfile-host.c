/*
 * startfile-host.c -- host test of the Control Panel's start file handling
 * (platform/newtos/startfile.c, included below) against a small GEMDOS in
 * memory in place of mint/osbind.h. Run by sdk/run-host-tests.sh.
 */
#include <gem.h>

#define _MINT_OSBIND_H 1 /* keeps the trap macros out */

static long Fopen(const char *name, int mode);
static long Fcreate(const char *name, int attr);
static long Fclose(long h);
static long Fread(long h, long n, void *buf);
static long Fwrite(long h, long n, const void *buf);
static long Fdelete(const char *name);
static long Frename(int zero, const char *old, const char *new_name);

#include "../platform/newtos/startfile.c"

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

/* ---- the GEMDOS: three files, a handle is the file's number + 6 ---------- */

enum { TXT, BAK, NEW, NFILES };
static struct { short exists; long len; char data[6000]; } file[NFILES];

/* The step that fails, its file and its error code; WRITE_SHORT stores half. */
enum { NOTHING, OPEN, READ, CREATE, WRITE, WRITE_SHORT, CLOSE, DELETE, RENAME };
static short fail_step, fail_file;
static long fail_code;
static short open_files;

static int index_of(const char *name)
{
    if (same(name, "C:\\CMDLINE.TXT"))
        return TXT;
    if (same(name, "C:\\CMDLINE.BAK"))
        return BAK;
    CHECK(same(name, "C:\\CMDLINE.NEW"));
    return NEW;
}

static int fails(int step, int f)
{
    return fail_step == step && fail_file == f;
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
    for (i = 0; i < n && i < file[f].len; i++)
        ((char *)buf)[i] = file[f].data[i];
    return i;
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
    rename_failed = 0;
    alerts = 0;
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
    CHECK(plat_save(next) && holds(TXT, "\n") && !file[BAK].exists);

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

    printf("startfile-host: %d checks, %d failed\n", checks, bad);
    return bad ? 1 : 0;
}
