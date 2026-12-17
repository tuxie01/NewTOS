/*
 * hkprobe.c -- OS hooks installed by programs (TASK/BIOS15, ADR-031 in
 * docs/MEMORY.md).  A permanent probe of the tosdump tree like gcprobe.c and
 * pxprobe.c: it installs hooks and calls Mfpint/Xbtimer, which DUMPBIOS
 * refuses (tosdump/core/cases.c call_refusals), and writes a text log, no
 * record file.
 *
 * Same C source on both sides (m68k EmuTOS on Hatari, AArch64 NewTOS), mintlib
 * bindings as a ported TOS program calls them.  Built by `make -C tosdump
 * hkprobe-m68k` (HKPROBE.PRG) and `make -C tosdump hkprobe-newtos`
 * (HKPROBE.NAP, tosdump/build-hkprobe-newtos.sh); run by
 * tosdump/probes/run-hkprobe.sh, the oracle side through tools/hatari-oracle.sh
 * profile tt or falcontc.  Output: HKPROBE.LOG in the current directory,
 * written once at the end.
 *
 * Nothing it changes outlives it: every hook is put back, every MFP vector is
 * reinstalled with the value it already holds, timer C is reprogrammed with
 * EmuTOS' own setting (xbtimer(2, 0x50, 192, int_timerc), bios/mfp.c:208).
 *
 * Part M -- the return value of Mfpint and Xbtimer (both void in EmuTOS,
 * bios/mfp.c:114-120, :163-169: d0 is what the code leaves there; the trap
 * glue clears d0 and loads the function number first, bios/vectors.S:1323-1324).
 *   M01 the MFP interrupt mask registers IMRA ($FFFFFA13) and IMRB
 *       ($FFFFFA15), read in a Supexec callback (EmuTOS only: NewTOS has no
 *       MFP, the line says so)
 *   M02 Mfpint(5, timer C vector)       M03 Mfpint(0x15, the same) (num & 15)
 *   M04 Mfpint(12, RS-232 receive vector)
 *   M05 Xbtimer(2, 0x50, 192, timer C vector)
 *   M06 Xbtimer(4, 0x1234, 0, 0)        M07 Xbtimer(-1, 0x8001, 0, 0)
 *       (no timer: bios/mfp.c:165-166 returns at once)
 *   The vectors come from Setexc(0x40 + n, -1): on NewTOS the shadow, 0.
 * Part P -- prt_stat/prt_vec ($506/$50A), EmuTOS just_rts (bios/chardev.c:82-83):
 *   P01 both non-zero and equal          P02 a call through each returns
 * Part H -- hooks NewTOS does not call (the NewTOS log must show one warning
 * each, ADR-031; EmuTOS calls them):
 *   H01 hdv_mediach ($47E) hooked in super state around an Fopen, then put
 *       back: the number of calls
 *   H02 etv_timer hooked with Setexc(0x100) for 40 ticks of _hz_200, then put
 *       back: the number of calls
 *
 * ret=<low 32 bits> hi=<high 32 bits of the native return register>
 * (m68k: the sign extension of d0, what (long long)(long) gives).
 */
#include <osbind.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static char out[4096];
static int olen;

static void emit(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	if (olen < (int)sizeof(out) - 160)
		olen += vsnprintf(out + olen, sizeof(out) - olen, fmt, ap);
	va_end(ap);
}

static void ret(const char *id, const char *what, long r)
{
	long long v = (long long)r;

	emit("%s %s ret=%08lx hi=%08lx\r\n", id, what,
	     (unsigned long)(v & 0xFFFFFFFFLL),
	     (unsigned long)((unsigned long long)v >> 32));
}

#define CELL(a) (*(volatile uint32_t *)(uintptr_t)(a))

/* ---- callbacks ---------------------------------------------------------- */

#ifndef __NEWTOS__
static long imr_word(void)
{
	return (long)(*(volatile uint8_t *)0xFFFFFA13UL) << 8 |
	       *(volatile uint8_t *)0xFFFFFA15UL;
}
#endif

static long hz200(void)
{
	return (long)CELL(0x4BA);
}

static uint32_t prt_stat_v, prt_vec_v;

static long read_prt(void)
{
	prt_stat_v = CELL(0x506);
	prt_vec_v = CELL(0x50A);
	return 0;
}

static long call_prt(void)
{
	((void (*)(void))(uintptr_t)CELL(0x506))();
	((void (*)(void))(uintptr_t)CELL(0x50A))();
	return 0x12345678L;
}

static volatile long mediach_calls, timer_calls;

/* hdv_mediach: "not changed" for every drive (bios/blkdev.c:103's contract). */
static long hk_mediach(void)
{
	mediach_calls++;
	return 0;
}

/* etv_timer: called with the tick length on the stack; nothing to return. */
static long hk_timer(void)
{
	timer_calls++;
	return 0;
}

/* ---- the parts ---------------------------------------------------------- */

static void part_m(void)
{
	long vc = (long)Setexc(0x45, -1L);
	long vr = (long)Setexc(0x4C, -1L);

#ifdef __NEWTOS__
	emit("M01 imra/imrb n/a (no MFP)\r\n");
#else
	{
		long w = Supexec(imr_word);
		emit("M01 imra=%02lx imrb=%02lx\r\n", (w >> 8) & 0xFF, w & 0xFF);
	}
#endif
	ret("M02", "Mfpint(5,timerC)", trap_14_wwl((short)0x0D, (short)5, vc));
	ret("M03", "Mfpint(0x15,timerC)", trap_14_wwl((short)0x0D, (short)0x15, vc));
	ret("M04", "Mfpint(12,rs232rx)", trap_14_wwl((short)0x0D, (short)12, vr));
	ret("M05", "Xbtimer(2,0x50,192,timerC)",
	    trap_14_wwwwl((short)0x1F, (short)2, (short)0x50, (short)192, vc));
	ret("M06", "Xbtimer(4,0x1234,0,0)",
	    trap_14_wwwwl((short)0x1F, (short)4, (short)0x1234, (short)0, 0L));
	ret("M07", "Xbtimer(-1,0x8001,0,0)",
	    trap_14_wwwwl((short)0x1F, (short)-1, (short)0x8001, (short)0, 0L));
}

/*
 * Parts J and I (TASK/XBIOS16), run after Part M; described here and not in
 * the header so that no line above moves (docs cite them).  Like Part M they
 * leave nothing changed: every interrupt Jdisint switches off is switched on
 * again, the mouse gets the VDI's own Initmous call back.
 *
 * Part J -- the return value of Jdisint and Jenabint (TASK/XBIOS16; both void
 * in EmuTOS, bios/mfp.c:122-130 -> disable_mfp_interrupt / enable_mfp_interrupt
 * :39-72), one interrupt of IMRB and one of IMRA, the two Part M already
 * reprograms: 5 (timer C) and 12 (RS-232 receive buffer full).  Per interrupt
 * Jdisint(n), then Jenabint(n): IER and IMR are back as before.  After each
 * call the registers IERA ($FFFFFA07), IMRA ($FFFFFA13), IERB ($FFFFFA09) and
 * IMRB ($FFFFFA15), read in a Supexec callback (EmuTOS only, as M01).
 *   J01 the four registers before        J02 Jdisint(5)   J03 Jenabint(5)
 *   J04 Jdisint(12)                      J05 Jenabint(12)
 *   J06 the four registers after: equal to J01 (restored=1)
 * Part I -- the return value of Initmous (TASK/XBIOS16, TASK/XBIOS20; void,
 * bios/mouse.c:40-122).  The mouse vector kbdvecs.mousevec is read through
 * Kbdvbase() in a Supexec callback before and after every call and named
 * "saved" (the value before I02), "prt_stat" (equal to the $506 cell, EmuTOS'
 * just_rts, bios/chardev.c:82-83) or "other".  The parameter block "vdi" is
 * the one EmuTOS' VDI passes, {topmode 0, buttons 0, xparam 1, yparam 1}
 * (vdi/vdi_mouse.c:567-572, :605), so Initmous(1, vdi, saved) re-sends the
 * VDI's own IKBD sequence and puts the vector back: it is the restore.
 *   I01 the saved mousevec: nonzero, and its kind
 *   I02 Initmous(1, vdi, saved)          I03 Initmous(1, NULL, saved) (no IKBD byte)
 *   I04 Initmous(0, NULL, NULL), the disable the VDI's v_clswk issues
 *       (vdi/vdi_mouse.c:634); I04r the restore Initmous(1, vdi, saved)
 *   I05 Initmous(3, NULL, NULL), an invalid type (mouse.c:101-102, :119-121: no
 *       IKBD byte, mousevec = just_rts); I05r the restore Initmous(1, NULL, saved)
 *   The reset seen from a known start (owner decision 4 of 2026-12-17,
 *   TASK/XBIOS16): the start value of mousevec differs by design (EmuTOS' VDI
 *   installs its handler with Initmous at v_opnwk, vdi/vdi_mouse.c:605; the
 *   NewTOS VDI never calls Initmous, its slot starts as just_rts), so I01 and
 *   the labels of I04/I05 differ.  I06-I09 first install a marker handler of
 *   the probe's own (an empty function, called on EmuTOS only for a mouse
 *   packet while it is installed), then reset; their label checks "marker",
 *   then "just_rts" (= the $506 cell), then "saved":
 *   I06 Initmous(1, NULL, marker)       I07 Initmous(0, NULL, NULL)
 *   I08 Initmous(1, NULL, marker)       I09 Initmous(3, NULL, NULL)
 *   I09r the restore Initmous(1, vdi, saved) (re-enables the mouse after I07's
 *        0x12), labelled as I02-I05r
 */

#ifndef __NEWTOS__
static long ier_imr(void)
{
	return (long)(*(volatile uint8_t *)0xFFFFFA07UL) << 24 |
	       (long)(*(volatile uint8_t *)0xFFFFFA13UL) << 16 |
	       (long)(*(volatile uint8_t *)0xFFFFFA09UL) << 8 |
	       *(volatile uint8_t *)0xFFFFFA15UL;
}
#endif

static _KBDVECS *kbdv;
static uintptr_t mousevec_v, prt_stat_cell;

static long read_mousevec(void)
{
	mousevec_v = (uintptr_t)kbdv->mousevec;
	prt_stat_cell = (uintptr_t)CELL(0x506);
	return 0;
}

static void mfp_regs(const char *id, long *keep)
{
#ifdef __NEWTOS__
	(void)keep;
	emit("%s iera/imra/ierb/imrb n/a (no MFP)\r\n", id);
#else
	long w = Supexec(ier_imr);

	if (keep)
		*keep = w;
	emit("%s iera=%02lx imra=%02lx ierb=%02lx imrb=%02lx\r\n", id,
	     (w >> 24) & 0xFF, (w >> 16) & 0xFF, (w >> 8) & 0xFF, w & 0xFF);
#endif
}

static void part_j(void)
{
	long before = 0, after = 0;

	mfp_regs("J01", &before);
	ret("J02", "Jdisint(5)", trap_14_ww((short)0x1A, (short)5));
	mfp_regs("J02r", NULL);
	ret("J03", "Jenabint(5)", trap_14_ww((short)0x1B, (short)5));
	mfp_regs("J03r", NULL);
	ret("J04", "Jdisint(12)", trap_14_ww((short)0x1A, (short)12));
	mfp_regs("J04r", NULL);
	ret("J05", "Jenabint(12)", trap_14_ww((short)0x1B, (short)12));
	mfp_regs("J05r", &after);
#ifdef __NEWTOS__
	emit("J06 restored n/a (no MFP)\r\n");
#else
	emit("J06 restored=%d\r\n", before == after);
#endif
}

struct mparam {
	unsigned char topmode, buttons, xparam, yparam;
	short xmax, ymax, xinitial, yinitial;
};

static struct mparam vdi_mparam = { 0, 0, 1, 1, 0, 0, 0, 0 };
static uintptr_t mousevec_saved;

static const char *mousevec_kind(void)
{
	Supexec(read_mousevec);
	if (mousevec_v == mousevec_saved)
		return "saved";
	if (mousevec_v == prt_stat_cell)
		return "prt_stat";
	return "other";
}

static void initmous(const char *id, const char *what, short type,
		     struct mparam *param, uintptr_t vec)
{
	long r = trap_14_wwll((short)0x00, type, (long)(uintptr_t)param,
			      (long)vec);
	long long v = (long long)r;

	emit("%s %s ret=%08lx hi=%08lx mousevec=%s\r\n", id, what,
	     (unsigned long)(v & 0xFFFFFFFFLL),
	     (unsigned long)((unsigned long long)v >> 32), mousevec_kind());
}

static volatile long marker_calls;

/* The marker handler (I06-I09): never called on NewTOS (ADR-031); on EmuTOS
 * only for a mouse packet, from _int_acia with d0-d3/a0-a3 saved
 * (bios/aciavecs.S:249-260). */
static void hk_mousemarker(void)
{
	marker_calls++;
}

static const char *mousevec_kind_reset(void)
{
	Supexec(read_mousevec);
	if (mousevec_v == (uintptr_t)hk_mousemarker)
		return "marker";
	if (mousevec_v == prt_stat_cell)
		return "just_rts";
	if (mousevec_v == mousevec_saved)
		return "saved";
	return "other";
}

static void initmous_reset(const char *id, const char *what, short type,
			   uintptr_t vec)
{
	long r = trap_14_wwll((short)0x00, type, 0L, (long)vec);
	long long v = (long long)r;

	emit("%s %s ret=%08lx hi=%08lx mousevec=%s\r\n", id, what,
	     (unsigned long)(v & 0xFFFFFFFFLL),
	     (unsigned long)((unsigned long long)v >> 32), mousevec_kind_reset());
}

static void part_i(void)
{
	kbdv = (_KBDVECS *)Kbdvbase();
	Supexec(read_mousevec);
	mousevec_saved = mousevec_v;
	emit("I01 mousevec nonzero=%d prt_stat=%d\r\n", mousevec_saved != 0,
	     mousevec_saved == prt_stat_cell);
	initmous("I02", "Initmous(1,vdi,saved)", 1, &vdi_mparam, mousevec_saved);
	initmous("I03", "Initmous(1,NULL,saved)", 1, NULL, mousevec_saved);
	initmous("I04", "Initmous(0,NULL,NULL)", 0, NULL, 0);
	initmous("I04r", "Initmous(1,vdi,saved)", 1, &vdi_mparam, mousevec_saved);
	initmous("I05", "Initmous(3,NULL,NULL)", 3, NULL, 0);
	initmous("I05r", "Initmous(1,NULL,saved)", 1, NULL, mousevec_saved);
	initmous_reset("I06", "Initmous(1,NULL,marker)", 1, (uintptr_t)hk_mousemarker);
	initmous_reset("I07", "Initmous(0,NULL,NULL)", 0, 0);
	initmous_reset("I08", "Initmous(1,NULL,marker)", 1, (uintptr_t)hk_mousemarker);
	initmous_reset("I09", "Initmous(3,NULL,NULL)", 3, 0);
	initmous("I09r", "Initmous(1,vdi,saved)", 1, &vdi_mparam, mousevec_saved);
}

static void part_p(void)
{
	Supexec(read_prt);
	emit("P01 prt_stat nonzero=%d equal=%d\r\n",
	     prt_stat_v != 0, prt_stat_v == prt_vec_v);
	if (prt_stat_v != 0 && prt_vec_v != 0)
		ret("P02", "call prt_stat+prt_vec", Supexec(call_prt));
	else
		emit("P02 not called (a cell is 0)\r\n");
}

static void part_h(void)
{
	long stack, fh, old, t0, n;
	uint32_t saved;

	stack = Super(0L);
	saved = CELL(0x47E);
	CELL(0x47E) = (uint32_t)(uintptr_t)hk_mediach;
	fh = Fopen("C:\\HKPROBE.NOT", 0);
	if (fh >= 0)
		Fclose((short)fh);
	CELL(0x47E) = saved;
	Super(stack);
	emit("H01 hdv_mediach calls=%ld (Fopen %ld)\r\n", (long)mediach_calls, fh);

	old = (long)Setexc(0x100, (long)hk_timer);
	t0 = Supexec(hz200);
	for (n = 0; n < 2000000L && (unsigned long)(Supexec(hz200) - t0) < 40UL; n++)
		;
	Setexc(0x100, old);
	emit("H02 etv_timer calls=%ld over %lu ticks\r\n", (long)timer_calls,
	     (unsigned long)(Supexec(hz200) - t0));
}

int main(void)
{
	long fh;

	emit("HKPROBE TASK/BIOS15\r\n");
	part_m();
	part_j();
	part_i();
	part_p();
	part_h();
	emit("end\r\n");
	fh = Fcreate("HKPROBE.LOG", 0);
	if (fh < 0)
		return 1;
	Fwrite((short)fh, (long)olen, out);
	Fclose((short)fh);
	return 0;
}
