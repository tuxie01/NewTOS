/*
 * outname.c - TT4X TOOL04: folder and name of the result file of the
 * test tools TTPROBE, VDILOGC and VDIBENCH (test tools only, never in
 * ROM). Plain 68000 code, GEMDOS and one AES call only, no gemlib.
 *
 * Folder of the program (on_progdir):
 *  1. shel_read. The ROM desktop of TOS 3.06 and of TT4X (desk/deskshel.c
 *     and aes4/deskshel.c exec_file/run_it) hands the full name of the
 *     program ("C:\TT4XTEST\TTPROBE.PRG", window path + name, or the
 *     name of the installed application) to shel_write; sh_main
 *     (aes/gemshlib.c, aes4/gemshlib.c) starts exactly that string with
 *     dos_exec ("the full pathname is written to the global command
 *     string") and shel_read returns it until the next shel_write. It is
 *     taken only if it is "X:\...\STEM.EXT" with the base name of this
 *     program: a program started by a shell with Pexec (no shel_write)
 *     reads the command of the shell instead.
 *  2. Otherwise the current folder (Dgetdrv/Dgetpath): no AES (\AUTO\),
 *     started by a shell, program renamed. The desktop sets it to the
 *     folder of the program only with "default directory: application"
 *     (the default, #E bit 3 in DESKTOP.INF/NEWDESK.INF); with "top
 *     window" it is the folder of the top window, hence 1. first.
 * A program without appl_init of its own (TTPROBE, VDILOGC) gets
 * appl_init + shel_read + appl_exit here; appl_init leaves global[0] = 0
 * without an AES (as tools/tests/vdilog/vlmain.c aes_present).
 *
 * Free name (on_create): NAME.EXT, then NAMExx01.EXT .. NAMExx99.EXT
 * (base name cut to 6 characters, 8.3). A name is taken if Fsfirst finds
 * any entry with it (files of every attribute, folders). The first free
 * one is created with Fcreate; nothing is ever overwritten. A folder
 * that cannot be written makes Fcreate fail (write protect, read-only
 * medium, no such folder): the caller then tries its next folder.
 */

#include <osbind.h>
#include <stdio.h>
#include <string.h>
#include "outname.h"

#define SHBUF 256		/* shel_read copies CMDLEN = 128 bytes */
#define FA_ALL 0x37		/* read-only, hidden, system, folder, archive */
#define E_FILNF (-33)
#define E_NMFIL (-49)

/* ---- AES binding (trap #2, d0 = 200) ---- */

static short a_contrl[5], a_global[15], a_intin[16], a_intout[16];
static long a_addrin[16], a_addrout[16];
static void *a_pb[6] = { a_contrl, a_global, a_intin, a_intout, a_addrin, a_addrout };

static void a_call(short op, short nii, short nio, short nai)
{
	register void *pb __asm__("d1") = a_pb;

	a_contrl[0] = op;
	a_contrl[1] = nii;
	a_contrl[2] = nio;
	a_contrl[3] = nai;
	a_contrl[4] = 0;
	__asm__ volatile ("move.w #200,%%d0\n\ttrap #2"
		: : "r"(pb) : "d0", "d2", "a0", "a1", "a2", "cc", "memory");
}

/* appl_init, shel_read, appl_exit; 0 if no AES answers */
static int a_shel_read(char *cmd, char *tail)
{
	int ok;

	a_global[0] = 0;
	a_intout[0] = -1;
	a_call(10, 0, 1, 0);			/* appl_init */
	if (a_global[0] == 0 || a_intout[0] < 0)
		return 0;
	a_addrin[0] = (long)cmd;
	a_addrin[1] = (long)tail;
	a_intout[0] = 0;
	a_call(120, 0, 1, 2);			/* shel_read */
	ok = a_intout[0] != 0;
	a_call(19, 0, 1, 0);			/* appl_exit */
	return ok;
}

/* ---- folder of the program ---- */

static int upper(int c)
{
	return c >= 'a' && c <= 'z' ? c - ('a' - 'A') : c;
}

/* length of the folder part of cmd ("X:\...\" incl. the last backslash), 0 = not usable */
static int cmd_dir(const char *cmd, const char *stem)
{
	const char *p, *b;
	int i;

	if (upper(cmd[0]) < 'A' || upper(cmd[0]) > 'Z' || cmd[1] != ':' || cmd[2] != '\\')
		return 0;
	p = strrchr(cmd, '\\');
	b = p + 1;
	for (i = 0; stem[i]; i++)
		if (upper(b[i]) != upper(stem[i]))
			return 0;
	if (b[i] != '.' && b[i] != 0)
		return 0;
	if (b - cmd >= ON_PATHLEN - 16)
		return 0;
	return (int)(b - cmd);
}

int on_progdir(char *dir, const char *stem, const char *shcmd)
{
	static char cmd[SHBUF], tail[SHBUF];
	int n, d;
	size_t l;

	if (shcmd == NULL) {
		memset(cmd, 0, sizeof(cmd));
		if (a_shel_read(cmd, tail))
			shcmd = cmd;
		cmd[SHBUF - 1] = 0;
	}
	if (shcmd != NULL && (n = cmd_dir(shcmd, stem)) > 0) {
		memcpy(dir, shcmd, n);
		dir[n] = 0;
		dir[0] = (char)upper(dir[0]);
		return 1;
	}
	d = Dgetdrv();
	dir[0] = (char)('A' + d);
	dir[1] = ':';
	dir[2] = 0;
	if (Dgetpath(dir + 2, d + 1) < 0 || strlen(dir) >= ON_PATHLEN - 16)
		dir[2] = 0;
	l = strlen(dir);
	if (dir[l - 1] != '\\') {
		dir[l] = '\\';
		dir[l + 1] = 0;
	}
	return 0;
}

static unsigned short bootdev;

static long get_bootdev(void)
{
	bootdev = *(volatile unsigned short *)0x446;
	return 0;
}

void on_bootroot(char *dir)
{
	Supexec(get_bootdev);
	sprintf(dir, "%c:\\", 'A' + (bootdev & 31));
}

int on_samedir(const char *a, const char *b)
{
	for (; *a && upper(*a) == upper(*b); a++, b++)
		;
	return *a == 0 && *b == 0;
}

/* ---- first free name ---- */

long on_create(char *path, const char *dir, const char *name)
{
	_DTA dta, *old;
	const char *dot = strchr(name, '.');
	int bl = dot ? (int)(dot - name) : (int)strlen(name);
	int n;
	long r;

	if (bl > 6)
		bl = 6;
	old = Fgetdta();
	Fsetdta(&dta);
	for (n = 0; n < 100; n++) {
		if (n == 0)
			snprintf(path, ON_PATHLEN, "%s%s", dir, name);
		else
			snprintf(path, ON_PATHLEN, "%s%.*s%02d%s", dir, bl, name, n, dot ? dot : "");
		r = Fsfirst(path, FA_ALL);
		if (r == 0)
			continue;			/* taken */
		if (r == E_FILNF || r == E_NMFIL)
			r = Fcreate(path, 0);	/* free */
		Fsetdta(old);
		return r;
	}
	Fsetdta(old);
	return ON_FULL;
}
