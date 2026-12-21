/*
 * vdibench.c - TT4X VDI00b/VDI00c: GEM benchmark for the VDI (and a few AES
 * window and dialog calls) with a self test (test program only, never
 * in ROM)
 *
 * A GEM application (appl_init, menu bar, own virtual workstations).
 * The menu tree and the dialogs are built in the code (rsrc_obfix), there
 * is no RSC file. Menu (shortcuts in brackets):
 *   Desk    About VDIBENCH (version, build, TOS, AES, cookies)
 *   Datei   Test starten (^T), Ergebnisse speichern... (^S),
 *           Baseline laden... (^O), Ende (^Q)
 *   Extras  Ergebnisse anzeigen (^E), Vergleich mit Baseline (^V),
 *           Systeminfo (^I)
 * Cursor keys scroll the text window (results, comparison).
 *
 * Test run: a window (title bar only) whose work area is 80 % of the
 * screen width and height, centred (moved down below the menu bar if
 * needed). Everything is drawn inside that work area: the self test
 * band and the benchmark area with clipping to the work area (except
 * the v_gtext "noclip" tests, whose text lies inside the work area).
 * During the run no result text is shown; the progress is the window
 * title ("VDIBENCH k/N: <test> (pass)"). The values stay in memory. After the
 * run the bench window is closed and the results are shown in a text
 * window with sliders (table: ops/s, relation to the baseline, spread).
 *
 *  1. Self test (every run, on two fresh virtual workstations A and B on
 *     the physical workstation of the AES, graf_handle): the fixed
 *     sequence of VDI00 (attribute and inquire calls of the
 *     TT4X_VDIFAST02 fast path with values in and out of range on A and
 *     B in turn, calls with the full attribute copy, invalid handle 99,
 *     vsin_mode/vqin_mode with the modes restored, a drawing sequence).
 *     The answers (contrl[2], contrl[4], intout, ptsout) are hashed
 *     (FNV-1a 32 bit, "selftest"). The drawing sequence runs in a band
 *     of 160 rows and min(320, work width) columns at the top left of the
 *     work area, clipped to the band; the screen memory of the band is
 *     hashed ("pixel"). Both values depend on the resolution (and on the
 *     window position, which is fixed per resolution), not on time.
 *  2. Benchmark: per test NPASS (3) passes of a fixed time window of 2 s
 *     (400 _hz_200 ticks from a tick edge); counted are the calls done in
 *     it. The clock is read between blocks of 16 calls (window tests:
 *     every call), the last block counts pro rata. Time base: the counter
 *     of MFP timer C (read only, 26 us) on top of _hz_200, else _hz_200.
 *     Per test median, minimum, maximum and spread. Coordinates and
 *     lengths of the drawing tests come from a fixed xorshift32 sequence
 *     (see "benchmark"); x alignment "x16", "x+n" (not aligned), "mix".
 *     The time includes the trap binding of this program and the loop.
 *     enquire  vq_extnd (0 and 1), vqt_attributes, vql_attributes,
 *              vq_key_s
 *     attrib   vsl_color, vsl_type, vsf_color, vswr_mode
 *     v_pline  2 points horizontal/vertical/diagonal, 3 points corner
 *              and diagonal, positions and lengths varied
 *     v_gtext  font 8x16 and 8x8 (vst_height 13 / 6), 10..30 characters,
 *              x16 / x+n / mix, clipping off (text inside the work area),
 *              on (work area), on with the text cut at both ends
 *     blit     vro_cpyfm 32x32 screen to screen and memory to screen
 *              (source with the planes of the screen), vrt_cpyfm 32x32
 *              1 plane to screen, vr_recfl 32x32, each x16 / x+n / mix
 *     window   wind_open+wind_close of a second window over the bench
 *              window, wind_set WF_CURRXYWH (move by 32 px and back),
 *              both with the WM_REDRAW messages handled (rectangle list,
 *              fill); objc_draw of a dialog (as form_do draws it, no
 *              input), form_dial START + objc_draw + form_dial FINISH
 *              with the redraw of the bench window
 *
 * Save: text file (*.VBR, "VDIBENCH results 2"), header lines "key: value"
 * (date, TOS, AES, screen and planes, TT4X features, NVDI, CPU/FPU/machine
 * from the cookies, self test, method, time base, PRNG, run time), then
 * one line per test "name;median_us;min_us;max_us;spread_pct;calls"
 * (calls = median calls per 2 s). The file selector for saving starts in
 * the folder of the program with the first free name VDIBENCH.VBR,
 * VDIBEN01.VBR .. VDIBEN99.VBR; if that folder cannot be written, in the
 * root of the boot drive (TOOL04, ../common/outname.c); the full name of
 * the file written is shown at the end. Load baseline: such a file or one of
 * version 1 ("name;us;calls_per_s", median comparison only). Comparison
 * (table, baseline = 100 %, bar per test): change of the median, marked
 * "in the noise" if smaller than the larger spread of the two; geometric
 * mean per category and over all tests. Extras/Systeminfo (^I): machine,
 * operating system, AES, display in a second text window.
 */

#include <gem.h>
#include <osbind.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "outname.h"

#ifndef BUILD_INFO
#define BUILD_INFO "unknown"
#endif
#define VERSION "3.2"

/* Atari character set */
#define A_ae "\x84"
#define A_oe "\x94"
#define A_ue "\x81"
#define A_Ue "\x9a"
#define A_Ae "\x8e"
#define A_mu "\xe6"

#define C_TT4X 0x54543458UL             /* 'TT4X' */
#define C_NVDI 0x4e564449UL             /* 'NVDI' */
#define C_CPU  0x5f435055UL             /* '_CPU' */
#define C_FPU  0x5f465055UL             /* '_FPU' */
#define C_MCH  0x5f4d4348UL             /* '_MCH' */
#define C_VDO  0x5f56444fUL             /* '_VDO' */

#define SELF_W 320                      /* self test band, at most */
#define SELF_H 160

static char line[640];

/* ---- system values (supervisor) ---- */

static unsigned long hz200_v;
static long do_hz200(void)
{
	hz200_v = *(volatile unsigned long *)0x4ba;
	return 0;
}
static unsigned long hz200(void)
{
	Supexec(do_hz200);
	return hz200_v;
}

static unsigned long os_ver, tt4x_feat, ck_cpu, ck_fpu, ck_mch, ck_vdo;
static int has_tt4x, has_nvdi, has_cpu, has_fpu, has_mch, has_vdo;
static unsigned short nvdi_ver;
static unsigned long os_date, st_ram, tt_ram;
static long do_sys(void)
{
	const unsigned long *c;
	unsigned long sysbase, rt;
	int i;

	sysbase = *(volatile unsigned long *)0x4f2;
	os_ver = *(volatile unsigned short *)(sysbase + 2);
	/* date (BCD $MMDDYYYY) from the header at os_beg */
	os_date = *(volatile unsigned long *)(*(volatile unsigned long *)(sysbase + 8) + 0x18);
	st_ram = *(volatile unsigned long *)0x42e;              /* phystop */
	rt = *(volatile unsigned long *)0x5a4;                  /* ramtop */
	if (*(volatile unsigned long *)0x5a8 == 0x1357bd13UL && rt > 0x01000000UL)
		tt_ram = rt - 0x01000000UL;
	c = *(const unsigned long * volatile *)0x5a0;
	for (i = 0; c != 0 && i < 128 && c[0] != 0; i++, c += 2) {
		if (c[0] == C_TT4X && c[1] != 0) {
			has_tt4x = 1;
			tt4x_feat = ((const unsigned long *)c[1])[2];
		} else if (c[0] == C_NVDI) {
			has_nvdi = 1;
			if (c[1] != 0)
				nvdi_ver = *(const unsigned short *)c[1];
		} else if (c[0] == C_CPU) {
			has_cpu = 1;
			ck_cpu = c[1];
		} else if (c[0] == C_FPU) {
			has_fpu = 1;
			ck_fpu = c[1];
		} else if (c[0] == C_MCH) {
			has_mch = 1;
			ck_mch = c[1];
		} else if (c[0] == C_VDO) {
			has_vdo = 1;
			ck_vdo = c[1];
		}
	}
	return 0;
}

static const char *fpu_name(void)
{
	unsigned long f = (ck_fpu >> 16) & 0x1e;

	if (!has_fpu)
		return "?";
	return f & 0x10 ? "68060" : f & 8 ? "68040" : f == 6 ? "68882" : f == 4 ? "68881"
	     : f == 2 ? "68881/2" : "keine";
}

/* ---- VDI binding of the self test and of the benchmark loops ---- */

static short contrl[12];
static short intin[128], ptsin[256], intout[128], ptsout[128];
static void *vpb[5] = { contrl, intin, ptsin, intout, ptsout };

static void vdi_trap(void)
{
	register void *pb __asm__("d1") = vpb;

	__asm__ volatile("move.w #115,%%d0\n\ttrap #2"
	                 : "+r"(pb) : : "d0", "d2", "a0", "a1", "a2", "memory", "cc");
}

static void vdic(short op, short nptsin, short nintin, short h)
{
	contrl[0] = op;
	contrl[1] = nptsin;
	contrl[3] = nintin;
	contrl[5] = 0;
	contrl[6] = h;
	vdi_trap();
}

/* ---- workstations ---- */

static short hphys, hA, hB, hU;         /* AES phys, bench A/B, user interface */
static short scr_w, scr_h, scr_planes, cell_w, cell_h;
static short gl_wc, gl_hc, gl_wb, gl_hb;
static short px_w, px_h, vdi_fonts, vdi_colors;
static GRECT desk;

static short opnvwk(void)
{
	int i;

	for (i = 0; i < 10; i++)
		intin[i] = 1;
	intin[10] = 2;
	vdic(100, 0, 11, hphys);
	return contrl[6];
}

static int open_ab(void)
{
	hA = opnvwk();
	hB = opnvwk();
	return hA > 0 && hB > 0;
}

static void close_ab(void)
{
	if (hB > 0)
		vdic(101, 0, 0, hB);
	if (hA > 0)
		vdic(101, 0, 0, hA);
	hA = hB = 0;
}

/* ---- rectangles, fill, redraw ---- */

static int rc_inter(const GRECT *a, GRECT *b)
{
	short x0 = a->g_x > b->g_x ? a->g_x : b->g_x;
	short y0 = a->g_y > b->g_y ? a->g_y : b->g_y;
	short x1 = a->g_x + a->g_w < b->g_x + b->g_w ? a->g_x + a->g_w : b->g_x + b->g_w;
	short y1 = a->g_y + a->g_h < b->g_y + b->g_h ? a->g_y + a->g_h : b->g_y + b->g_h;

	b->g_x = x0;
	b->g_y = y0;
	b->g_w = x1 - x0;
	b->g_h = y1 - y0;
	return x1 > x0 && y1 > y0;
}

static void clip_u(const GRECT *r)
{
	short p[4];

	p[0] = r->g_x;
	p[1] = r->g_y;
	p[2] = r->g_x + r->g_w - 1;
	p[3] = r->g_y + r->g_h - 1;
	vs_clip(hU, 1, p);
}

static void fill_u(const GRECT *r, short col)
{
	short p[4];

	p[0] = r->g_x;
	p[1] = r->g_y;
	p[2] = r->g_x + r->g_w - 1;
	p[3] = r->g_y + r->g_h - 1;
	vsf_interior(hU, 1);
	vsf_color(hU, col);
	vswr_mode(hU, 1);
	vr_recfl(hU, p);
}

static int upd_held, mouse_off;         /* held by the test run */

static short wb = -1, w2 = -1;          /* bench, second window */
struct twin;
static struct twin *tw_of(short h);
static void text_draw(struct twin *tw, const GRECT *r);

/* redraw area r of window h: fill (bench windows) or text */
static void redraw(short h, const GRECT *area)
{
	GRECT r, a;
	struct twin *tw = tw_of(h);

	if (h != wb && h != w2 && !tw)
		return;
	if (!upd_held)
		wind_update(BEG_UPDATE);
	if (!mouse_off)
		graf_mouse(M_OFF, NULL);
	wind_get(h, WF_FIRSTXYWH, &r.g_x, &r.g_y, &r.g_w, &r.g_h);
	while (r.g_w > 0 && r.g_h > 0) {
		a = *area;
		if (rc_inter(&r, &a)) {
			if (tw)
				text_draw(tw, &a);
			else {
				clip_u(&a);
				fill_u(&a, 0);
			}
		}
		wind_get(h, WF_NEXTXYWH, &r.g_x, &r.g_y, &r.g_w, &r.g_h);
	}
	vs_clip(hU, 0, NULL);
	if (!mouse_off)
		graf_mouse(M_ON, NULL);
	if (!upd_held)
		wind_update(END_UPDATE);
}

/* handle the pending messages (redraws) without waiting */
static void drain(void)
{
	short msg[8], d, ev;

	do {
		ev = evnt_multi(MU_MESAG | MU_TIMER, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		                msg, 0L, &d, &d, &d, &d, &d, &d);
		if ((ev & MU_MESAG) && msg[0] == WM_REDRAW)
			redraw(msg[3], (const GRECT *)&msg[4]);
	} while (ev & MU_MESAG);
}

/* ---- object trees ---- */

static void ob_set(OBJECT *t, int i, short next, short head, short tail, unsigned short type,
                   unsigned short flags, unsigned short state, long spec,
                   short x, short y, short w, short h)
{
	t[i].ob_next = next;
	t[i].ob_head = head;
	t[i].ob_tail = tail;
	t[i].ob_type = type;
	t[i].ob_flags = flags;
	t[i].ob_state = state;
	t[i].ob_spec.index = spec;
	t[i].ob_x = x;
	t[i].ob_y = y;
	t[i].ob_width = w;
	t[i].ob_height = h;
}

static void tree_fix(OBJECT *t, int n)
{
	int i;

	for (i = 0; i < n; i++)
		rsrc_obfix(t, i);
}

#define STR(s) ((long)(s))

/* menu */
enum { MI_ROOT, MI_BAR, MI_ACTIVE, MI_TDESK, MI_TFILE, MI_TEXTRA, MI_SCREEN,
       MI_DBOX, MI_ABOUT, MI_DSEP, MI_ACC1, MI_ACC2, MI_ACC3, MI_ACC4, MI_ACC5, MI_ACC6,
       MI_FBOX, MI_RUN, MI_SAVE, MI_LOAD, MI_FSEP, MI_QUIT,
       MI_XBOX, MI_SHOW, MI_CMP, MI_SYS, MI_N };
static OBJECT menu[MI_N];

static void menu_build(void)
{
	static const char *const item[] = {
		"  " A_Ue "ber VDIBENCH...  ", "--------------------",
		"  Desk Accessory 1  ", "  Desk Accessory 2  ", "  Desk Accessory 3  ",
		"  Desk Accessory 4  ", "  Desk Accessory 5  ", "  Desk Accessory 6  " };
	int i, b;

	ob_set(menu, MI_ROOT, -1, MI_BAR, MI_SCREEN, G_IBOX, 0, 0, 0L, 0, 0, 80, 25);
	ob_set(menu, MI_BAR, MI_SCREEN, MI_ACTIVE, MI_ACTIVE, G_BOX, 0, 0, 0x00001100L, 0, 0, 80, 0x0201);
	ob_set(menu, MI_ACTIVE, MI_BAR, MI_TDESK, MI_TEXTRA, G_IBOX, 0, 0, 0L, 2, 0, 21, 0x0301);
	ob_set(menu, MI_TDESK, MI_TFILE, -1, -1, G_TITLE, 0, 0, STR(" Desk "), 0, 0, 6, 0x0301);
	ob_set(menu, MI_TFILE, MI_TEXTRA, -1, -1, G_TITLE, 0, 0, STR(" Datei "), 6, 0, 7, 0x0301);
	ob_set(menu, MI_TEXTRA, MI_ACTIVE, -1, -1, G_TITLE, 0, 0, STR(" Extras "), 13, 0, 8, 0x0301);
	ob_set(menu, MI_SCREEN, MI_ROOT, MI_DBOX, MI_XBOX, G_IBOX, 0, 0, 0L, 0, 0x0301, 80, 19);
	ob_set(menu, MI_DBOX, MI_FBOX, MI_ABOUT, MI_ACC6, G_BOX, 0, 0, 0x00ff1100L, 2, 0, 20, 8);
	for (i = 0; i < 8; i++)
		ob_set(menu, MI_ABOUT + i, i < 7 ? MI_ABOUT + i + 1 : MI_DBOX, -1, -1, G_STRING, 0,
		       i == 1 ? OS_DISABLED : 0, STR(item[i]), 0, (short)i, 20, 1);
	ob_set(menu, MI_FBOX, MI_XBOX, MI_RUN, MI_QUIT, G_BOX, 0, 0, 0x00ff1100L, 8, 0, 29, 5);
	ob_set(menu, MI_RUN, MI_SAVE, -1, -1, G_STRING, 0, 0,
	       STR("  Test starten           ^T "), 0, 0, 29, 1);
	ob_set(menu, MI_SAVE, MI_LOAD, -1, -1, G_STRING, 0, 0,
	       STR("  Ergebnisse speichern...  ^S"), 0, 1, 29, 1);
	ob_set(menu, MI_LOAD, MI_FSEP, -1, -1, G_STRING, 0, 0,
	       STR("  Baseline laden...       ^O "), 0, 2, 29, 1);
	ob_set(menu, MI_FSEP, MI_QUIT, -1, -1, G_STRING, 0, OS_DISABLED,
	       STR("-----------------------------"), 0, 3, 29, 1);
	ob_set(menu, MI_QUIT, MI_FBOX, -1, -1, G_STRING, 0, 0,
	       STR("  Ende                    ^Q "), 0, 4, 29, 1);
	ob_set(menu, MI_XBOX, MI_SCREEN, MI_SHOW, MI_SYS, G_BOX, 0, 0, 0x00ff1100L, 15, 0, 28, 3);
	ob_set(menu, MI_SHOW, MI_CMP, -1, -1, G_STRING, 0, 0,
	       STR("  Ergebnisse anzeigen    ^E "), 0, 0, 28, 1);
	ob_set(menu, MI_CMP, MI_SYS, -1, -1, G_STRING, 0, 0,
	       STR("  Vergleich mit Baseline ^V "), 0, 1, 28, 1);
	ob_set(menu, MI_SYS, MI_XBOX, -1, -1, G_STRING, OF_LASTOB, 0,
	       STR("  Systeminfo             ^I "), 0, 2, 28, 1);
	tree_fix(menu, MI_N);
	menu[MI_ROOT].ob_width = menu[MI_BAR].ob_width = menu[MI_SCREEN].ob_width = scr_w;
	/* drop-down boxes must stay on the screen (ST low: 40 columns) */
	for (b = MI_DBOX; b != MI_SCREEN; b = menu[b].ob_next)
		if (menu[b].ob_x + menu[b].ob_width > scr_w - 1)
			menu[b].ob_x = scr_w - 1 - menu[b].ob_width;
}

/* About dialog */
#define AB_LINES 11
enum { AB_ROOT, AB_L0, AB_OK = AB_L0 + AB_LINES, AB_N };
static OBJECT about[AB_N];
static char ab_txt[AB_LINES][40];

static void about_build(void)
{
	int i;

	ob_set(about, AB_ROOT, -1, AB_L0, AB_OK, G_BOX, 0, OS_OUTLINED, 0x00021100L,
	       0, 0, 36, AB_LINES + 4);
	for (i = 0; i < AB_LINES; i++)
		ob_set(about, AB_L0 + i, AB_L0 + i + 1, -1, -1, G_STRING, 0, 0, STR(ab_txt[i]),
		       2, (short)(1 + i), 32, 1);
	ob_set(about, AB_OK, AB_ROOT, -1, -1, G_BUTTON, OF_SELECTABLE | OF_DEFAULT | OF_EXIT | OF_LASTOB,
	       0, STR("OK"), 14, AB_LINES + 2, 8, 1);
	tree_fix(about, AB_N);
}

/* dialog of the window tests */
enum { DL_ROOT, DL_TITLE, DL_TEXT, DL_EDIT, DL_BOXT, DL_B1, DL_B2, DL_OK, DL_N };
static OBJECT dlg[DL_N];
static char dl_edit[11] = "Benchmark";
static TEDINFO dl_ted[3] = {
	{ "Text mit TEDINFO", "", "", 3, 0, 2, 0x1180, 0, 0, 17, 1 },
	{ dl_edit, "Name: __________", "XXXXXXXXXX", 3, 0, 0, 0x1180, 0, 0, 11, 17 },
	{ "Boxtext", "", "", 3, 0, 2, 0x1172, 0, 1, 8, 1 },
};

static void dlg_build(void)
{
	ob_set(dlg, DL_ROOT, -1, DL_TITLE, DL_OK, G_BOX, 0, OS_OUTLINED, 0x00021100L, 0, 0, 30, 10);
	ob_set(dlg, DL_TITLE, DL_TEXT, -1, -1, G_STRING, 0, 0, STR("VDIBENCH Dialogtest"),
	       2, 1, 19, 1);
	ob_set(dlg, DL_TEXT, DL_EDIT, -1, -1, G_TEXT, 0, 0, STR(&dl_ted[0]), 2, 2, 26, 1);
	ob_set(dlg, DL_EDIT, DL_BOXT, -1, -1, G_FTEXT, OF_EDITABLE, 0, STR(&dl_ted[1]), 2, 4, 16, 1);
	ob_set(dlg, DL_BOXT, DL_B1, -1, -1, G_BOXTEXT, 0, 0, STR(&dl_ted[2]), 2, 6, 12, 1);
	ob_set(dlg, DL_B1, DL_B2, -1, -1, G_BUTTON, OF_SELECTABLE | OF_RBUTTON, OS_SELECTED,
	       STR("Eins"), 16, 6, 5, 1);
	ob_set(dlg, DL_B2, DL_OK, -1, -1, G_BUTTON, OF_SELECTABLE | OF_RBUTTON, 0,
	       STR("Zwei"), 23, 6, 5, 1);
	ob_set(dlg, DL_OK, DL_ROOT, -1, -1, G_BUTTON, OF_SELECTABLE | OF_DEFAULT | OF_EXIT | OF_LASTOB,
	       0, STR("OK"), 11, 8, 8, 1);
	tree_fix(dlg, DL_N);
}

/* ---- self test ---- */

static unsigned long crc_all, crc_pix;
static int self_n;
static int self_on;                     /* st() hashes */
static short sx0, sy0, s_w;             /* self test band */

static unsigned long fnv(unsigned long h, unsigned short w)
{
	h = (h ^ (w >> 8)) * 16777619UL;
	return (h ^ (w & 0xff)) * 16777619UL;
}

static void prefill(void)
{
	int i;

	for (i = 0; i < 64; i++)
		intout[i] = ptsout[i] = (short)0xa5a5;
	contrl[2] = contrl[4] = (short)0xa5a5;
}

/* call op on h with the current intin/ptsin and hash the result */
static void st(const char *name, short op, short np, short ni, short h)
{
	int i, n;

	(void)name;
	prefill();
	vdic(op, np, ni, h);
	if (!self_on)
		return;
	self_n++;
	crc_all = fnv(crc_all, contrl[2]);
	crc_all = fnv(crc_all, contrl[4]);
	n = contrl[4] > 4 && contrl[4] <= 64 ? contrl[4] : 4;
	for (i = 0; i < n; i++)
		crc_all = fnv(crc_all, intout[i]);
	n = contrl[2] > 2 && contrl[2] <= 32 ? contrl[2] * 2 : 4;
	for (i = 0; i < n; i++)
		crc_all = fnv(crc_all, ptsout[i]);
}

static void st1(const char *name, short op, short h, short v)
{
	intin[0] = v;
	st(name, op, 0, 1, h);
}

static void st2(const char *name, short op, short h, short v0, short v1)
{
	intin[0] = v0;
	intin[1] = v1;
	st(name, op, 0, 2, h);
}

static void stp(const char *name, short op, short h, short x, short y)
{
	ptsin[0] = x;
	ptsin[1] = y;
	st(name, op, 1, 0, h);
}

/* the inquire calls on h */
static void st_inq(short h)
{
	st("vql_attributes", 35, 0, 0, h);
	st("vqm_attributes", 36, 0, 0, h);
	st("vqf_attributes", 37, 0, 0, h);
	st("vqt_attributes", 38, 0, 0, h);
}

static void st_extnd(short h)
{
	st1("vq_extnd0", 102, h, 0);
	st1("vq_extnd1", 102, h, 1);
}

static void st_clip(short h, short on, short x0, short y0, short x1, short y1)
{
	intin[0] = on;
	ptsin[0] = x0;
	ptsin[1] = y0;
	ptsin[2] = x1;
	ptsin[3] = y1;
	st("vs_clip", 129, 2, 1, h);
}

/* clipping to the self test band */
static void st_band(short h)
{
	st_clip(h, 1, sx0, sy0, sx0 + s_w - 1, sy0 + SELF_H - 1);
}

static void st_height(short h, short ht)
{
	stp("vst_height", 12, h, 0, ht);
}

static void st_line(short h, short x0, short y0, short x1, short y1, short x2, short y2)
{
	ptsin[0] = sx0 + x0;
	ptsin[1] = y0;
	ptsin[2] = sx0 + x1;
	ptsin[3] = y1;
	ptsin[4] = sx0 + x2;
	ptsin[5] = y2;
	st("v_pline", 6, 3, 0, h);
}

static void st_text(short h, short x, short y, const char *s)
{
	int i;

	for (i = 0; s[i]; i++)
		intin[i] = (unsigned char)s[i];
	ptsin[0] = sx0 + x;
	ptsin[1] = y;
	st("v_gtext", 8, 1, i, h);
}

static void st_rect(const char *name, short op, short h, short x0, short y0, short x1, short y1)
{
	ptsin[0] = sx0 + x0;
	ptsin[1] = y0;
	ptsin[2] = sx0 + x1;
	ptsin[3] = y1;
	st(name, op, 2, 0, h);
}

static const short colv[] = { 0, 1, 5, 15, 16, 255, -3 };
#define NCOLV (int)(sizeof(colv) / sizeof(colv[0]))

static void self_attr(short h, short o)
{
	static const short ltype[] = { 0, 1, 3, 7, 8, -1 };
	static const short width[] = { 0, 1, 2, 3, 7, 40, 1000 };
	static const short mtype[] = { 0, 1, 6, 7 };
	static const short mheight[] = { 0, 1, 11, 50, 1000 };
	static const short interior[] = { 0, 1, 2, 3, 4, 5, -1 };
	static const short fstyle[] = { 0, 1, 12, 24, 25 };
	static const short wmode[] = { 0, 1, 2, 3, 4, 5 };
	static const short rot[] = { 0, 450, 900, 1800, 2700, 3599 };
	static const short align[][2] = { { 0, 0 }, { 1, 3 }, { 2, 5 }, { 3, 6 } };
	static const short eff[] = { 0, 1, 31, 63, 255 };
	static const short ends[][2] = { { 0, 0 }, { 1, 2 }, { 3, -1 } };
	unsigned int i, j;

	for (i = 0; i < sizeof(ltype) / sizeof(ltype[0]); i++)
		st1("vsl_type", 15, h, ltype[i]);
	st("vql_attributes", 35, 0, 0, h);
	for (i = 0; i < sizeof(width) / sizeof(width[0]); i++)
		stp("vsl_width", 16, h, width[i], 0);
	st("vql_attributes", 35, 0, 0, o);
	for (i = 0; i < NCOLV; i++)
		st1("vsl_color", 17, h, colv[i]);
	for (i = 0; i < sizeof(mtype) / sizeof(mtype[0]); i++)
		st1("vsm_type", 18, h, mtype[i]);
	for (i = 0; i < sizeof(mheight) / sizeof(mheight[0]); i++)
		stp("vsm_height", 19, h, 0, mheight[i]);
	for (i = 0; i < NCOLV; i++)
		st1("vsm_color", 20, h, colv[i]);
	st("vqm_attributes", 36, 0, 0, h);
	for (i = 0; i < sizeof(interior) / sizeof(interior[0]); i++) {
		st1("vsf_interior", 23, h, interior[i]);
		for (j = 0; j < sizeof(fstyle) / sizeof(fstyle[0]); j++)
			st1("vsf_style", 24, h, fstyle[j]);
		st("vqf_attributes", 37, 0, 0, h);
	}
	for (i = 0; i < NCOLV; i++)
		st1("vsf_color", 25, h, colv[i]);
	for (i = 0; i < sizeof(wmode) / sizeof(wmode[0]); i++) {
		st1("vswr_mode", 32, h, wmode[i]);
		st("vql_attributes", 35, 0, 0, h);
		st("vqt_attributes", 38, 0, 0, o);
	}
	for (i = 0; i < sizeof(rot) / sizeof(rot[0]); i++)
		st1("vst_rotation", 13, h, rot[i]);
	for (i = 0; i < NCOLV; i++)
		st1("vst_color", 22, h, colv[i]);
	for (i = 0; i < sizeof(align) / sizeof(align[0]); i++)
		st2("vst_alignment", 39, h, align[i][0], align[i][1]);
	for (i = 0; i < sizeof(eff) / sizeof(eff[0]); i++)
		st1("vst_effects", 106, h, eff[i]);
	for (i = 0; i < 3; i++)
		st1("vsf_perimeter", 104, h, (short)(i * 3));
	for (i = 0; i < sizeof(ends) / sizeof(ends[0]); i++)
		st2("vsl_ends", 108, h, ends[i][0], ends[i][1]);
	st1("vsl_udsty", 113, h, 0x5555);
	st1("vsl_udsty", 113, h, (short)0xf0f0);
	st_inq(h);
	st_inq(o);
	st_extnd(h);
}

/*
 * checksum of the band: rows sy0.., words of the columns sx0..sx0+s_w-1
 *
 * The band is fetched row by row with vro_cpyfm (screen to memory, device
 * format, S_ONLY) on the user interface workstation, not read at
 * Logbase(): with a graphics card under a VDI in RAM (fVDI, NVDI) the
 * XBIOS still points at the built-in screen, and reading 1600 bytes per
 * row from there runs off the end of ST-RAM into a bus error. Where
 * Logbase() is the screen the words fetched are the same ones, so the
 * checksum does not change. The calls are not counted in the self test.
 */
static short pix_row[(SELF_W / 16) * 32];   /* one row, up to 32 planes */
static void set_ptr(short *w, const void *p);

static void pix_sum(void)
{
	short src[10], dst[10];
	unsigned long i, w;
	short x, y;

	w = (unsigned long)(s_w / 16) * scr_planes;
	if (w > sizeof(pix_row) / sizeof(pix_row[0]))
		return;
	x = sx0 & ~15;
	memset(src, 0, sizeof(src));        /* fd_addr 0 = the screen */
	memset(dst, 0, sizeof(dst));
	set_ptr(dst, pix_row);
	dst[2] = s_w;
	dst[3] = 1;
	dst[4] = s_w / 16;
	dst[5] = 0;                         /* device specific format */
	dst[6] = scr_planes;
	vs_clip(hU, 0, NULL);
	for (y = 0; y < SELF_H; y++) {
		memset(pix_row, 0, sizeof(pix_row));
		set_ptr(&contrl[7], src);
		set_ptr(&contrl[9], dst);
		intin[0] = 3;
		ptsin[0] = x;
		ptsin[1] = sy0 + y;
		ptsin[2] = x + s_w - 1;
		ptsin[3] = sy0 + y;
		ptsin[4] = 0;
		ptsin[5] = 0;
		ptsin[6] = s_w - 1;
		ptsin[7] = 0;
		vdic(109, 4, 1, hU);
		for (i = 0; i < w; i++)
			crc_pix = fnv(crc_pix, (unsigned short)pix_row[i]);
	}
}

static void self_pixel(void)
{
	short y = sy0;

	/* clear the band (A: replace, solid, colour 0, clip to the band) */
	st_band(hA);
	st_band(hB);
	st1("vswr_mode", 32, hA, 1);
	st1("vsf_interior", 23, hA, 1);
	st1("vsf_color", 25, hA, 0);
	st1("vsf_perimeter", 104, hA, 1);
	st_rect("vr_recfl", 114, hA, 0, y, s_w - 1, y + SELF_H - 1);

	/* lines: A replace colour 1, B XOR colour 2, set in between */
	st1("vsl_type", 15, hA, 1);
	stp("vsl_width", 16, hA, 1, 0);
	st1("vsl_color", 17, hA, 1);
	st1("vsl_type", 15, hB, 1);
	stp("vsl_width", 16, hB, 1, 0);
	st_line(hA, 4, y + 4, 150, y + 4, 150, y + 40);
	st1("vswr_mode", 32, hB, 3);
	st1("vsl_color", 17, hB, 2);
	st_line(hA, 8, y + 8, 140, y + 8, 140, y + 36);
	st_line(hB, 2, y + 6, 160, y + 6, 100, y + 50);
	st1("vsl_type", 15, hA, 3);
	st("vql_attributes", 35, 0, 0, hB);
	st_line(hA, 10, y + 12, 130, y + 30, 10, y + 30);
	st1("vsl_type", 15, hB, 6);
	st1("vsl_udsty", 113, hB, (short)0xcccc);
	st_line(hB, 12, y + 14, 152, y + 14, 152, y + 44);

	/* text: A colour 3, B font 8x16 and rotated */
	st1("vst_color", 22, hA, 3);
	st_height(hB, 13);
	st_text(hA, 170, y + 20, "TT4X VDI02a");
	st1("vst_rotation", 13, hB, 900);
	st1("vswr_mode", 32, hA, 2);
	st_text(hA, 173, y + 40, "transparent");
	st1("vst_color", 22, hB, 1);
	st_text(hB, 300, y + 100, "rotated");
	st1("vst_effects", 106, hA, 1);
	st2("vst_alignment", 39, hA, 1, 0);
	st_text(hA, 230, y + 60, "bold centred");
	st1("vst_effects", 106, hA, 0);
	st2("vst_alignment", 39, hA, 0, 0);

	/* fills: A pattern, B solid, perimeter */
	st1("vswr_mode", 32, hA, 1);
	st1("vsf_interior", 23, hA, 2);
	st1("vsf_style", 24, hA, 5);
	st1("vsf_color", 25, hA, 4);
	st1("vsf_interior", 23, hB, 1);
	st1("vsf_color", 25, hB, 1);
	st1("vswr_mode", 32, hB, 1);
	st_rect("vr_recfl", 114, hA, 10, y + 60, 90, y + 90);
	st_rect("vr_recfl", 114, hB, 60, y + 80, 120, y + 110);
	st1("vsf_interior", 23, hB, 3);
	st1("vsf_style", 24, hB, 2);
	st1("vsf_perimeter", 104, hA, 1);
	st1("vsf_perimeter", 104, hB, 0);
	contrl[5] = 1;                          /* v_bar */
	ptsin[0] = sx0 + 130;
	ptsin[1] = y + 70;
	ptsin[2] = sx0 + 200;
	ptsin[3] = y + 120;
	prefill();
	contrl[0] = 11;
	contrl[1] = 2;
	contrl[3] = 0;
	contrl[6] = hA;
	vdi_trap();
	contrl[5] = 0;
	st_rect("vr_recfl", 114, hB, 140, y + 100, 210, y + 150);

	/* clipping on A, text cut by it, B attributes in between */
	st_clip(hA, 1, sx0 + 20, y + 120, sx0 + 100, y + 150);
	st1("vswr_mode", 32, hB, 2);
	st_extnd(hA);
	st_extnd(hB);
	st_height(hA, 6);
	st_text(hA, 4, y + 130, "clipped text 8x8 font");
	st_height(hA, 13);
	st_text(hA, 4, y + 150, "clipped 8x16 text");
	st_band(hA);
	st_extnd(hA);
	st_inq(hA);
	st_inq(hB);
	pix_sum();
}

static void selftest(void)
{
	static const short fastops[] = { 13, 15, 17, 18, 20, 22, 23, 24, 25, 32, 35, 36, 37, 38,
		39, 102, 104, 106, 108, 113, 115, 128 };
	short mode[5], offs = 0;
	unsigned int i;
	int d;

	crc_all = crc_pix = 2166136261UL;
	self_n = 0;
	self_on = 1;

	/* defaults of a fresh workstation */
	st_inq(hA);
	st_extnd(hA);
	st_inq(hB);

	/* attributes on A, then on B, with full-copy calls in between */
	self_attr(hA, hB);
	st_clip(hA, 1, 10, 20, 300, 180);
	st_extnd(hA);
	st_extnd(hB);
	st_height(hB, 6);
	st_inq(hB);
	self_attr(hB, hA);
	st_clip(hB, 1, 1, 2, 100, 50);
	st_extnd(hB);
	st_extnd(hA);
	st_height(hA, 13);
	st_inq(hA);
	st_inq(hB);

	/* invalid handle: nothing but contrl[2], contrl[4] = 0 */
	for (i = 0; i < sizeof(fastops) / sizeof(fastops[0]); i++) {
		intin[0] = 1;
		intin[1] = 1;
		ptsin[0] = ptsin[1] = 1;
		st("invalid", fastops[i], 1, 2, 99);
	}

	/* input modes (global): read, change on A, read on B, restore */
	for (d = 1; d <= 4; d++) {
		st1("vqin_mode", 115, hphys, (short)d);
		mode[d] = intout[0];
	}
	for (d = 1; d <= 4; d++) {
		st2("vsin_mode", 33, hA, (short)d, 2);
		st1("vqin_mode", 115, hB, (short)d);
		offs = 2 - intout[0];       /* TOS 3.06 returns mode - 1 */
	}
	for (d = 1; d <= 4; d++) {
		st2("vsin_mode", 33, hB, (short)d, (short)(mode[d] + offs));
		st1("vqin_mode", 115, hA, (short)d);
	}
	st("vq_key_s", 128, 0, 0, hA);

	self_pixel();

	/* back to defaults for the benchmark */
	st1("vswr_mode", 32, hA, 1);
	st1("vsl_type", 15, hA, 1);
	st1("vsl_color", 17, hA, 1);
	st1("vsf_interior", 23, hA, 1);
	st1("vsf_color", 25, hA, 1);
	st1("vst_rotation", 13, hA, 0);
	st1("vst_effects", 106, hA, 0);
	st1("vst_color", 22, hA, 1);

	self_on = 0;
}

/* ---- time base ---- */

/*
 * The 200 Hz system tick comes from MFP timer C (2.4576 MHz / 64 = 38400
 * Hz, data register 192). Its counter (TCDR) is only read, never written,
 * so the TOS timers are not touched: time = _hz_200 * 192 + (192 - TCDR),
 * read with the interrupts masked; a pending timer C interrupt (IPRB bit
 * 5) means the counter has already reloaded but _hz_200 is not yet
 * incremented. Unit 1/38400 s = 26.04 us. tb_check() verifies the timer
 * setup and, three times, the count over 20 ticks against _hz_200; if it
 * fails, only _hz_200 is used (unit 5 ms, same scale).
 */
#define TC_DIV 192                      /* timer C data: 38400 / 192 = 200 Hz */
#define TC_HZ 38400.0
#define MFP_IPRB  0xfffffa0dUL
#define MFP_TCDCR 0xfffffa1dUL
#define MFP_TCDR  0xfffffa23UL

static unsigned long now_h, now_m;
static int now_bad, use_mfp;
static unsigned char tcdcr_v;

static long do_now(void)
{
	volatile unsigned char *iprb = (volatile unsigned char *)MFP_IPRB;
	volatile unsigned char *tcdr = (volatile unsigned char *)MFP_TCDR;
	unsigned short sr;
	unsigned char p1, p2, d;
	unsigned long h;

	__asm__ volatile("move.w %%sr,%0\n\tori.w #0x0700,%%sr" : "=d"(sr) : : "cc");
	do {
		p1 = *iprb & 0x20;
		d = *tcdr;
		p2 = *iprb & 0x20;
	} while (p1 != p2);
	h = *(volatile unsigned long *)0x4ba;
	__asm__ volatile("move.w %0,%%sr" : : "d"(sr) : "cc");
	if (d > TC_DIV)                 /* 0 (seen at the reload) = 192 of the next tick */
		now_bad = 1;
	now_h = h;
	now_m = (h + (p1 ? 1 : 0)) * TC_DIV + (TC_DIV - d);
	return 0;
}

static long do_tcdcr(void)
{
	tcdcr_v = *(volatile unsigned char *)MFP_TCDCR;
	return 0;
}

static unsigned long tnow(void)
{
	Supexec(do_now);
	return use_mfp ? now_m : now_h * TC_DIV;
}

/* wait for the next _hz_200 edge, return the time right after it */
static unsigned long tick_edge(void)
{
	unsigned long h;

	Supexec(do_now);
	h = now_h;
	do
		Supexec(do_now);
	while (now_h == h);
	return use_mfp ? now_m : now_h * TC_DIV;
}

/* result of tb_check: 0 MFP ok, 1 timer C mode, 2 TCDR value, 3 time
   went back, 4 count per 20 ticks; tb_val: TCDCR, step or count */
static int tb_why;
static long tb_val;

static void tb_check1(void)
{
	unsigned long a, h, last;

	use_mfp = 0;
	Supexec(do_tcdcr);
	tb_val = tcdcr_v;
	tb_why = 1;
	if ((tcdcr_v & 0x70) != 0x50)
		return;
	now_bad = 0;
	Supexec(do_now);
	h = now_h;
	do
		Supexec(do_now);
	while (now_h == h);
	h = now_h;
	a = last = now_m;
	do {
		Supexec(do_now);
		if ((long)(now_m - last) < 0) {
			tb_why = 3;
			tb_val = (long)(now_m - last);
			return;
		}
		last = now_m;
	} while (now_h - h < 20);
	tb_val = (long)(last - a);
	tb_why = now_bad ? 2 : 4;
	if (!now_bad && last - a >= 20 * TC_DIV - 4 && last - a <= 20 * TC_DIV + 4) {
		use_mfp = 1;
		tb_why = 0;
	}
}

static void tb_check(void)
{
	int i;

	for (i = 0; i < 3; i++) {
		tb_check1();
		if (!use_mfp)
			return;
	}
}

static void tb_line(char *s, size_t n)
{
	static const char *const why[] = { "ok", "Timer-C-Modus", "TCDR-Wert", "R" A_ue "cksprung",
		"Z" A_ae "hlung/20 Ticks" };

	snprintf(s, n, "%s (MFP-Pr" A_ue "fung: %s, %ld)", use_mfp ? "MFP Timer C" : "_hz_200",
	         why[tb_why], tb_val);
}

/* ---- benchmark ---- */

/*
 * Method: every test runs NPASS passes; a pass is a time window of
 * WIN_TICKS _hz_200 ticks (2 s) that starts on a tick edge. The calls run
 * in blocks of tc->blk calls; the clock is read only between blocks. When
 * a block ends past the window, it counts pro rata over time: calls =
 * calls of the full blocks + blk * (end - block start) / (block end -
 * block start). Result per pass: calls per 2 s; per test the median,
 * minimum, maximum and the spread (max_us - min_us) / median_us.
 *
 * Varied parameters: per test a sequence of NSEQ entries (coordinates,
 * lengths) from xorshift32 (13, 17, 5) with the seed SEED ^ k * $9E3779B9
 * (k = test number, 1..). x alignment: "x16" every x a multiple of 16,
 * "x+n" x mod 16 = 1..15 in turn, "mix" x mod 16 = 0..15 in turn
 * (NSEQ = 240 is a multiple of 15 and 16, so each residue occurs equally
 * often). The sequence runs cyclically and restarts with every pass. The
 * numbers are the same on every machine; the coordinates depend on the
 * work area (i.e. the resolution).
 */
#define NPASS 3
#define WIN_TICKS 400                   /* 2 s */
#define WIN_US 2000000.0
#define BLK_VDI 16
#define COARSE 20                       /* fewer calls per window: coarse */
#define NSEQ 240
#define SEED 0x2545F491UL
#define SEED_MUL 0x9E3779B9UL

typedef void (*bench_fn)(int n);
typedef void (*setup_fn)(short arg);

static GRECT work;                      /* work area of the bench window */
static short txt_cw, txt_ch;
static short src_mem[32 * 2 * 8];       /* 32x32, up to 8 planes */
static short src_mono[32 * 2];
static short mfdb_scr[10], mfdb_mem[10], mfdb_mono[10];
static int fails;
static char fail_msg[80];

static short sq[NSEQ][9];               /* ptsin[0..7], [8] intin count */
static int sqi, cur_t;
static short sq_op, sq_np, sq_ni, blit_kind;
static unsigned long rs;

static unsigned long xs32(void)
{
	rs ^= rs << 13;
	rs ^= rs >> 17;
	rs ^= rs << 5;
	return rs;
}

static short rnd(short n)
{
	return n > 1 ? (short)(xs32() % (unsigned long)n) : 0;
}

static void seed_test(void)
{
	rs = SEED ^ ((unsigned long)(cur_t + 1) * SEED_MUL);
	if (rs == 0)
		rs = SEED;
}

static short mn(short a, short b) { return a < b ? a : b; }

/* x mod 16 of entry i: mode 0 aligned, 1 not aligned, 2 mixed */
static short res_of(short mode, int i)
{
	return mode == 0 ? 0 : mode == 1 ? (short)(1 + i % 15) : (short)(i % 16);
}

/* random x in lo..hi with x mod 16 = r */
static short xat(short lo, short hi, short r)
{
	short x0 = lo + ((r - lo) & 15);

	if (hi < x0)
		return x0;
	return x0 + 16 * rnd((short)((hi - x0) / 16 + 1));
}

static short yin(short lo, short hi)
{
	return hi > lo ? lo + rnd((short)(hi - lo + 1)) : lo;
}

/* store a pointer into two words (contrl[7..10], MFDB) */
static void set_ptr(short *w, const void *p)
{
	memcpy(w, &p, sizeof(p));
}

static void set_mfdb(short *m, void *addr, short planes)
{
	set_ptr(m, addr);
	m[2] = 32;
	m[3] = 32;
	m[4] = 2;
	m[5] = 0;
	m[6] = planes;
	m[7] = m[8] = m[9] = 0;
}

static void loop_op(int n, short op, short np, short ni)
{
	contrl[0] = op;
	contrl[1] = np;
	contrl[3] = ni;
	contrl[5] = 0;
	while (n-- > 0) {
		contrl[1] = np;
		contrl[6] = hA;
		vdi_trap();
	}
}

/* one call per sequence entry: ptsin from the entry, ni < 0: intin count too */
static void loop_sq(int n, short op, short np, short ni)
{
	const short *p;
	int k, m = np * 2;

	contrl[0] = op;
	contrl[3] = ni;
	contrl[5] = 0;
	while (n-- > 0) {
		p = sq[sqi];
		if (++sqi == NSEQ)
			sqi = 0;
		for (k = 0; k < m; k++)
			ptsin[k] = p[k];
		if (ni < 0)
			contrl[3] = p[8];
		contrl[1] = np;
		contrl[6] = hA;
		vdi_trap();
	}
}

static void b_extnd0(int n) { intin[0] = 0; loop_op(n, 102, 0, 1); }
static void b_extnd1(int n) { intin[0] = 1; loop_op(n, 102, 0, 1); }
static void b_vqt(int n) { loop_op(n, 38, 0, 0); }
static void b_vql(int n) { loop_op(n, 35, 0, 0); }
static void b_keys(int n) { loop_op(n, 128, 0, 0); }
static void b_lcol(int n) { intin[0] = 1; loop_op(n, 17, 0, 1); }
static void b_ltyp(int n) { intin[0] = 1; loop_op(n, 15, 0, 1); }
static void b_fcol(int n) { intin[0] = 1; loop_op(n, 25, 0, 1); }
static void b_wrmd(int n) { intin[0] = 1; loop_op(n, 32, 0, 1); }
static void b_seq(int n) { loop_sq(n, sq_op, sq_np, sq_ni); }

/* clipping of A to the work area */
static void s_work(short arg)
{
	(void)arg;
	st_clip(hA, 1, work.g_x, work.g_y, work.g_x + work.g_w - 1, work.g_y + work.g_h - 1);
}

/* v_pline, x mod 16 mixed; arg: 0 horizontal, 1 vertical, 2 diagonal,
   3 corner (3 points), 4 diagonal (3 points) */
static void s_pl(short arg)
{
	short wx = work.g_x, wy = work.g_y, W = work.g_w, H = work.g_h;
	short x, y, l, m, d, r, b;
	short *p;
	int i;

	s_work(0);
	seed_test();
	sq_op = 6;
	sq_np = arg >= 3 ? 3 : 2;
	sq_ni = 0;
	for (i = 0; i < NSEQ; i++) {
		p = sq[i];
		r = res_of(2, i);
		switch (arg) {
		case 0:
			l = 32 + rnd(mn(137, W - 47));
			x = xat(wx, wx + W - l, r);
			y = yin(wy, wy + H - 1);
			p[0] = x; p[1] = y; p[2] = x + l - 1; p[3] = y;
			break;
		case 1:
			l = 32 + rnd(mn(137, H - 32));
			x = xat(wx, wx + W - 1, r);
			y = yin(wy, wy + H - l);
			p[0] = x; p[1] = y; p[2] = x; p[3] = y + l - 1;
			break;
		case 2:
			l = 32 + rnd(mn(137, W - 47));
			d = mn(l * 7 / 10, H - 1);
			x = xat(wx, wx + W - l, r);
			y = yin(wy, wy + H - 1 - d);
			if (rnd(2)) {
				p[0] = x; p[1] = y; p[2] = x + l - 1; p[3] = y + d;
			} else {
				p[0] = x; p[1] = y + d; p[2] = x + l - 1; p[3] = y;
			}
			break;
		case 3:
			l = 32 + rnd(mn(69, H - 32));
			m = 32 + rnd(mn(69, W - 47));
			x = xat(wx, wx + W - m, r);
			y = yin(wy, wy + H - l);
			p[0] = x; p[1] = y + l - 1; p[2] = x; p[3] = y; p[4] = x + m - 1; p[5] = y;
			break;
		default:
			b = mn(100, mn(W - 16, H));
			x = xat(wx, wx + W - b, r);
			y = yin(wy, wy + H - b);
			p[0] = x;
			p[1] = y;
			p[2] = x + rnd(b);
			p[3] = y + rnd(b);
			p[4] = x + rnd(b);
			p[5] = y + rnd(b);
			break;
		}
	}
}

/* v_gtext; arg: font * 9 + alignment * 3 + clip (0 off, text inside the
   work area; 1 on, clip = work area; 2 on, an 80 px wide clip rectangle
   that cuts the text at both ends); 10..30 characters */
static void s_text(short arg)
{
	static const short ht[] = { 13, 6 }, cell[] = { 16, 8 };
	static const char s[] = "TT4X VDI benchmark 0123456789 ABCDEF";
	short f = arg / 9, a = (arg / 3) % 3, clip = arg % 3;
	short wx = work.g_x, wy = work.g_y, W = work.g_w, H = work.g_h;
	short cx = wx + W / 2 - 40, nmax = mn(30, (W - 32) / 8), x, n;
	short *p;
	int i;

	stp("vst_height", 12, hA, 0, ht[f]);
	txt_cw = ptsout[2];
	txt_ch = ptsout[3];
	if (a == 0 && clip == 0 && (txt_cw != 8 || txt_ch != cell[f])) {
		fails++;
		snprintf(fail_msg, sizeof(fail_msg), "vst_height %d: Zelle %dx%d statt 8x%d",
		         ht[f], txt_cw, txt_ch, cell[f]);
	}
	if (clip == 2)
		st_clip(hA, 1, cx, wy, cx + 79, wy + H - 1);
	else
		st_clip(hA, clip, wx, wy, wx + W - 1, wy + H - 1);
	for (i = 0; i < 32; i++)
		intin[i] = (unsigned char)s[i];
	seed_test();
	sq_op = 8;
	sq_np = 1;
	sq_ni = -1;
	for (i = 0; i < NSEQ; i++) {
		p = sq[i];
		if (clip < 2) {
			n = 10 + rnd(nmax - 9);
			x = xat(wx, wx + W - 8 * n, res_of(a, i));
		} else {
			x = xat(cx - 48, cx - 8, res_of(a, i));
			n = (cx + 88 - x + 7) / 8 + rnd(13);
		}
		p[0] = x;
		p[1] = yin(wy + 16, wy + H - 5);
		p[8] = n;
	}
}

/* blits 32x32; arg: kind * 3 + alignment; kind 0 vro_cpyfm screen to
   screen (source and destination x by the alignment), 1 vro_cpyfm memory
   to screen, 2 vrt_cpyfm 1 plane to screen, 3 vr_recfl */
static void s_blit(short arg)
{
	short wx = work.g_x, wy = work.g_y, W = work.g_w, H = work.g_h;
	short mode = arg % 3, x, y, sx, sy;
	short *p;
	int i;

	blit_kind = arg / 3;
	s_work(0);
	seed_test();
	sq_op = blit_kind == 2 ? 121 : blit_kind == 3 ? 114 : 109;
	sq_np = blit_kind == 3 ? 2 : 4;
	sq_ni = blit_kind == 2 ? 3 : blit_kind == 3 ? 0 : 1;
	for (i = 0; i < NSEQ; i++) {
		p = sq[i];
		sx = sy = 0;
		if (blit_kind == 0) {
			sx = xat(wx, wx + W - 32, res_of(mode, i * 7 + 3));
			sy = yin(wy, wy + H - 32);
		}
		x = xat(wx, wx + W - 32, res_of(mode, i));
		y = yin(wy, wy + H - 32);
		if (blit_kind == 3) {
			p[0] = x; p[1] = y; p[2] = x + 31; p[3] = y + 31;
		} else {
			p[0] = sx; p[1] = sy; p[2] = sx + 31; p[3] = sy + 31;
			p[4] = x; p[5] = y; p[6] = x + 31; p[7] = y + 31;
		}
	}
}

static void b_blit(int n)
{
	set_ptr(&contrl[7], blit_kind == 0 ? mfdb_scr : blit_kind == 1 ? mfdb_mem : mfdb_mono);
	set_ptr(&contrl[9], mfdb_scr);
	intin[0] = blit_kind == 2 ? 1 : 3;
	intin[1] = 1;
	intin[2] = 0;
	loop_sq(n, sq_op, sq_np, sq_ni);
}

/* window tests: the second window w2 over the bench window */
static GRECT w2r;
static GRECT dlr;                       /* dialog incl. outline */

static void s_w2(short arg)
{
	w2r.g_x = work.g_x + work.g_w / 8;
	w2r.g_y = work.g_y + work.g_h / 4;
	w2r.g_w = work.g_w / 2;
	w2r.g_h = work.g_h / 2;
	if (arg) {                      /* move test: w2 is open during it */
		wind_open(w2, w2r.g_x, w2r.g_y, w2r.g_w, w2r.g_h);
		drain();
	}
}
static void t_w2(short arg)
{
	if (arg) {
		wind_close(w2);
		drain();
	}
}
static void b_wopen(int n)
{
	while (n-- > 0) {
		wind_open(w2, w2r.g_x, w2r.g_y, w2r.g_w, w2r.g_h);
		drain();
		wind_close(w2);
		drain();
	}
}
static void b_wmove(int n)
{
	static short k;

	while (n-- > 0) {
		k ^= 32;
		wind_set(w2, WF_CURRXYWH, w2r.g_x + k, w2r.g_y + k / 2, w2r.g_w, w2r.g_h);
		drain();
	}
}

static void s_dlg(short arg)
{
	(void)arg;
	form_center(dlg, &dlr.g_x, &dlr.g_y, &dlr.g_w, &dlr.g_h);
}
static void b_objc(int n)
{
	while (n-- > 0)
		objc_draw(dlg, 0, 8, dlr.g_x, dlr.g_y, dlr.g_w, dlr.g_h);
}
static void b_fdial(int n)
{
	while (n-- > 0) {
		form_dial(FMD_START, 0, 0, 0, 0, dlr.g_x, dlr.g_y, dlr.g_w, dlr.g_h);
		objc_draw(dlg, 0, 8, dlr.g_x, dlr.g_y, dlr.g_w, dlr.g_h);
		form_dial(FMD_FINISH, 0, 0, 0, 0, dlr.g_x, dlr.g_y, dlr.g_w, dlr.g_h);
		drain();
	}
}

struct test {
	const char *group, *name;
	setup_fn setup, done;
	short arg;
	bench_fn fn;
	short blk;                      /* calls between two clock reads */
};

#define V BLK_VDI
static const struct test tests[] = {
	{ "VDI-Abfragen", "vq_extnd", s_work, 0, 0, b_extnd0, V },
	{ "VDI-Abfragen", "vq_extnd1", 0, 0, 0, b_extnd1, V },
	{ "VDI-Abfragen", "vqt_attributes", 0, 0, 0, b_vqt, V },
	{ "VDI-Abfragen", "vql_attributes", 0, 0, 0, b_vql, V },
	{ "VDI-Abfragen", "vq_key_s", 0, 0, 0, b_keys, V },
	{ "VDI-Attribute", "vsl_color", 0, 0, 0, b_lcol, V },
	{ "VDI-Attribute", "vsl_type", 0, 0, 0, b_ltyp, V },
	{ "VDI-Attribute", "vsf_color", 0, 0, 0, b_fcol, V },
	{ "VDI-Attribute", "vswr_mode", 0, 0, 0, b_wrmd, V },
	{ "Linien", "v_pline 2 horizontal", s_pl, 0, 0, b_seq, V },
	{ "Linien", "v_pline 2 vertical", s_pl, 0, 1, b_seq, V },
	{ "Linien", "v_pline 2 diagonal", s_pl, 0, 2, b_seq, V },
	{ "Linien", "v_pline 3 corner", s_pl, 0, 3, b_seq, V },
	{ "Linien", "v_pline 3 diagonal", s_pl, 0, 4, b_seq, V },
	{ "Text 8x16", "v_gtext 8x16 x16 noclip", s_text, 0, 0, b_seq, V },
	{ "Text 8x16", "v_gtext 8x16 x16 clipin", s_text, 0, 1, b_seq, V },
	{ "Text 8x16", "v_gtext 8x16 x16 clipcut", s_text, 0, 2, b_seq, V },
	{ "Text 8x16", "v_gtext 8x16 x+n noclip", s_text, 0, 3, b_seq, V },
	{ "Text 8x16", "v_gtext 8x16 x+n clipin", s_text, 0, 4, b_seq, V },
	{ "Text 8x16", "v_gtext 8x16 x+n clipcut", s_text, 0, 5, b_seq, V },
	{ "Text 8x16", "v_gtext 8x16 mix noclip", s_text, 0, 6, b_seq, V },
	{ "Text 8x16", "v_gtext 8x16 mix clipin", s_text, 0, 7, b_seq, V },
	{ "Text 8x16", "v_gtext 8x16 mix clipcut", s_text, 0, 8, b_seq, V },
	{ "Text 8x8", "v_gtext 8x8 x16 noclip", s_text, 0, 9, b_seq, V },
	{ "Text 8x8", "v_gtext 8x8 x16 clipin", s_text, 0, 10, b_seq, V },
	{ "Text 8x8", "v_gtext 8x8 x16 clipcut", s_text, 0, 11, b_seq, V },
	{ "Text 8x8", "v_gtext 8x8 x+n noclip", s_text, 0, 12, b_seq, V },
	{ "Text 8x8", "v_gtext 8x8 x+n clipin", s_text, 0, 13, b_seq, V },
	{ "Text 8x8", "v_gtext 8x8 x+n clipcut", s_text, 0, 14, b_seq, V },
	{ "Text 8x8", "v_gtext 8x8 mix noclip", s_text, 0, 15, b_seq, V },
	{ "Text 8x8", "v_gtext 8x8 mix clipin", s_text, 0, 16, b_seq, V },
	{ "Text 8x8", "v_gtext 8x8 mix clipcut", s_text, 0, 17, b_seq, V },
	{ "Blits", "vro_cpyfm 32x32 scr x16", s_blit, 0, 0, b_blit, V },
	{ "Blits", "vro_cpyfm 32x32 scr x+n", s_blit, 0, 1, b_blit, V },
	{ "Blits", "vro_cpyfm 32x32 scr mix", s_blit, 0, 2, b_blit, V },
	{ "Blits", "vro_cpyfm 32x32 mem x16", s_blit, 0, 3, b_blit, V },
	{ "Blits", "vro_cpyfm 32x32 mem x+n", s_blit, 0, 4, b_blit, V },
	{ "Blits", "vro_cpyfm 32x32 mem mix", s_blit, 0, 5, b_blit, V },
	{ "Blits", "vrt_cpyfm 32x32 x16", s_blit, 0, 6, b_blit, V },
	{ "Blits", "vrt_cpyfm 32x32 x+n", s_blit, 0, 7, b_blit, V },
	{ "Blits", "vrt_cpyfm 32x32 mix", s_blit, 0, 8, b_blit, V },
	{ "Blits", "vr_recfl 32x32 x16", s_blit, 0, 9, b_blit, V },
	{ "Blits", "vr_recfl 32x32 x+n", s_blit, 0, 10, b_blit, V },
	{ "Blits", "vr_recfl 32x32 mix", s_blit, 0, 11, b_blit, V },
	{ "Fenster/AES", "wind_open+close", s_w2, t_w2, 0, b_wopen, 1 },
	{ "Fenster/AES", "wind_set move", s_w2, t_w2, 1, b_wmove, 1 },
	{ "Fenster/AES", "objc_draw dialog", s_dlg, 0, 0, b_objc, 1 },
	{ "Fenster/AES", "form_dial+objc_draw", s_dlg, 0, 0, b_fdial, 1 },
};
#undef V
#define NTESTS (int)(sizeof(tests) / sizeof(tests[0]))

/* results: current run and baseline */
struct res {
	char name[32];
	long med100, min100, max100;    /* microseconds * 100 per call */
	long spr10;                     /* spread in percent * 10, -1 unknown */
	long calls10;                   /* median calls per window * 10, -1 unknown */
};
static struct res cur[NTESTS], base[80];
static int ncur, nbase, base_ver;
static int have_cur;
static char cur_date[24];
static unsigned long cur_self, cur_pix;
static int cur_calls, cur_fails, cur_mfp, cur_why;
static long cur_val;
static long cur_runtime;                /* seconds */
#define BH_MAX 24
static char base_hdr[BH_MAX][80], base_file[160];
static int nbase_hdr;

static char wb_title[80];

/* one pass: calls in the time window */
static double pass(const struct test *tc)
{
	unsigned long t0, dl, tb, t;
	long n = 0;
	int blk = tc->blk;

	sqi = 0;
	t0 = tick_edge();
	dl = t0 + (unsigned long)WIN_TICKS * TC_DIV;
	tb = t0;
	for (;;) {
		tc->fn(blk);
		t = tnow();
		if ((long)(t - dl) >= 0)
			break;
		n += blk;
		tb = t;
	}
	return (double)n + (double)blk * (double)(dl - tb) / (double)(t - tb);
}

static long us100(double calls)
{
	return (long)(WIN_US * 100.0 / calls + 0.5);
}

static void bench(int ti, struct res *r)
{
	const struct test *tc = &tests[ti];
	double c[NPASS], x, med_us;
	int p, i, j;

	for (p = 0; p < NPASS; p++) {
		snprintf(wb_title, sizeof(wb_title), " VDIBENCH %d/%d: %s (%d/%d) ", ti + 1, NTESTS,
		         tc->name, p + 1, NPASS);
		wind_set_str(wb, WF_NAME, wb_title);
		c[p] = pass(tc);
	}
	for (i = 1; i < NPASS; i++)
		for (j = i; j > 0 && c[j - 1] > c[j]; j--) {
			x = c[j];
			c[j] = c[j - 1];
			c[j - 1] = x;
		}
	strncpy(r->name, tc->name, sizeof(r->name) - 1);
	r->calls10 = (long)(c[NPASS / 2] * 10.0 + 0.5);
	r->med100 = us100(c[NPASS / 2]);
	r->min100 = us100(c[NPASS - 1]);
	r->max100 = us100(c[0]);
	med_us = WIN_US / c[NPASS / 2];
	r->spr10 = (long)((WIN_US / c[0] - WIN_US / c[NPASS - 1]) / med_us * 1000.0 + 0.5);
}

static void clear_work(void)
{
	clip_u(&work);
	fill_u(&work, 0);
	vs_clip(hU, 0, NULL);
}

static void text_results(void);
static void res_open(void);
static void res_close(void);

/* the whole test run */
static void run(void)
{
	GRECT o;
	short date, time;
	unsigned long rt0;
	int i;

	res_close();
	/* work area: 80 % of the screen, centred, x a multiple of 16 */
	work.g_w = scr_w * 4 / 5;
	work.g_h = scr_h * 4 / 5;
	work.g_x = ((scr_w - work.g_w) / 2) & ~15;
	work.g_y = (scr_h - work.g_h) / 2;
	wind_calc(WC_BORDER, NAME, work.g_x, work.g_y, work.g_w, work.g_h,
	          &o.g_x, &o.g_y, &o.g_w, &o.g_h);
	if (o.g_y < desk.g_y)
		o.g_y = desk.g_y;
	if (o.g_y + o.g_h > desk.g_y + desk.g_h)
		o.g_h = desk.g_y + desk.g_h - o.g_y;
	wb = wind_create(NAME, o.g_x, o.g_y, o.g_w, o.g_h);
	w2 = wind_create(NAME | MOVER, desk.g_x, desk.g_y, desk.g_w, desk.g_h);
	if (wb < 0 || w2 < 0) {
		if (wb >= 0)
			wind_delete(wb);
		if (w2 >= 0)
			wind_delete(w2);
		wb = w2 = -1;
		form_alert(1, "[3][Kein Fenster frei.][ OK ]");
		return;
	}
	strcpy(wb_title, " VDIBENCH: Selbsttest ");
	wind_set_str(wb, WF_NAME, wb_title);
	wind_set_str(w2, WF_NAME, " VDIBENCH 2 ");
	wind_open(wb, o.g_x, o.g_y, o.g_w, o.g_h);
	wind_get(wb, WF_WORKXYWH, &work.g_x, &work.g_y, &work.g_w, &work.g_h);
	wind_update(BEG_UPDATE);
	upd_held = 1;
	graf_mouse(M_OFF, NULL);
	mouse_off = 1;
	drain();
	clear_work();
	rt0 = hz200();

	if (!open_ab()) {
		close_ab();
		form_alert(1, "[3][Keine virtuelle Workstation.][ OK ]");
	} else {
		sx0 = work.g_x;
		sy0 = work.g_y;
		s_w = work.g_w < SELF_W ? work.g_w & ~15 : SELF_W;
		fails = 0;
		fail_msg[0] = 0;
		selftest();
		cur_self = crc_all;
		cur_pix = crc_pix;
		cur_calls = self_n;
		tb_check();
		cur_mfp = use_mfp;
		cur_why = tb_why;
		cur_val = tb_val;

		set_mfdb(mfdb_scr, 0, scr_planes);
		for (i = 0; i < (int)(sizeof(src_mem) / sizeof(src_mem[0])); i++)
			src_mem[i] = (short)(0x5a5a ^ (i * 0x0101));
		for (i = 0; i < 64; i++)
			src_mono[i] = (short)(i & 2 ? 0xf0f0 : 0x0f0f);
		set_mfdb(mfdb_mem, src_mem, scr_planes);
		set_mfdb(mfdb_mono, src_mono, 1);

		memset(cur, 0, sizeof(cur));
		for (i = 0; i < NTESTS; i++) {
			snprintf(wb_title, sizeof(wb_title), " VDIBENCH %d/%d: %s ", i + 1, NTESTS,
			         tests[i].name);
			wind_set_str(wb, WF_NAME, wb_title);
			clear_work();
			cur_t = i;
			if (tests[i].setup)
				tests[i].setup(tests[i].arg);
			bench(i, &cur[i]);
			if (tests[i].done)
				tests[i].done(tests[i].arg);
		}
		ncur = NTESTS;
		cur_fails = fails;
		have_cur = 1;
		cur_runtime = (long)((hz200() - rt0 + 100) / 200);
		date = Tgetdate();
		time = Tgettime();
		snprintf(cur_date, sizeof(cur_date), "%04d-%02d-%02d %02d:%02d:%02d",
		         1980 + ((date >> 9) & 0x7f), (date >> 5) & 15, date & 31,
		         (time >> 11) & 31, (time >> 5) & 63, (time & 31) * 2);
		close_ab();
	}
	graf_mouse(M_ON, NULL);
	mouse_off = 0;
	wind_update(END_UPDATE);
	upd_held = 0;
	wind_close(wb);
	wind_delete(wb);
	wind_delete(w2);
	wb = w2 = -1;
	if (have_cur) {
		text_results();
		res_open();
	}
}

/* ---- text windows (results / comparison, system info) ---- */

/*
 * Table layout after fbench by Francis C Bullen (MIT licence; layout only,
 * no code taken): inverse heading rows, bar column in the comparison.
 */
#define TX_MAX 140
#define TX_W 100
#define TB_COL 58                       /* bar column (characters) */
#define TB_LEN 20                       /* bar length in characters = 200 % */

enum { TL_TEXT, TL_HEAD, TL_BAR };
enum { BS_BETTER, BS_WORSE, BS_NOISE };

struct tline {
	char s[TX_W];
	unsigned char kind, style;
	short pct10;                    /* bar: percent * 10 */
};

struct twin {
	short h;
	GRECT wk;                       /* work area */
	int n, cols, top, left;
	char title[64];
	struct tline ln[TX_MAX];
};
static struct twin tw_res, tw_sys;     /* h = -1 when closed (main) */
static struct twin *tcur;               /* target of tx_add */

static struct twin *tw_of(short h)
{
	if (h < 0)
		return NULL;
	return h == tw_res.h ? &tw_res : h == tw_sys.h ? &tw_sys : NULL;
}

static struct tline *tx_vadd(unsigned char kind, const char *fmt, va_list ap)
{
	struct tline *l;
	int n;

	if (tcur->n >= TX_MAX)
		return NULL;
	l = &tcur->ln[tcur->n++];
	vsnprintf(l->s, TX_W, fmt, ap);
	l->kind = kind;
	l->style = 0;
	l->pct10 = 0;
	n = (int)strlen(l->s);
	if (kind == TL_BAR && n < TB_COL + TB_LEN + 1)
		n = TB_COL + TB_LEN + 1;
	if (n > tcur->cols)
		tcur->cols = n;
	return l;
}

static void tx_add(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	tx_vadd(TL_TEXT, fmt, ap);
	va_end(ap);
}

static void tx_head(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	tx_vadd(TL_HEAD, fmt, ap);
	va_end(ap);
}

static void tx_bar(short pct10, unsigned char style, const char *fmt, ...)
{
	va_list ap;
	struct tline *l;

	va_start(ap, fmt);
	l = tx_vadd(TL_BAR, fmt, ap);
	va_end(ap);
	if (l) {
		l->pct10 = pct10;
		l->style = style;
	}
}

static void tx_reset(struct twin *tw, const char *title)
{
	tcur = tw;
	tw->n = tw->cols = tw->top = tw->left = 0;
	snprintf(tw->title, sizeof(tw->title), " %s ", title);
}

static short tx_x(const struct twin *tw)
{
	return (tw->wk.g_x + 4 + 7) & ~7;       /* byte aligned: fast text */
}

/* bar of line l at text column 0 = x0 (100 % in the middle) */
static void bar_draw(short x0, short y, const struct tline *l)
{
	short bx = x0 + TB_COL * cell_w, full = TB_LEN * cell_w, len, p[4];
	long v = (long)l->pct10 * full / 2000;

	len = (short)(v < 1 ? 1 : v > full ? full : v);
	p[0] = bx;
	p[1] = y + 2;
	p[2] = bx + len - 1;
	p[3] = y + cell_h - 3;
	vswr_mode(hU, 1);
	vsf_perimeter(hU, 1);
	if (l->style == BS_NOISE) {
		vsf_interior(hU, 0);
		vsf_color(hU, 1);
	} else if (l->style == BS_BETTER) {
		vsf_interior(hU, 1);
		vsf_color(hU, scr_planes >= 2 ? 3 : 1);
	} else {
		vsf_interior(hU, 2);
		vsf_style(hU, 4);
		vsf_color(hU, scr_planes >= 2 ? 2 : 1);
	}
	v_bar(hU, p);
	/* 100 % mark */
	p[0] = p[2] = bx + full / 2;
	p[1] = y;
	p[3] = y + cell_h - 1;
	vsl_color(hU, 1);
	v_pline(hU, 2, p);
	vswr_mode(hU, 2);
}

static void text_draw(struct twin *tw, const GRECT *r)
{
	short d, i, y, x = tx_x(tw);
	const struct tline *l;
	GRECT b;

	clip_u(r);
	fill_u(r, 0);
	vswr_mode(hU, 2);
	vst_color(hU, 1);
	vst_alignment(hU, 0, 5, &d, &d);
	for (i = tw->top, y = tw->wk.g_y; i < tw->n && y < r->g_y + r->g_h; i++, y += cell_h) {
		if (y + cell_h <= r->g_y)
			continue;
		l = &tw->ln[i];
		if (l->kind == TL_HEAD) {
			b.g_x = tw->wk.g_x;
			b.g_y = y;
			b.g_w = tw->wk.g_w;
			b.g_h = cell_h;
			fill_u(&b, 1);
			vswr_mode(hU, 2);
			vst_color(hU, 0);
		}
		if ((int)strlen(l->s) > tw->left)
			v_gtext(hU, x, y, l->s + tw->left);
		if (l->kind == TL_HEAD)
			vst_color(hU, 1);
		else if (l->kind == TL_BAR)
			bar_draw(x - tw->left * cell_w, y, l);
	}
}

static int tx_rows(const struct twin *tw) { return tw->wk.g_h / cell_h; }
static int tx_vcols(const struct twin *tw) { return (tw->wk.g_w - 12) / cell_w; }

static void text_sliders(struct twin *tw)
{
	int r = tx_rows(tw), c = tx_vcols(tw);

	if (tw->top > tw->n - r)
		tw->top = tw->n - r;
	if (tw->top < 0)
		tw->top = 0;
	if (tw->left > tw->cols - c)
		tw->left = tw->cols - c;
	if (tw->left < 0)
		tw->left = 0;
	wind_set(tw->h, WF_VSLSIZE, tw->n > r ? (short)(1000L * r / tw->n) : 1000, 0, 0, 0);
	wind_set(tw->h, WF_VSLIDE, tw->n > r ? (short)(1000L * tw->top / (tw->n - r)) : 0, 0, 0, 0);
	wind_set(tw->h, WF_HSLSIZE, tw->cols > c ? (short)(1000L * c / tw->cols) : 1000, 0, 0, 0);
	wind_set(tw->h, WF_HSLIDE, tw->cols > c ? (short)(1000L * tw->left / (tw->cols - c)) : 0,
	         0, 0, 0);
}

#define WT_KIND (NAME | CLOSER | FULLER | MOVER | SIZER | UPARROW | DNARROW | VSLIDE | \
                 LFARROW | RTARROW | HSLIDE)

static void text_open(struct twin *tw)
{
	GRECT o, w;
	int sys = tw == &tw_sys;

	if (tw->h >= 0) {
		wind_set_str(tw->h, WF_NAME, tw->title);
		wind_set(tw->h, WF_TOP, 0, 0, 0, 0);
		text_sliders(tw);
		redraw(tw->h, &tw->wk);
		return;
	}
	/* results on the left (80 columns), system info on the right (46) */
	w.g_w = (sys ? 46 : 80) * cell_w + 12;
	w.g_h = desk.g_h * 3 / 4;
	wind_calc(WC_BORDER, WT_KIND, 0, 0, w.g_w, w.g_h, &o.g_x, &o.g_y, &o.g_w, &o.g_h);
	if (o.g_w > desk.g_w)
		o.g_w = desk.g_w;
	if (o.g_h > desk.g_h)
		o.g_h = desk.g_h;
	o.g_x = sys ? desk.g_x + desk.g_w - o.g_w : desk.g_x;
	o.g_y = desk.g_y + (desk.g_h - o.g_h) / 2;
	tw->h = wind_create(WT_KIND, desk.g_x, desk.g_y, desk.g_w, desk.g_h);
	if (tw->h < 0) {
		tw->h = -1;
		form_alert(1, "[3][Kein Fenster frei.][ OK ]");
		return;
	}
	wind_set_str(tw->h, WF_NAME, tw->title);
	wind_open(tw->h, o.g_x, o.g_y, o.g_w, o.g_h);
	wind_get(tw->h, WF_WORKXYWH, &tw->wk.g_x, &tw->wk.g_y, &tw->wk.g_w, &tw->wk.g_h);
	text_sliders(tw);
}

static void tw_close(struct twin *tw)
{
	if (tw->h >= 0) {
		wind_close(tw->h);
		wind_delete(tw->h);
		tw->h = -1;
	}
}

/*
 * Scroll by dr rows / dc columns. A vertical scroll of a window that is
 * fully visible (one rectangle = work area on the screen) moves the
 * visible rows with vro_cpyfm and draws only the rows that became
 * visible; otherwise the whole work area is redrawn.
 */
static void text_scroll(struct twin *tw, int dr, int dc)
{
	int ot = tw->top, ol = tw->left, d;
	GRECT r, n, vis, strip;
	short pxy[8], dy;
	MFDB scr;

	tw->top += dr;
	tw->left += dc;
	text_sliders(tw);
	d = tw->top - ot;
	if (tw->left != ol) {
		redraw(tw->h, &tw->wk);
		return;
	}
	if (d == 0)
		return;
	vis.g_x = 0;
	vis.g_y = 0;
	vis.g_w = scr_w;
	vis.g_h = scr_h;
	dy = (short)((d < 0 ? -d : d) * cell_h);
	wind_update(BEG_UPDATE);
	wind_get(tw->h, WF_FIRSTXYWH, &r.g_x, &r.g_y, &r.g_w, &r.g_h);
	wind_get(tw->h, WF_NEXTXYWH, &n.g_x, &n.g_y, &n.g_w, &n.g_h);
	if (!rc_inter(&tw->wk, &vis) || n.g_w > 0 || n.g_h > 0 || r.g_x != vis.g_x ||
	    r.g_y != vis.g_y || r.g_w != vis.g_w || r.g_h != vis.g_h ||
	    dy + cell_h >= vis.g_h) {
		wind_update(END_UPDATE);
		redraw(tw->h, &tw->wk);
		return;
	}
	memset(&scr, 0, sizeof(scr));
	graf_mouse(M_OFF, NULL);
	vs_clip(hU, 0, NULL);
	pxy[0] = pxy[4] = vis.g_x;
	pxy[2] = pxy[6] = vis.g_x + vis.g_w - 1;
	strip = vis;
	if (d > 0) {                    /* content moves up */
		pxy[1] = vis.g_y + dy;
		pxy[3] = vis.g_y + vis.g_h - 1;
		pxy[5] = vis.g_y;
		pxy[7] = vis.g_y + vis.g_h - 1 - dy;
		/* new rows plus the formerly partial last row */
		strip.g_y = vis.g_y + vis.g_h - dy - cell_h;
		strip.g_h = dy + cell_h;
	} else {                        /* content moves down */
		pxy[1] = vis.g_y;
		pxy[3] = vis.g_y + vis.g_h - 1 - dy;
		pxy[5] = vis.g_y + dy;
		pxy[7] = vis.g_y + vis.g_h - 1;
		strip.g_h = dy;
	}
	vro_cpyfm(hU, S_ONLY, pxy, &scr, &scr);
	text_draw(tw, &strip);
	vs_clip(hU, 0, NULL);
	graf_mouse(M_ON, NULL);
	wind_update(END_UPDATE);
}

static void res_open(void) { text_open(&tw_res); }
static void res_close(void) { tw_close(&tw_res); }

static void text_msg(struct twin *tw, const short *msg)
{
	GRECT r;

	switch (msg[0]) {
	case WM_TOPPED:
		wind_set(tw->h, WF_TOP, 0, 0, 0, 0);
		break;
	case WM_CLOSED:
		tw_close(tw);
		break;
	case WM_FULLED:
		wind_get(tw->h, WF_CURRXYWH, &r.g_x, &r.g_y, &r.g_w, &r.g_h);
		if (r.g_x == desk.g_x && r.g_y == desk.g_y && r.g_w == desk.g_w && r.g_h == desk.g_h)
			wind_get(tw->h, WF_PREVXYWH, &r.g_x, &r.g_y, &r.g_w, &r.g_h);
		else
			r = desk;
		wind_set(tw->h, WF_CURRXYWH, r.g_x, r.g_y, r.g_w, r.g_h);
		wind_get(tw->h, WF_WORKXYWH, &tw->wk.g_x, &tw->wk.g_y, &tw->wk.g_w, &tw->wk.g_h);
		text_sliders(tw);
		break;
	case WM_SIZED:
	case WM_MOVED:
		r = *(const GRECT *)&msg[4];
		if (r.g_w < 12 * cell_w)
			r.g_w = 12 * cell_w;
		if (r.g_h < 8 * cell_h)
			r.g_h = 8 * cell_h;
		wind_set(tw->h, WF_CURRXYWH, r.g_x, r.g_y, r.g_w, r.g_h);
		wind_get(tw->h, WF_WORKXYWH, &tw->wk.g_x, &tw->wk.g_y, &tw->wk.g_w, &tw->wk.g_h);
		text_sliders(tw);
		if (msg[0] == WM_SIZED)
			redraw(tw->h, &tw->wk);
		break;
	case WM_ARROWED:
		switch (msg[4]) {
		case WA_UPPAGE: text_scroll(tw, -tx_rows(tw), 0); break;
		case WA_DNPAGE: text_scroll(tw, tx_rows(tw), 0); break;
		case WA_UPLINE: text_scroll(tw, -1, 0); break;
		case WA_DNLINE: text_scroll(tw, 1, 0); break;
		case WA_LFPAGE: text_scroll(tw, 0, -tx_vcols(tw)); break;
		case WA_RTPAGE: text_scroll(tw, 0, tx_vcols(tw)); break;
		case WA_LFLINE: text_scroll(tw, 0, -1); break;
		case WA_RTLINE: text_scroll(tw, 0, 1); break;
		}
		break;
	case WM_VSLID:
		text_scroll(tw, (int)((long)msg[4] * (tw->n - tx_rows(tw)) / 1000) - tw->top, 0);
		break;
	case WM_HSLID:
		text_scroll(tw, 0, (int)((long)msg[4] * (tw->cols - tx_vcols(tw)) / 1000) - tw->left);
		break;
	}
}

/* ---- system description (About, system info, file header, results) ---- */

static void tos_line(char *s, size_t n)
{
	snprintf(s, n, "TOS $%04lX, AES $%04X", os_ver, (unsigned short)aes_global[0]);
}
static void scr_line(char *s, size_t n)
{
	snprintf(s, n, "%dx%d, %d %s, Getrez %d", scr_w, scr_h, scr_planes,
	         scr_planes == 1 ? "Ebene" : "Ebenen", Getrez());
}
static void tt4x_line(char *s, size_t n)
{
	if (has_tt4x)
		snprintf(s, n, "TT4X: ja, Features $%08lX", tt4x_feat);
	else
		snprintf(s, n, "TT4X: nein");
}
static void nvdi_line(char *s, size_t n)
{
	if (has_nvdi)
		snprintf(s, n, "NVDI: ja, Version %x.%02x", nvdi_ver >> 8, nvdi_ver & 0xff);
	else
		snprintf(s, n, "NVDI: nein");
}
static void cpu_line(char *s, size_t n)
{
	if (has_cpu)
		snprintf(s, n, "CPU 680%02lu, FPU %s", ck_cpu, fpu_name());
	else
		snprintf(s, n, "CPU ?, FPU %s", fpu_name());
}
static void self_line(char *s, size_t n)
{
	snprintf(s, n, "Selbsttest %08lX, Pixel %08lX, %d Aufrufe, %s", cur_self, cur_pix,
	         cur_calls, cur_fails ? "FEHLER" : "OK");
}
static const char *tb_name(int mfp)
{
	return mfp ? "MFP Timer C (26 " A_mu "s) + _hz_200" : "_hz_200 (5 ms)";
}
static void method_line(char *s, size_t n)
{
	snprintf(s, n, "%d Durchg" A_ae "nge je 2 s, Zeitbasis %s, Laufzeit %ld s", NPASS,
	         tb_name(cur_mfp), cur_runtime);
}

static void do_about(void)
{
	GRECT r;
	int i = 0;

	snprintf(ab_txt[i++], 40, "VDIBENCH %s (TT4X VDI00c)", VERSION);
	snprintf(ab_txt[i++], 40, "GEM-VDI-Benchmark mit Selbsttest");
	snprintf(ab_txt[i++], 40, "Build: %.30s", BUILD_INFO);
	ab_txt[i++][0] = 0;
	tos_line(ab_txt[i++], 40);
	snprintf(ab_txt[i++], 40, "Bild %dx%d, %d %s", scr_w, scr_h, scr_planes,
	         scr_planes == 1 ? "Ebene" : "Ebenen");
	tt4x_line(ab_txt[i++], 40);
	nvdi_line(ab_txt[i++], 40);
	cpu_line(ab_txt[i++], 40);
	snprintf(ab_txt[i++], 40, "_MCH %s%08lX", has_mch ? "$" : "-", ck_mch);
	snprintf(ab_txt[i++], 40, "_VDO %s%08lX", has_vdo ? "$" : "-", ck_vdo);
	about[AB_OK].ob_state = 0;
	form_center(about, &r.g_x, &r.g_y, &r.g_w, &r.g_h);
	form_dial(FMD_START, 0, 0, 0, 0, r.g_x, r.g_y, r.g_w, r.g_h);
	objc_draw(about, 0, 8, r.g_x, r.g_y, r.g_w, r.g_h);
	form_do(about, 0);
	form_dial(FMD_FINISH, 0, 0, 0, 0, r.g_x, r.g_y, r.g_w, r.g_h);
	about[AB_OK].ob_state = 0;
}

static const char *mch_name(void)
{
	switch (ck_mch >> 16) {
	case 0: return "ST";
	case 1: return (ck_mch & 0xffff) == 0x10 ? "Mega STE" : "STE";
	case 2: return "TT";
	case 3: return "Falcon";
	}
	return "?";
}

static void do_sysinfo(void)
{
	unsigned short gd = (unsigned short)Sversion();
	short a1, a2, a3, a4;
	int agi;

	tx_reset(&tw_sys, "VDIBENCH: Systeminfo");
	tx_head(" Maschine");
	if (has_mch)
		tx_add("_MCH        $%08lX (%s)", ck_mch, mch_name());
	else
		tx_add("_MCH        - (ST)");
	tx_add("CPU         %s%lu", has_cpu ? "680" : "?", has_cpu ? ck_cpu : 0UL);
	tx_add("FPU         %s ($%08lX)", fpu_name(), ck_fpu);
	tx_add("ST-RAM      %lu KB", st_ram >> 10);
	if (tt_ram)
		tx_add("TT-RAM      %lu KB", tt_ram >> 10);
	else
		tx_add("TT-RAM      keins");
	tx_add("");
	tx_head(" Betriebssystem");
	tx_add("TOS         $%04lX vom %02lx.%02lx.%04lx", os_ver, (os_date >> 16) & 0xff,
	       os_date >> 24, os_date & 0xffff);
	tx_add("GEMDOS      %x.%02x", gd & 0xff, gd >> 8);
	if (has_tt4x)
		tx_add("TT4X        ja, Features $%08lX", tt4x_feat);
	else
		tx_add("TT4X        nein");
	if (has_nvdi)
		tx_add("NVDI        ja, Version %x.%02x", nvdi_ver >> 8, nvdi_ver & 0xff);
	else
		tx_add("NVDI        nein");
	tx_add("");
	tx_head(" AES");
	tx_add("Version     $%04X", (unsigned short)aes_global[0]);
	tx_add("Anwendungen %d", aes_global[1]);
	tx_add("Zeichen     %dx%d, Box %dx%d", gl_wc, gl_hc, gl_wb, gl_hb);
	agi = aes_global[0] >= 0x0400 || appl_find("?AGI") >= 0;
	if (agi && appl_getinfo(AES_LARGEFONT, &a1, &a2, &a3, &a4))
		tx_add("Font gro" "\x9e" "   %d pt, ID %d", a1, a2);
	if (agi && appl_getinfo(AES_SMALLFONT, &a1, &a2, &a3, &a4))
		tx_add("Font klein  %d pt, ID %d", a1, a2);
	if (!agi)
		tx_add("appl_getinfo nicht vorhanden");
	tx_add("VDI-Fonts   %d", vdi_fonts);
	tx_add("");
	tx_head(" Display");
	tx_add("Aufl" A_oe "sung   %dx%d", scr_w, scr_h);
	tx_add("Planes      %d (%d Farben)", scr_planes, vdi_colors);
	tx_add("Getrez      %d", Getrez());
	tx_add("Pixel       %dx%d " A_mu "m", px_w, px_h);
	if (has_vdo)
		tx_add("_VDO        $%08lX", ck_vdo);
	tx_add("");
	tx_head(" Zeitbasis");
	tb_check();
	tb_line(line, sizeof(line));
	tx_add("%s", line);
	text_open(&tw_sys);
}

/* ---- results, comparison ---- */

static int find_base(const char *name)
{
	int j;

	for (j = 0; j < nbase && strcmp(base[j].name, name); j++)
		;
	return j < nbase && base[j].med100 > 0 ? j : -1;
}

/* operations per second * 10 from microseconds * 100 */
static void fmt_ops(char *s, size_t n, long u100)
{
	long v = u100 > 0 ? (long)(1e9 / (double)u100 + 0.5) : 0;

	snprintf(s, n, "%ld.%ld", v / 10, v % 10);
}

static void fmt_p10(char *s, size_t n, long p10)
{
	snprintf(s, n, "%ld.%ld%%", p10 / 10, p10 % 10);
}

static void head_lines(void)
{
	tos_line(line, sizeof(line));
	tx_add("%s", line);
	scr_line(line, sizeof(line));
	tx_add("Bildschirm %s", line);
	tt4x_line(line, sizeof(line));
	tx_add("%s", line);
	nvdi_line(line, sizeof(line));
	tx_add("%s", line);
	cpu_line(line, sizeof(line));
	tx_add("%s", line);
	self_line(line, sizeof(line));
	tx_add("%s", line);
	if (cur_fails)
		tx_add("Fehler: %s", fail_msg);
	method_line(line, sizeof(line));
	tx_add("%s", line);
}

static void text_results(void)
{
	int i, j;
	const char *g = "";
	char ops[16], rel[16], spr[16];

	tx_reset(&tw_res, "VDIBENCH: Ergebnisse");
	tx_add("VDIBENCH %s, Lauf %s", VERSION, cur_date);
	head_lines();
	tx_add("ops/s = Median, Relation = aktuell / Baseline, g = grob (< %d Aufrufe je 2 s)",
	       COARSE);
	tx_add("");
	tx_add("%-26s %10s %9s %9s", "Test", "ops/s", "Relation", "Streuung");
	for (i = 0; i < ncur; i++) {
		if (strcmp(g, tests[i].group)) {
			g = tests[i].group;
			tx_head(" %s", g);
		}
		fmt_ops(ops, sizeof(ops), cur[i].med100);
		j = find_base(cur[i].name);
		if (j >= 0)
			fmt_p10(rel, sizeof(rel), (long)(1000.0 * base[j].med100 / cur[i].med100 + 0.5));
		else
			strcpy(rel, "-");
		fmt_p10(spr, sizeof(spr), cur[i].spr10);
		tx_add("%-26s %10s %9s %9s %s", cur[i].name, ops, rel, spr,
		       cur[i].calls10 < COARSE * 10 ? "g" : "");
	}
}

static unsigned char bstyle(long p10, int noise)
{
	return noise ? BS_NOISE : p10 >= 1000 ? BS_BETTER : BS_WORSE;
}

static void text_compare(void)
{
	static const char *cat[16];
	double cl[16], sl = 0, r;
	int cm[16], ncat = 0, i, j, k, m = 0, noise;
	long p10, sp;
	char bo[16], co[16], pc[16];
	const char *g = "";

	tx_reset(&tw_res, "VDIBENCH: Vergleich mit Baseline");
	tx_add("Baseline %s", base_file);
	if (base_ver < 2)
		tx_add("  Format 1: nur Median-Vergleich, keine Streuung");
	for (i = 0; i < nbase_hdr; i++)
		if (!strncmp(base_hdr[i], "date:", 5) || !strncmp(base_hdr[i], "tos:", 4) ||
		    !strncmp(base_hdr[i], "screen:", 7) || !strncmp(base_hdr[i], "tt4x:", 5) ||
		    !strncmp(base_hdr[i], "nvdi:", 5) || !strncmp(base_hdr[i], "selftest:", 9) ||
		    !strncmp(base_hdr[i], "timebase:", 9))
			tx_add("  %s", base_hdr[i]);
	tx_add("Aktuell: Lauf %s", cur_date);
	tos_line(line, sizeof(line));
	tx_add("  %s", line);
	nvdi_line(line, sizeof(line));
	tx_add("  %s", line);
	self_line(line, sizeof(line));
	tx_add("  %s", line);
	method_line(line, sizeof(line));
	tx_add("  %s", line);
	tx_add("");
	tx_add("Baseline = 100 %%. Balken: voll = schneller, Raster = langsamer,");
	tx_add("Rahmen/~ = im Rauschen (" A_Ae "nderung < Streuung), g = grob");
	tx_add("%-26s %9s %9s %7s", "Test", "Baseline", "Aktuell", "Aktuell");
	tx_add("%-26s %9s %9s %7s", "", "ops/s", "ops/s", "%");
	for (i = 0; i < ncur; i++) {
		if (strcmp(g, tests[i].group)) {
			g = tests[i].group;
			tx_head(" %s", g);
			if (ncat < 16) {
				cat[ncat] = g;
				cl[ncat] = 0;
				cm[ncat++] = 0;
			}
		}
		fmt_ops(co, sizeof(co), cur[i].med100);
		j = find_base(cur[i].name);
		if (j < 0 || cur[i].med100 <= 0) {
			tx_add("%-26s %9s %9s  (fehlt)", cur[i].name, "-", co);
			continue;
		}
		r = (double)base[j].med100 / (double)cur[i].med100;
		sl += log(r);
		m++;
		if (ncat > 0) {
			cl[ncat - 1] += log(r);
			cm[ncat - 1]++;
		}
		p10 = (long)(r * 1000.0 + 0.5);
		sp = cur[i].spr10;
		if (base[j].spr10 > sp)
			sp = base[j].spr10;
		noise = base[j].spr10 >= 0 && labs(p10 - 1000) < sp;
		fmt_ops(bo, sizeof(bo), base[j].med100);
		fmt_p10(pc, sizeof(pc), p10);
		k = cur[i].calls10 < COARSE * 10 || (base[j].calls10 >= 0 && base[j].calls10 < COARSE * 10);
		tx_bar((short)(p10 > 32000 ? 32000 : p10), bstyle(p10, noise), "%-26s %9s %9s %7s %c%c",
		       cur[i].name, bo, co, pc, noise ? '~' : ' ', k ? 'g' : ' ');
	}
	tx_add("");
	tx_head(" Geometrisches Mittel");
	for (i = 0; i < ncat; i++) {
		if (cm[i] == 0)
			continue;
		p10 = (long)(exp(cl[i] / cm[i]) * 1000.0 + 0.5);
		fmt_p10(pc, sizeof(pc), p10);
		tx_bar((short)(p10 > 32000 ? 32000 : p10), bstyle(p10, 0), "%-26s %9s %9s %7s",
		       cat[i], "", "", pc);
	}
	if (m > 0) {
		p10 = (long)(exp(sl / m) * 1000.0 + 0.5);
		fmt_p10(pc, sizeof(pc), p10);
		snprintf(line, sizeof(line), "Gesamt (%d Tests)", m);
		tx_bar((short)(p10 > 32000 ? 32000 : p10), bstyle(p10, 0), "%-26s %9s %9s %7s",
		       line, "", "", pc);
	} else
		tx_add("keine gemeinsamen Tests");
}

/* ---- files ---- */

static char fs_path[200], fs_file[16] = "VDIBENCH.VBR";
static char fs_pdir[ON_PATHLEN];	/* folder of the program */
static char fbuf[16384];

static void fs_init(void)
{
	static char cmd[256], tail[256];

	cmd[0] = 0;
	shel_read(cmd, tail);
	cmd[sizeof(cmd) - 1] = 0;
	on_progdir(fs_pdir, "VDIBENCH", cmd);
	snprintf(fs_path, sizeof(fs_path), "%s*.VBR", fs_pdir);
}

/*
 * preset of the file selector for saving: the folder of the program,
 * if that cannot be written the root of the boot drive, with the first
 * free name; that name is created and deleted again (the test whether
 * the folder can be written). Without a free name or writable folder:
 * alert, folder of the program and an empty name.
 * fs_preset and saved_alert are noinline: do_save stays small enough to
 * be inlined in do_menu as in 3.0 (the test run there compiles nearly as
 * before; the test functions themselves are unchanged).
 */
static void __attribute__((noinline)) fs_preset(void)
{
	char dir[ON_PATHLEN], path[ON_PATHLEN];
	long fh = -1;
	int k;

	for (k = 0; k < 2; k++) {
		if (k == 0)
			strcpy(dir, fs_pdir);
		else {
			on_bootroot(dir);
			if (on_samedir(dir, fs_pdir))
				break;
		}
		fh = on_create(path, dir, "VDIBENCH.VBR");
		if (fh >= 0 || fh == ON_FULL)
			break;
	}
	if (fh >= 0) {
		Fclose((short)fh);
		Fdelete(path);
		snprintf(fs_path, sizeof(fs_path), "%s*.VBR", dir);
		strcpy(fs_file, strrchr(path, '\\') + 1);
		return;
	}
	fs_file[0] = 0;
	if (fh == ON_FULL) {
		snprintf(fs_path, sizeof(fs_path), "%s*.VBR", dir);
		form_alert(1, "[3][Kein freier Name: VDIBENCH.VBR|und VDIBEN01..99.VBR belegt.|"
		           "Bitte einen Namen w" A_ae "hlen.][ OK ]");
	} else {
		snprintf(fs_path, sizeof(fs_path), "%s*.VBR", fs_pdir);
		form_alert(1, "[3][Programmordner und|Bootlaufwerk nicht|beschreibbar.][ OK ]");
	}
}

/* alert with the full name of the file written, 30 characters per line */
static void __attribute__((noinline)) saved_alert(const char *name)
{
	char a[200];
	size_t l = strlen(name), n;
	int i;

	if (l > 120) {
		name += l - 117;
		l = 117;
		strcpy(a, "[1][Gespeichert:|...");
	} else
		strcpy(a, "[1][Gespeichert:|");
	for (i = 0; l; i++) {
		n = l > 30 ? 30 : l;
		if (i == 0 && a[strlen(a) - 1] == '.' && n > 27)
			n = 27;
		if (i)
			strcat(a, "|");
		strncat(a, name, n);
		name += n;
		l -= n;
	}
	strcat(a, "][ OK ]");
	form_alert(1, a);
}

/* file selector; full name into name, 0 on cancel */
static int fsel(const char *title, char *name, size_t n)
{
	short button = 0, ok;
	char *p;

	if (aes_global[0] >= 0x0140)
		ok = fsel_exinput(fs_path, fs_file, &button, title);
	else
		ok = fsel_input(fs_path, fs_file, &button);
	if (!ok || !button || !fs_file[0])
		return 0;
	strncpy(name, fs_path, n - 1);
	name[n - 1] = 0;
	p = strrchr(name, '\\');
	if (p)
		p[1] = 0;
	else
		name[0] = 0;
	strncat(name, fs_file, n - strlen(name) - 1);
	return 1;
}

static void fb_add(size_t *l, const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	vsnprintf(fbuf + *l, sizeof(fbuf) - *l, fmt, ap);
	va_end(ap);
	*l += strlen(fbuf + *l);
}

static void do_save(void)
{
	char name[220];
	size_t l = 0;
	long fh, rc;
	int i;

	if (!have_cur) {
		form_alert(1, "[1][Keine Ergebnisse im Speicher.|Erst \"Test starten\".][ OK ]");
		return;
	}
	fs_preset();
	if (!fsel("Ergebnisse speichern", name, sizeof(name)))
		return;
	if (!strchr(strrchr(name, '\\') ? strrchr(name, '\\') : name, '.'))
		strncat(name, ".VBR", sizeof(name) - strlen(name) - 1);
	fb_add(&l, "VDIBENCH results 2\r\n");
	fb_add(&l, "program: VDIBENCH %s (TT4X VDI00c), %s\r\n", VERSION, BUILD_INFO);
	fb_add(&l, "date: %s\r\n", cur_date);
	fb_add(&l, "tos: $%04lX\r\n", os_ver);
	fb_add(&l, "aes: $%04X\r\n", (unsigned short)aes_global[0]);
	fb_add(&l, "screen: %dx%d, %d planes, Getrez %d\r\n", scr_w, scr_h, scr_planes, Getrez());
	if (has_tt4x)
		fb_add(&l, "tt4x: yes, features $%08lX\r\n", tt4x_feat);
	else
		fb_add(&l, "tt4x: no\r\n");
	if (has_nvdi)
		fb_add(&l, "nvdi: yes, version %x.%02x\r\n", nvdi_ver >> 8, nvdi_ver & 0xff);
	else
		fb_add(&l, "nvdi: no\r\n");
	fb_add(&l, "cpu: %s%lu\r\n", has_cpu ? "_CPU " : "none ", ck_cpu);
	fb_add(&l, "fpu: %s$%08lX (%s)\r\n", has_fpu ? "_FPU " : "none ", ck_fpu, fpu_name());
	fb_add(&l, "mch: %s$%08lX\r\n", has_mch ? "_MCH " : "none ", ck_mch);
	fb_add(&l, "selftest: %08lX pixel=%08lX calls=%d result=%s\r\n", cur_self, cur_pix,
	       cur_calls, cur_fails ? "FAIL" : "OK");
	fb_add(&l, "method: %d passes per test, window %d ticks _hz_200 (2 s) from a tick edge, "
	       "clock read every %d calls (Fenster/AES: every call), last block pro rata, "
	       "coarse below %d calls\r\n", NPASS, WIN_TICKS, BLK_VDI, COARSE);
	fb_add(&l, "timebase: %s (check %d, %ld)\r\n", cur_mfp ?
	       "MFP timer C counter (1/38400 s) + _hz_200" : "_hz_200 (1/200 s)", cur_why, cur_val);
	fb_add(&l, "prng: xorshift32 (13,17,5), seed $%08lX, test k (1..%d): seed ^ k*$%08lX, "
	       "%d entries, cyclic, restarted per pass\r\n", SEED, NTESTS, SEED_MUL, NSEQ);
	fb_add(&l, "runtime: %ld s\r\n", cur_runtime);
	fb_add(&l, "# test;median_us;min_us;max_us;spread_pct;calls\r\n");
	fb_add(&l, "# calls = median calls per 2 s window\r\n");
	for (i = 0; i < ncur; i++)
		fb_add(&l, "%s;%ld.%02ld;%ld.%02ld;%ld.%02ld;%ld.%ld;%ld.%ld\r\n", cur[i].name,
		       cur[i].med100 / 100, cur[i].med100 % 100, cur[i].min100 / 100,
		       cur[i].min100 % 100, cur[i].max100 / 100, cur[i].max100 % 100,
		       cur[i].spr10 / 10, cur[i].spr10 % 10, cur[i].calls10 / 10, cur[i].calls10 % 10);
	graf_mouse(BUSYBEE, NULL);
	fh = Fcreate(name, 0);
	rc = -1;
	if (fh >= 0) {
		rc = Fwrite((short)fh, (long)l, fbuf);
		Fclose((short)fh);
	}
	graf_mouse(ARROW, NULL);
	if (rc != (long)l)
		form_alert(1, "[3][Datei nicht geschrieben.][ OK ]");
	else
		saved_alert(name);
}

/* decimal number up to ';' or the end, scaled by 10^dec: "12.3" (2) -> 1230 */
static long parse_fix(const char *s, int dec, int *ok)
{
	long v = 0;
	int f = -1, any = 0;

	for (; *s && *s != ';'; s++) {
		if (*s >= '0' && *s <= '9') {
			if (f < dec) {
				v = v * 10 + (*s - '0');
				any = 1;
				if (f >= 0)
					f++;
			}
		} else if (*s == '.' && f < 0)
			f = 0;
		else {
			*ok = 0;
			return 0;
		}
	}
	if (f < 0)
		f = 0;
	for (; f < dec; f++)
		v *= 10;
	*ok = any;
	return v;
}

/* next field after ';', NULL if none */
static const char *field(const char *s)
{
	s = strchr(s, ';');
	return s ? s + 1 : NULL;
}

static void do_load(void)
{
	char name[220], *p, *e, *s1;
	const char *f;
	long fh, len;
	int ok, ok2, first = 1;
	struct res *b;

	if (!fsel("Baseline laden", name, sizeof(name)))
		return;
	fh = Fopen(name, 0);
	if (fh < 0) {
		form_alert(1, "[3][Datei nicht gefunden.][ OK ]");
		return;
	}
	len = Fread((short)fh, (long)sizeof(fbuf) - 1, fbuf);
	Fclose((short)fh);
	if (len < 0)
		len = 0;
	fbuf[len] = 0;
	nbase = nbase_hdr = 0;
	for (p = fbuf; *p; p = e) {
		e = p + strcspn(p, "\r\n");
		if (*e)
			*e++ = 0;
		while (*e == '\r' || *e == '\n')
			e++;
		if (first) {
			first = 0;
			if (!strcmp(p, "VDIBENCH results 1"))
				base_ver = 1;
			else if (!strcmp(p, "VDIBENCH results 2"))
				base_ver = 2;
			else {
				form_alert(1, "[3][Keine VDIBENCH-Ergebnisdatei|(Version 1 oder 2).][ OK ]");
				nbase = nbase_hdr = 0;
				return;
			}
			continue;
		}
		if (*p == '#' || !*p)
			continue;
		s1 = strchr(p, ';');
		if (!s1) {
			if (strchr(p, ':') && nbase_hdr < BH_MAX)
				snprintf(base_hdr[nbase_hdr++], sizeof(base_hdr[0]), "%s", p);
			continue;
		}
		if (nbase >= (int)(sizeof(base) / sizeof(base[0])) || s1 - p >= (int)sizeof(base[0].name))
			continue;
		b = &base[nbase];
		memcpy(b->name, p, (size_t)(s1 - p));
		b->name[s1 - p] = 0;
		b->med100 = parse_fix(s1 + 1, 2, &ok);
		b->min100 = b->max100 = b->med100;
		b->spr10 = b->calls10 = -1;
		if (base_ver >= 2) {
			/* median;min;max;spread;calls */
			f = field(s1 + 1);
			if (f && (f = field(f)) != NULL && (f = field(f)) != NULL) {
				b->spr10 = parse_fix(f, 1, &ok2);
				if (!ok2)
					b->spr10 = -1;
				if ((f = field(f)) != NULL) {
					b->calls10 = parse_fix(f, 1, &ok2);
					if (!ok2)
						b->calls10 = -1;
				}
			}
		}
		if (ok)
			nbase++;
	}
	snprintf(base_file, sizeof(base_file), "%s (%d Tests, Format %d)", name, nbase, base_ver);
	if (nbase == 0)
		form_alert(1, "[3][Keine Testzeilen in der Datei.][ OK ]");
}

static void do_compare(void)
{
	if (nbase == 0) {
		form_alert(1, "[1][Keine Baseline geladen.|Erst \"Baseline laden...\".][ OK ]");
		return;
	}
	if (!have_cur) {
		form_alert(1, "[1][Keine Ergebnisse im Speicher.|Erst \"Test starten\".][ OK ]");
		return;
	}
	text_compare();
	text_open(&tw_res);
}

static void do_show(void)
{
	if (!have_cur) {
		form_alert(1, "[1][Keine Ergebnisse im Speicher.|Erst \"Test starten\".][ OK ]");
		return;
	}
	text_results();
	text_open(&tw_res);
}

/* ---- main ---- */

static int quit;

static void do_menu(short item)
{
	switch (item) {
	case MI_ABOUT: do_about(); break;
	case MI_RUN: run(); break;
	case MI_SAVE: do_save(); break;
	case MI_LOAD: do_load(); break;
	case MI_QUIT: quit = 1; break;
	case MI_SHOW: do_show(); break;
	case MI_CMP: do_compare(); break;
	case MI_SYS: do_sysinfo(); break;
	}
}

static void do_key(short key)
{
	struct twin *tw;
	short top, d;

	switch (key & 0xff) {
	case 0x14: do_menu(MI_RUN); return;      /* ^T */
	case 0x13: do_menu(MI_SAVE); return;     /* ^S */
	case 0x0f: do_menu(MI_LOAD); return;     /* ^O */
	case 0x11: do_menu(MI_QUIT); return;     /* ^Q */
	case 0x05: do_menu(MI_SHOW); return;     /* ^E */
	case 0x16: do_menu(MI_CMP); return;      /* ^V */
	case 0x09:                               /* ^I (not Tab) */
		if (((key >> 8) & 0xff) == 0x17) {
			do_menu(MI_SYS);
			return;
		}
		break;
	}
	wind_get(0, WF_TOP, &top, &d, &d, &d);
	tw = tw_of(top);
	if (!tw)
		return;
	switch ((key >> 8) & 0xff) {
	case 0x48: text_scroll(tw, -1, 0); break;       /* up */
	case 0x50: text_scroll(tw, 1, 0); break;        /* down */
	case 0x4b: text_scroll(tw, 0, -4); break;       /* left */
	case 0x4d: text_scroll(tw, 0, 4); break;        /* right */
	}
}

int main(void)
{
	short work_in[11], work_out[57], ext[57], attr[10], msg[8], key, d, ev;
	struct twin *tw;
	int i;

	tw_res.h = tw_sys.h = -1;
	appl_init();
	if (gl_apid < 0) {
		Cconws("VDIBENCH: needs the AES (start from the desktop)\r\n");
		return 1;
	}
	Supexec(do_sys);
	hphys = graf_handle(&gl_wc, &gl_hc, &gl_wb, &gl_hb);
	for (i = 0; i < 10; i++)
		work_in[i] = 1;
	work_in[10] = 2;
	hU = hphys;
	v_opnvwk(work_in, &hU, work_out);
	if (hU <= 0) {
		form_alert(1, "[3][VDIBENCH: keine virtuelle|Workstation.][ Ende ]");
		appl_exit();
		return 1;
	}
	scr_w = work_out[0] + 1;
	scr_h = work_out[1] + 1;
	px_w = work_out[3];
	px_h = work_out[4];
	vdi_fonts = work_out[10];
	vdi_colors = work_out[13];
	vq_extnd(hU, 1, ext);
	scr_planes = ext[4];
	vqt_attributes(hU, attr);
	cell_w = attr[8];
	cell_h = attr[9];
	wind_get(0, WF_WORKXYWH, &desk.g_x, &desk.g_y, &desk.g_w, &desk.g_h);
	fs_init();
	menu_build();
	about_build();
	dlg_build();
	menu_bar(menu, 1);
	graf_mouse(ARROW, NULL);

	while (!quit) {
		ev = evnt_multi(MU_MESAG | MU_KEYBD, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		                msg, 0L, &d, &d, &d, &d, &key, &d);
		if (ev & MU_KEYBD)
			do_key(key);
		if (ev & MU_MESAG) {
			if (msg[0] == MN_SELECTED) {
				menu_tnormal(menu, msg[3], 1);
				do_menu(msg[4]);
			} else if (msg[0] == WM_REDRAW)
				redraw(msg[3], (const GRECT *)&msg[4]);
			else if ((tw = tw_of(msg[3])) != NULL)
				text_msg(tw, msg);
		}
	}
	tw_close(&tw_res);
	tw_close(&tw_sys);
	menu_bar(menu, 0);
	v_clsvwk(hU);
	appl_exit();
	return 0;
}
