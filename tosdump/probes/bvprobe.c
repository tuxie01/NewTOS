/*
 * bvprobe.c -- the character-device tables bconstat_vec, bconin_vec,
 * bcostat_vec, bconout_vec ($51E-$59D) that TASK/BIOS22 serves as EmuTOS does
 * (docs/api/bios/_bcon-vec-contract.md, section 12, cases B01-B14).  A
 * permanent probe of the tosdump tree like svprobe.c: it patches page-0 cells
 * with its own routines, which DUMPBIOS does not do, and writes a text log,
 * no record file.
 *
 * Same C source on both sides (m68k EmuTOS on Hatari, AArch64 NewTOS), mintlib
 * bindings as a ported TOS program calls them, the VDI of B14 through the ABI
 * backends (abi/m68k_trap.c, abi/newtos_svc.c).  Built by `make -C tosdump
 * bvprobe-m68k` (BVPROBE.PRG) and `make -C tosdump bvprobe-newtos`
 * (BVPROBE.NAP, tosdump/build-bvprobe-newtos.sh); run by
 * tosdump/probes/run-bvprobe.sh.  Output: BVPROBE.LOG in the current
 * directory, written once at the end.
 *
 * Every cell lies at an address 2 mod 4; all reads and writes of page 0 run
 * in a Supexec callback.  Cell values are printed as equality classes, never
 * as numbers: ROM and stub addresses differ by design.  Every patch is put
 * back before the next case.
 *
 * The routine prologue is the one per-side difference (contract section 12):
 * EmuTOS calls a Bconout cell through protect_ww, the two WORDs pushed as one
 * LONG (`handle` at 4(sp), `what` at 6(sp), util/miscasm.S:238-250), the
 * other three through protect_v with no argument; NewTOS passes `handle` and
 * `what` in x0/x1 (AAPCS64).
 *
 *   B01 the 32 cells: non-zero, and for each cell the first cell that holds
 *       the same value (the equality classes of contract 9.1)
 *   B02 bconout[5] -> R returning 7; Bconout(5,'A'): R once with (5,0x41), 7
 *   B03 as B02, R chains to the old cell value: raw-console output, result 1
 *   B04 bconout[2] -> R chaining; Cconws("ab"), Cconout('c'): (2,a)(2,b)(2,c)
 *   B05 as B04, Cconout(0x0164): what = 0x0164, unmasked
 *   B06 bconout[0] -> R returning 1: Fwrite(-3,"abc",3) = 3, three calls;
 *       R returning 0: Fwrite(-3,"abc",3) = 0, one call
 *   B07 bcostat[0] -> S returning 5: Bcostat(0), Cprnos();
 *       bconstat[2] -> S returning -1: Bconstat(2), Cconis()
 *   B08 bconstat[6] -> S; Bconstat(6): S not called (Bconmap handle)
 *   B09 bconout[5] -> R recursing through Bconout(5, what+1) up to 'D',
 *       then chaining: four calls 'A'..'D'
 *   B09b NewTOS only: a child recursing without end ends with Pterm(-998)
 *   B10 bconout[5] -> R writing _fverify ($444) with its own value; then
 *       Super(1L) in the caller: 0 (the super state of R is gone)
 *   B11 bconout[5] -> R returning 0x80000001: the result's low 32 bits
 *   B12 bconout[5] -> R; a child (this program, tail "CHILD") calls
 *       Bconout(5,'B'): EmuTOS calls R (one table), NewTOS does not
 *       (the patch is in the parent's own page 0; docs/DEVIATIONS.md)
 *   B13 bconout[3] -> R; Midiws(0,"x"): R not called (midi.c:104-110)
 *   B14 bconout[2] -> R chaining; v_exit_cur on a virtual workstation:
 *       EmuTOS calls R for ESC H ESC f ESC E, NewTOS does not and logs one
 *       "[hook] warning" for bconout_vec (class K)
 */
#include <osbind.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "abi.h"

static char out[6144];
static int olen;

static void emit(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	if (olen < (int)sizeof(out) - 200)
		olen += vsnprintf(out + olen, sizeof(out) - olen, fmt, ap);
	va_end(ap);
}

#define CELL(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define CELLW(a) (*(volatile int16_t *)(uintptr_t)(a))

/* The four tables (references/emutos/tosvars.ld:101-104). */
#define BCONSTAT_VEC 0x51EUL
#define BCONIN_VEC 0x53EUL
#define BCOSTAT_VEC 0x55EUL
#define BCONOUT_VEC 0x57EUL
#define SLOT(t, n) ((t) + 4UL * (n))

#ifdef __NEWTOS__
#define SELF "C:\\BVPROBE.NAP"
#else
#define SELF "C:\\BVPROBE.PRG"
#endif

/* ---- the routines a cell is patched with --------------------------------- */

#define NLOG 16
static volatile long log_n;
static volatile long log_dev[NLOG];
static volatile long log_what[NLOG];
static volatile long r_ret;		/* what R and S return */
static volatile int r_mode;
static volatile uint32_t old;		/* the cell's value before the patch */

enum { M_RET, M_CHAIN, M_RECURSE, M_DEEP, M_FVERIFY };

static void log_call(long dev, long what)
{
	long n = log_n;

	if (n < NLOG) {
		log_dev[n] = dev;
		log_what[n] = what;
	}
	log_n = n + 1;
}

static long call_old(long dev, long what)
{
#ifdef __NEWTOS__
	return ((long (*)(long, long))(uintptr_t)old)(dev, what);
#else
	return ((long (*)(long))(uintptr_t)old)((dev << 16) | (what & 0xFFFF));
#endif
}

/* A Bconout cell. */
#ifdef __NEWTOS__
static long R(long dev, long what)
{
#else
static long R(long packed)
{
	long dev = (packed >> 16) & 0xFFFF, what = packed & 0xFFFF;
#endif
	log_call(dev, what);
	switch (r_mode) {
	case M_CHAIN:
		return call_old(dev, what);
	case M_RECURSE:
		if (what < 'A' + 3)
			Bconout(5, (short)(what + 1));
		return call_old(dev, what);
	case M_DEEP:
		Bconout(5, (short)(what + 1));
		return 0;
	case M_FVERIFY:
		CELLW(0x444) = CELLW(0x444);
		return r_ret;
	default:
		return r_ret;
	}
}

/* A Bconstat / Bconin / Bcostat cell. */
static long S(void)
{
	log_call(-1, -1);
	return r_ret;
}

/* ---- Supexec callbacks ----------------------------------------------------- */

static volatile uint32_t p_addr, p_new;
static uint32_t cells[32];

static long do_patch(void)
{
	old = CELL(p_addr);
	CELL(p_addr) = p_new;
	return 0;
}

static long do_restore(void)
{
	CELL(p_addr) = old;
	return 0;
}

static long rd_cells(void)
{
	int i;

	for (i = 0; i < 32; i++)
		cells[i] = CELL(BCONSTAT_VEC + 4UL * i);
	return 0;
}

static void patch(unsigned long addr, uint32_t fn, int mode, long ret)
{
	log_n = 0;
	r_mode = mode;
	r_ret = ret;
	p_addr = (uint32_t)addr;
	p_new = fn;
	Supexec(do_patch);
}

static void unpatch(void)
{
	Supexec(do_restore);
}

#define FN(f) ((uint32_t)(uintptr_t)(f))

static void emit_log(const char *id, long result)
{
	long i, n = log_n;

	emit("%s calls=%ld result=%ld", id, n, result);
	for (i = 0; i < n && i < NLOG; i++)
		emit(" (%ld,0x%lx)", log_dev[i], log_what[i] & 0xFFFFL);
	emit("\r\n");
}

/* ---- B14: v_exit_cur through the VDI --------------------------------------- */

static int16_t contrl[16], intin[16], ptsin[16], intout[64], ptsout[16];
static int16_t aes_control[5], aes_global[15], aes_int_in[16], aes_int_out[8];
static void *aes_addr_in[2], *aes_addr_out[2];

static int16_t aes(int16_t op, int16_t nin, int16_t nout, int16_t nain)
{
	aes_control[0] = op;
	aes_control[1] = nin;
	aes_control[2] = nout;
	aes_control[3] = nain;
	aes_control[4] = 0;
	td_abi_aes(aes_control, aes_global, aes_int_in, aes_int_out, aes_addr_in, aes_addr_out);
	return aes_int_out[0];
}

static void vdi(int16_t op, int16_t sub, int16_t nint, int16_t h)
{
	memset(contrl, 0, sizeof contrl);
	contrl[0] = op;
	contrl[3] = nint;
	contrl[5] = sub;
	contrl[6] = h;
	td_abi_vdi(contrl, intin, ptsin, intout, ptsout);
}

static void case_b14(void)
{
	int16_t h;
	int i;

	if (aes(10, 0, 1, 0) < 0) {			/* appl_init */
		emit("B14 not run (appl_init)\r\n");
		return;
	}
	h = aes(77, 0, 5, 0);				/* graf_handle */
	for (i = 0; i < 10; i++)
		intin[i] = 1;
	intin[10] = 2;
	vdi(100, 0, 11, h);				/* v_opnvwk */
	h = contrl[6];
	if (h <= 0) {
		emit("B14 not run (v_opnvwk)\r\n");
		aes(19, 0, 1, 0);
		return;
	}
	patch(SLOT(BCONOUT_VEC, 2), FN(R), M_CHAIN, 0);
	vdi(5, 2, 0, h);				/* v_exit_cur */
	unpatch();
	emit_log("B14", 0);
	vdi(5, 3, 0, h);				/* v_enter_cur */
	vdi(101, 0, 0, h);				/* v_clsvwk */
	aes(19, 0, 1, 0);				/* appl_exit */
}

/* ---- the cases ------------------------------------------------------------- */

static char ab[] = "ab", abc[] = "abc", x1[] = "x";

static void case_b01(void)
{
	int i, j, nonzero = 0;

	Supexec(rd_cells);
	for (i = 0; i < 32; i++)
		if (cells[i] != 0)
			nonzero++;
	emit("B01 nonzero=%d eq=", nonzero);
	for (i = 0; i < 32; i++) {
		for (j = 0; j < i && cells[j] != cells[i]; j++)
			;
		emit("%s%d", i % 8 == 0 ? (i ? " | " : "") : " ", j);
	}
	emit("\r\n");
}

static void cases(void)
{
	long r1, r2;

	/* B02 */
	patch(SLOT(BCONOUT_VEC, 5), FN(R), M_RET, 7);
	r1 = Bconout(5, 'A');
	unpatch();
	emit_log("B02", r1);

	/* B03 */
	patch(SLOT(BCONOUT_VEC, 5), FN(R), M_CHAIN, 0);
	r1 = Bconout(5, 'A');
	unpatch();
	emit_log("B03", r1);

	/* B04 */
	/* The results of Cconws and Cconout are not compared (mintlib's
	 * Cconout is void; EmuTOS' xconws is void): only the routine's calls. */
	patch(SLOT(BCONOUT_VEC, 2), FN(R), M_CHAIN, 0);
	Cconws(ab);
	Cconout('c');
	unpatch();
	emit_log("B04", 0);

	/* B05 */
	patch(SLOT(BCONOUT_VEC, 2), FN(R), M_CHAIN, 0);
	Cconout(0x0164);
	unpatch();
	emit_log("B05", 0);

	/* B06 */
	patch(SLOT(BCONOUT_VEC, 0), FN(R), M_RET, 1);
	r1 = Fwrite(-3, 3L, abc);
	unpatch();
	emit_log("B06a", r1);
	patch(SLOT(BCONOUT_VEC, 0), FN(R), M_RET, 0);
	r1 = Fwrite(-3, 3L, abc);
	unpatch();
	emit_log("B06b", r1);

	/* B07 */
	patch(SLOT(BCOSTAT_VEC, 0), FN(S), M_RET, 5);
	r1 = Bcostat(0);
	r2 = Cprnos();
	unpatch();
	emit_log("B07a", r1);
	emit("B07a cprnos=%ld\r\n", r2);
	patch(SLOT(BCONSTAT_VEC, 2), FN(S), M_RET, -1);
	r1 = Bconstat(2);
	r2 = Cconis();
	unpatch();
	emit_log("B07b", r1);
	emit("B07b cconis=%ld\r\n", r2);

	/* B08 */
	patch(SLOT(BCONSTAT_VEC, 6), FN(S), M_RET, 9);
	r1 = Bconstat(6);
	unpatch();
	emit_log("B08", r1);

	/* B09 */
	patch(SLOT(BCONOUT_VEC, 5), FN(R), M_RECURSE, 0);
	r1 = Bconout(5, 'A');
	unpatch();
	emit_log("B09", r1);

#ifdef __NEWTOS__
	/* B09b */
	r1 = Pexec(0, SELF, "\004DEEP", 0L);
	emit("B09b child rc=%ld\r\n", r1);
#else
	emit("B09b n/a (EmuTOS has no nesting bound)\r\n");
#endif

	/* B10 */
	patch(SLOT(BCONOUT_VEC, 5), FN(R), M_FVERIFY, 1);
	r1 = Bconout(5, 'A');
	unpatch();
	r2 = Super(1L);
	emit_log("B10", r1);
	emit("B10 super1=%ld\r\n", r2);

	/* B11 */
	patch(SLOT(BCONOUT_VEC, 5), FN(R), M_RET, (long)0x80000001UL);
	r1 = Bconout(5, 'A');
	unpatch();
	emit("B11 calls=%ld low32=%08lx neg=%d\r\n", (long)log_n,
	     (unsigned long)r1 & 0xFFFFFFFFUL, r1 < 0);

	/* B12 */
	patch(SLOT(BCONOUT_VEC, 5), FN(R), M_RET, 1);
	r1 = Pexec(0, SELF, "\005CHILD", 0L);
	unpatch();
	emit_log("B12", r1);

	/* B13 */
	patch(SLOT(BCONOUT_VEC, 3), FN(R), M_RET, 1);
	Midiws(0, x1);
	unpatch();
	emit_log("B13", 0);
}

int main(int argc, char **argv)
{
	long fh;

	if (argc > 1 && strcmp(argv[1], "CHILD") == 0) {
		Bconout(5, 'B');
		return 0;
	}
	if (argc > 1 && strcmp(argv[1], "DEEP") == 0) {
		patch(SLOT(BCONOUT_VEC, 5), FN(R), M_DEEP, 0);
		Bconout(5, 'A');
		unpatch();
		return 0;
	}
	emit("BVPROBE TASK/BIOS22\r\n");
	case_b01();
	cases();
	case_b14();
	emit("end\r\n");
	fh = Fcreate("BVPROBE.LOG", 0);
	if (fh < 0)
		return 1;
	Fwrite((short)fh, (long)olen, out);
	Fclose((short)fh);
	return 0;
}
