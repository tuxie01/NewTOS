/*
 * psprobe.c -- the YM2149 PSG calls Giaccess (0x1C), Offgibit (0x1D),
 * Ongibit (0x1E) and Dosound (0x20) on the oracle and on NewTOS (TASK/SND06,
 * docs/api/xbios/_psg-group.md section 9, STOP-1).  A permanent probe of the
 * tosdump tree like snprobe.c: round-1 call tables refuse every PSG write,
 * Ongibit/Offgibit and Dosound scripts, and no table can wait in 50 Hz
 * steps.  It writes a text log, no record file.
 *
 * Same C source on both sides (m68k EmuTOS on Hatari, AArch64 NewTOS), the
 * mintlib bindings (<osbind.h>) as a ported program calls them.  Built by
 * `make -C tosdump psprobe-m68k` (PSPROBE.PRG) and `make -C tosdump
 * psprobe-newtos` (PSPROBE.NAP, tosdump/build-psprobe-newtos.sh); run by
 * tosdump/probes/run-psprobe.sh.  Output: PSPROBE.LOG in the current
 * directory, written once at the end.
 *
 * THE ORACLE IS HATARI'S PSG MODEL, NOT SILICON.  What parts A-C measure
 * beyond EmuTOS' code (reset values, read-back masks) is Hatari 2.6.1's
 * YM2149 emulation; a real chip may differ.
 *
 * Every value is printed as the low 16 bits of the mintlib binding's
 * return (Giaccess is cast to short there), so a sign-extended byte shows
 * as ffxx.  Pointers are printed as classes, never as numbers (the ROM and
 * the kernel tables lie at different addresses by design): null, +<offset>
 * inside the probe's script, nonnull elsewhere.  Times are 50 Hz steps
 * counted from the first change a trace sees (_hz_200 / 4, $4BA read in a
 * Supexec callback); a sample is taken only when _hz_200 did not move during
 * it, so it never straddles a step.
 *
 * Part A -- boot: Giaccess(0, r) for r = 0..15, Dosound(-1).
 * Part B -- for r in 0..13, 15: Giaccess(v, r|0x80) for v = ff, 55, aa, 00,
 *   the write's return and a later read; then the register is restored.
 * Part C -- forms: the high byte of data and bits 4..6 of reg.
 * Part D -- port A: Ongibit/Offgibit on bit 6 (GPO) and no-op masks.
 * Part E -- the bell: Bconout(2, 7) with conterm bit 2 set and clear; the
 *   pointer right after, the image 3 steps later; a running script cut off.
 * Part F -- scripts in the probe's own memory: delays, the 0x80/0x81 ramp
 *   (8-bit wrap, an unreachable end), register numbers 16..0x7F, the mixer
 *   mask, Dosound(NULL / -2 / 0x80000000), a table edited after the call.
 * At the end every register goes back to its part-A value.
 */
#include <osbind.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static char out[16384];
static int olen;

static void emit(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	if (olen < (int)sizeof(out) - 400)
		olen += vsnprintf(out + olen, sizeof(out) - olen, fmt, ap);
	va_end(ap);
}

#define CELL(a) (*(volatile uint32_t *)(uintptr_t)(a))

static long hz200(void)
{
	return (long)CELL(0x4BA);
}

static long now(void)
{
	return Supexec(hz200);
}

static volatile int ct_val;

static long rd_conterm(void)
{
	ct_val = *(volatile unsigned char *)0x484;
	return 0;
}

static long wr_conterm(void)
{
	*(volatile unsigned char *)0x484 = (unsigned char)ct_val;
	return 0;
}

static int conterm_get(void)
{
	Supexec(rd_conterm);
	return ct_val;
}

static void conterm_set(int v)
{
	ct_val = v;
	Supexec(wr_conterm);
}

static unsigned rd(int r)
{
	return (unsigned)(unsigned short)Giaccess(0, r);
}

static unsigned wr(int v, int r)
{
	return (unsigned)(unsigned short)Giaccess(v, r | 0x80);
}

static void wait_steps(int n)
{
	long t0 = now();

	while (now() - t0 < 4L * n + 1)
		;
}

/* The script under test, so a pointer can be told as an offset into it. */
static unsigned char tab[64];
static const char *cls(long p, char *buf)
{
	unsigned long a = (unsigned long)p, b = (unsigned long)(uintptr_t)tab;

	if (p == 0)
		return "null";
	if (a >= b && a <= b + sizeof(tab)) {
		sprintf(buf, "+%lu", a - b);
		return buf;
	}
	return "nonnull";
}

static void load(const unsigned char *s, int n)
{
	memset(tab, 0xFF, sizeof(tab));
	memcpy(tab, s, n);
}

/*
 * Install tab with Dosound and follow register `reg` and the pointer: every
 * change as s<step>:<value>/<pointer class>, step 0 = the first change.
 * Ends `steps` steps after the first change, or after 50 steps without one.
 * `edit`/`edit_val`: written into tab once the first change was seen.
 */
static void trace(const char *id, int reg, int steps, int edit, int edit_val)
{
	char line[600], b1[16], b2[16];
	int ll = 0, edited = 0;
	unsigned lastv = rd(reg), v;
	long lastp, p, t0 = -1, t1, t2, tc, r;

	tc = now();
	r = Dosound(tab);
	lastp = Dosound(-1);
	ll += snprintf(line + ll, sizeof(line) - ll, "%s start r%d=%02x ret=%s now=%s:", id, reg, lastv,
		       cls(r, b1), cls(lastp, b2));
	for (;;) {
		do {
			t1 = now();
			p = Dosound(-1);
			v = rd(reg);
			t2 = now();
		} while (t1 != t2);
		if (v != lastv || p != lastp) {
			if (t0 < 0) {
				t0 = t1;
				ll += snprintf(line + ll, sizeof(line) - ll, " (first %s)",
					       t1 - tc <= 5 ? "next-step" : "later");
			}
			if (ll < (int)sizeof(line) - 40)
				ll += snprintf(line + ll, sizeof(line) - ll, " s%ld:%02x/%s",
					       (t1 - t0 + 2) / 4, v, cls(p, b1));
			lastv = v;
			lastp = p;
			if (edit >= 0 && !edited) {
				tab[edit] = (unsigned char)edit_val;
				edited = 1;
			}
		}
		if (t0 >= 0 && t1 - t0 >= 4L * steps)
			break;
		if (t0 < 0 && t1 - tc >= 200)
			break;
	}
	emit("%s end=%s\r\n", line, cls(Dosound(-1), b1));
	Dosound(0);
}

static unsigned boot[16];

static void dump16(const char *id)
{
	int r;

	emit("%s", id);
	for (r = 0; r < 16; r++)
		emit(" %02x", rd(r));
	emit("\r\n");
}

static void restore_all(void)
{
	int r;

	Dosound(0);
	for (r = 0; r < 16; r++)
		wr(boot[r], r);
}

static void part_a(void)
{
	char b[16];
	int r;

	for (r = 0; r < 16; r++)
		boot[r] = rd(r);
	emit("A01 boot regs 0..15:");
	for (r = 0; r < 16; r++)
		emit(" %04x", boot[r]);
	emit("\r\n");
	emit("A02 Dosound(-1) at boot: %s\r\n", cls(Dosound(-1), b));
}

static void part_b(void)
{
	static const int vals[4] = { 0xFF, 0x55, 0xAA, 0x00 };
	int r, i;

	for (r = 0; r < 16; r++) {
		if (r == 14)
			continue;
		emit("B%02d r%d", r, r);
		for (i = 0; i < 4; i++) {
			unsigned w = wr(vals[i], r);
			unsigned l = rd(r);
			emit(" %02x:ret=%04x,read=%04x", vals[i], w, l);
		}
		wr(boot[r], r);
		emit(" restored=%04x\r\n", rd(r));
	}
}

/* One call, then a read of register `rr`: two statements, so the order is
 * the same on both compilers (argument evaluation order is unspecified). */
static void call_read(const char *id, int data, int reg, int rr)
{
	unsigned r = (unsigned)(unsigned short)Giaccess(data, reg);
	unsigned l = rd(rr);

	emit("%s Giaccess(0x%04x, 0x%02x) ret=%04x read r%d=%04x\r\n", id, data & 0xFFFF, reg, r, rr, l);
}

static void part_c(void)
{
	unsigned a, b, c, d, e, f, g;

	call_read("C01", 0xFF12, 0x80, 0);
	call_read("C02", 0x0021, 0x90, 0);
	call_read("C03", 0x0043, 0xF2, 2);
	a = (unsigned)(unsigned short)Giaccess(0, 0x17);
	b = rd(7);
	c = (unsigned)(unsigned short)Giaccess(0, 0x47);
	d = (unsigned)(unsigned short)Giaccess(0, 0x7E);
	e = rd(14);
	f = (unsigned)(unsigned short)Giaccess(0, 0x30);
	g = rd(0);
	emit("C04 reads: 0x17=%04x r7=%04x 0x47=%04x 0x7E=%04x r14=%04x 0x30=%04x r0=%04x\r\n", a, b, c, d, e, f, g);
	call_read("C05", 0x005A, 0x00, 0);
	wr(boot[0], 0);
	wr(boot[2], 2);
}

static void part_d(void)
{
	unsigned a0 = rd(14);

	Ongibit(0);
	emit("D01 Ongibit(0) r14=%04x (before %04x)\r\n", rd(14), a0);
	Offgibit(0xFFFF);
	emit("D02 Offgibit(0xFFFF) r14=%04x\r\n", rd(14));
	Ongibit(0x40);
	emit("D03 Ongibit(0x40) r14=%04x\r\n", rd(14));
	Offgibit(~0x40);
	emit("D04 Offgibit(~0x40) r14=%04x\r\n", rd(14));
	Ongibit(0x0140);
	emit("D05 Ongibit(0x0140) r14=%04x\r\n", rd(14));
	Offgibit(0x00BF);
	emit("D06 Offgibit(0x00BF) r14=%04x\r\n", rd(14));
	Offgibit(0xFF00 | a0);
	emit("D07 Offgibit(0xFF00|before) r14=%04x\r\n", rd(14));
	wr(a0, 14);
	emit("D08 restored r14=%04x\r\n", rd(14));
}

static void part_e(void)
{
	static const unsigned char longscript[] = { 0, 0x11, 0xFF, 50, 0, 0x22, 0xFF, 0 };
	char b[16];
	int ct = conterm_get();
	int r;
	long t0;

	emit("E01 conterm=%02x\r\n", ct & 0xFF);
	Dosound(0);
	wr(0, 0);
	Bconout(2, 7);
	emit("E02 Bconout(2,7) then Dosound(-1): %s\r\n", cls(Dosound(-1), b));
	wait_steps(3);
	dump16("E03 regs after 3 steps:");
	emit("E04 Dosound(-1): %s\r\n", cls(Dosound(-1), b));
	restore_all();

	wr(0, 0);
	conterm_set(ct & ~4);
	Bconout(2, 7);
	emit("E05 bell off: Dosound(-1): %s\r\n", cls(Dosound(-1), b));
	wait_steps(3);
	emit("E06 bell off: r0=%04x r7=%04x r8=%04x\r\n", rd(0), rd(7), rd(8));
	conterm_set(ct);

	/* a running script is cut off by the bell */
	load(longscript, sizeof(longscript));
	wr(0, 0);
	Dosound(tab);
	t0 = now();
	while (rd(0) != 0x11 && now() - t0 < 100)
		;
	emit("E07 script running: r0=%04x Dosound(-1)=%s\r\n", rd(0), cls(Dosound(-1), b));
	Bconout(2, 7);
	wait_steps(3);
	emit("E08 after the bell: r0=%04x Dosound(-1)=%s\r\n", rd(0), cls(Dosound(-1), b));
	wait_steps(55);
	emit("E09 55 steps later: r0=%04x Dosound(-1)=%s\r\n", rd(0), cls(Dosound(-1), b));
	restore_all();
	for (r = 0; r < 16; r++)
		if (rd(r) != boot[r])
			emit("E10 r%d not restored: %04x\r\n", r, rd(r));
}

static void part_f(void)
{
	static const int delays[4] = { 0, 1, 2, 5 };
	char id[16], b[16];
	int i;
	long r;

	/* (1) delays */
	for (i = 0; i < 4; i++) {
		unsigned char s[8] = { 0, 0x5A, 0xFF, 0, 0, 0xA5, 0xFF, 0 };

		s[3] = (unsigned char)delays[i];
		load(s, sizeof(s));
		wr(0, 0);
		snprintf(id, sizeof(id), "F%02d n=%d", 1 + i, delays[i]);
		trace(id, 0, 10, -1, 0);
	}
	/* a delay after a register write in the same step, then two writes */
	{
		static const unsigned char s[] = { 0, 0x01, 0xFF, 3, 0, 0x02, 0, 0x03, 0xFE, 1, 0, 0x04, 0xFF, 0 };

		load(s, sizeof(s));
		wr(0, 0);
		trace("F05 0xFE delay", 0, 12, -1, 0);
	}
	/* (2) ramps */
	{
		static const unsigned char s[] = { 0x80, 0xF0, 0x81, 0, 8, 0x10, 0xFF, 1, 0, 0x99, 0xFF, 0 };

		load(s, sizeof(s));
		wr(0, 0);
		trace("F06 ramp f0+8..10", 0, 12, -1, 0);
	}
	{
		static const unsigned char s[] = { 0x80, 0x05, 0x81, 0, 0, 0x06, 0xFF, 0 };

		load(s, sizeof(s));
		wr(0, 0);
		trace("F07 ramp inc 0", 0, 20, -1, 0);
	}
	{
		/* the 0x80 start value persists in sndtmp across scripts */
		static const unsigned char s[] = { 0x81, 0, 1, 0x08, 0xFF, 0 };

		load(s, sizeof(s));
		wr(0, 0);
		trace("F08 ramp from last sndtmp", 0, 12, -1, 0);
	}
	{
		/* a ramp on register 7: no mixer mask on the 0x81 write */
		static const unsigned char s[] = { 0x80, 0x3E, 0x81, 7, 1, 0x40, 0xFF, 0 };

		load(s, sizeof(s));
		trace("F09 ramp r7 3e+1..40", 7, 6, -1, 0);
		wr(boot[7], 7);
	}
	/* (3) register numbers 16..0x7F, then a visible marker in reg 2 */
	{
		static const unsigned char s[] = { 0x10, 0x5A, 0x7F, 0xA5, 0x1F, 0x3C, 2, 0x77, 0xFF, 0 };

		load(s, sizeof(s));
		wr(0x11, 0);
		wr(0, 2);
		trace("F10 regs 10/7f/1f", 2, 2, -1, 0);
		dump16("F11 regs after:");
		restore_all();
	}
	/* the mixer mask on a script write of register 7 */
	{
		static const unsigned char s[] = { 7, 0x00, 0xFF, 0 };

		load(s, sizeof(s));
		wr(0xC0, 7);
		trace("F12 r7:=00 (was c0)", 7, 2, -1, 0);
		emit("F13 r7=%04x\r\n", rd(7));
	}
	{
		static const unsigned char s[] = { 7, 0xFF, 0xFF, 0 };

		load(s, sizeof(s));
		wr(0x00, 7);
		trace("F14 r7:=ff (was 00)", 7, 2, -1, 0);
		emit("F15 r7=%04x\r\n", rd(7));
		wr(boot[7], 7);
	}
	/* (4) the argument forms */
	{
		static const unsigned char s[] = { 0, 0x11, 0xFF, 40, 0, 0x22, 0xFF, 0 };

		load(s, sizeof(s));
		wr(0, 0);
		r = Dosound(tab);
		emit("F16 Dosound(tab) ret=%s", cls(r, b));
		emit(" Dosound(-1)=%s", cls(Dosound(-1), b));
		emit(" Dosound(-2)=%s", cls(Dosound(-2), b));
		wait_steps(2);
		emit(" after 2 steps Dosound(-1)=%s r0=%02x", cls(Dosound(-1), b), rd(0));
		r = Dosound(0);
		emit(" Dosound(NULL) ret=%s", cls(r, b));
		emit(" Dosound(-1)=%s\r\n", cls(Dosound(-1), b));
		wait_steps(2);
		emit("F17 after NULL, 2 steps: r0=%02x Dosound(-1)=%s\r\n", rd(0), cls(Dosound(-1), b));
		/* O3: 0x80000000 is a query on the oracle, a pointer on NewTOS */
		wr(0, 0);
		Dosound(tab);
		r = Dosound(0x80000000UL);
		emit("F19 O3 Dosound(0x80000000) ret=%s", cls(r, b));
		wait_steps(2);
		emit(" after 2 steps Dosound(-1)=%s r0=%02x\r\n", cls(Dosound(-1), b), rd(0));
		Dosound(0);
	}
	{
		/* (5) the table is read in place: an edit after the call is seen */
		static const unsigned char s[] = { 0, 0x11, 0xFF, 3, 0, 0x22, 0xFF, 0 };

		load(s, sizeof(s));
		wr(0, 0);
		trace("F20 edit tab[5]:=33", 0, 8, 5, 0x33);
	}
}

int main(void)
{
	long fh;

	emit("PSPROBE TASK/SND06\r\n");
	part_a();
	part_b();
	part_c();
	part_d();
	part_e();
	part_f();
	restore_all();
	dump16("Z01 regs at the end:");
	emit("end\r\n");
	fh = Fcreate("PSPROBE.LOG", 0);
	if (fh < 0)
		return 1;
	Fwrite((short)fh, (long)olen, out);
	Fclose((short)fh);
	return 0;
}
