/*
 * bkprobe.c -- the Bioskeys default key table (TASK/XBIOS19,
 * docs/api/xbios/18-bioskeys.md, "Verification criteria / XBIOS19").  A
 * permanent probe of the tosdump tree like ksprobe.c: Bioskeys is void and a
 * call table compares one return only, so the probe compares two returns and
 * the structures behind them and writes a text log, no record file.
 *
 * Same C source on both sides (m68k EmuTOS on Hatari, AArch64 NewTOS), mintlib
 * bindings as a ported TOS program calls them; the struct is read as mintlib's
 * _KEYTAB with the native pointer width, dead (mintlib's altgr) as the seventh
 * pointer and features as the WORD after it (bios/ikbd.h:57-86).  Built by
 * `make -C tosdump bkprobe-m68k` (BKPROBE.PRG) and `make -C tosdump
 * bkprobe-newtos` (BKPROBE.NAP, tosdump/build-bkprobe-newtos.sh); run by
 * tosdump/probes/run-bkprobe.sh, the oracle side through tools/hatari-oracle.sh
 * profile tt or falcontc.  No key strokes, no disk but its own.  Output:
 * BKPROBE.LOG in the current directory, written once at the end.
 *
 * The lines carry relations (0/1) and CRC-32s, never an address, except the
 * "ret=" lines (the raw returns, which differ by design: a ROM address on the
 * oracle, a page-0 address on NewTOS); a two-side compare drops them.
 *
 *   P1 c = Keytbl(-1,-1,-1), b = Bioskeys(): b != c
 *   P2 b2 = Bioskeys() again, and again after a Keytbl(-1,-1,-1): == b
 *   P3 b is a struct keytbl: six non-null byte pointers, dead NULL,
 *      features 0
 *   P4 right after Bioskeys: c' = Keytbl(-1,-1,-1); every field of c' equals
 *      the same field of b (the struct copy, bios/ikbd.c:139), c' == c
 *   P5 the bytes behind b: norm/shft/caps 128 bytes each, the alt arrays up
 *      to their zero byte, as CRC-32s; equal to the bytes behind c'
 *   P6 Keytbl(my_n,my_s,my_c): b's fields and bytes unchanged, c's three
 *      primary fields are the probe's tables (bios/ikbd.c:122-133)
 *   P7 Bioskeys() after P6: the same b, and c' points at b's tables again,
 *      not at the probe's
 *
 * Nothing it changes outlives it: P7's Bioskeys puts the defaults back.
 */
#include <osbind.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define KEYTBL(a, b, c) \
	((long)trap_14_wlll((short)0x10, (long)(a), (long)(b), (long)(c)))
#define BIOSKEYS() ((long)trap_14_w((short)0x18))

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

static unsigned long crc32(const unsigned char *p, int n)
{
	unsigned long c = 0xFFFFFFFFUL;
	int i, k;

	for (i = 0; i < n; i++) {
		c ^= p[i];
		for (k = 0; k < 8; k++)
			c = (c >> 1) ^ (0xEDB88320UL & (0UL - (c & 1)));
	}
	return (c ^ 0xFFFFFFFFUL) & 0xFFFFFFFFUL;
}

/* The length of a zero-terminated (scancode, ascii) pair list, in bytes. */
static int pairlen(const unsigned char *p)
{
	int n = 0;

	while (n < 200 && p[n] != 0)
		n += 2;
	return n;
}

/* The eight fields of struct keytbl (bios/ikbd.h:57-86) at native width. */
static const unsigned char *field(long k, int i)
{
	return (const unsigned char *)((char **)k)[i];
}

static unsigned short features(long k)
{
	return *(unsigned short *)((char **)k + 7);
}

/* The six tables behind a struct: 128-byte CRCs, then pair lengths + CRCs. */
struct crcs {
	unsigned long t[6];
	int len[3];
};

static void tables(long k, struct crcs *s)
{
	int i;

	for (i = 0; i < 3; i++)
		s->t[i] = crc32(field(k, i), 128);
	for (i = 0; i < 3; i++) {
		s->len[i] = pairlen(field(k, 3 + i));
		s->t[3 + i] = crc32(field(k, 3 + i), s->len[i]);
	}
}

static int same_crcs(const struct crcs *a, const struct crcs *b)
{
	return memcmp(a, b, sizeof(*a)) == 0;
}

static unsigned char my_n[128], my_s[128], my_c[128];

/* Six 0/1 digits: field i of a equals field i of b, i = 0..5. */
static void eq6(char *d, long a, long b)
{
	int i;

	for (i = 0; i < 6; i++)
		d[i] = field(a, i) == field(b, i) ? '1' : '0';
	d[6] = 0;
}

int main(void)
{
	long c, b, b2, cp, q;
	const unsigned char *n0, *s0, *c0;
	struct crcs bc, cc, bc2;
	char d[7];
	int i, ok;
	long fh;

	emit("BKPROBE TASK/XBIOS19\r\n");
	for (i = 0; i < 128; i++) {
		my_n[i] = (unsigned char)(i ^ 0x55);
		my_s[i] = (unsigned char)(i ^ 0x2A);
		my_c[i] = (unsigned char)(i ^ 0x7F);
	}

	/* P1 */
	c = KEYTBL(-1, -1, -1);
	b = BIOSKEYS();
	ret("P1", "Keytbl(-1,-1,-1)", c);
	ret("P1", "Bioskeys()", b);
	emit("P1 c_nonnull=%d b_nonnull=%d b_ne_c=%d\r\n", c != 0, b != 0, b != c);
	if (b == 0 || c == 0) {
		emit("P1 no struct, stop\r\n");
		goto done;
	}

	/* P2 */
	b2 = BIOSKEYS();
	q = KEYTBL(-1, -1, -1);
	emit("P2 b2_eq_b=%d after_keytbl_eq_b=%d keytbl_eq_c=%d\r\n", b2 == b,
	     BIOSKEYS() == b, q == c);

	/* P3 */
	for (i = 0; i < 6; i++)
		d[i] = field(b, i) != 0 ? '1' : '0';
	d[6] = 0;
	emit("P3 b ptrs_nonnull=%s dead_null=%d features=%04x\r\n", d,
	     field(b, 6) == 0, features(b));

	/* P4: b is the Bioskeys of P2's last line; nothing changed since. */
	cp = KEYTBL(-1, -1, -1);
	eq6(d, cp, b);
	emit("P4 c'_eq_c=%d fields_eq_b=%s dead_eq=%d features_eq=%d\r\n", cp == c,
	     d, field(cp, 6) == field(b, 6), features(cp) == features(b));

	/* P5 */
	tables(b, &bc);
	tables(cp, &cc);
	emit("P5 b crc norm=%08lx shft=%08lx caps=%08lx\r\n", bc.t[0], bc.t[1],
	     bc.t[2]);
	emit("P5 b alt len=%d,%d,%d crc=%08lx,%08lx,%08lx\r\n", bc.len[0],
	     bc.len[1], bc.len[2], bc.t[3], bc.t[4], bc.t[5]);
	emit("P5 c'_bytes_eq_b=%d\r\n", same_crcs(&bc, &cc));

	/* P6 */
	n0 = field(b, 0);
	s0 = field(b, 1);
	c0 = field(b, 2);
	q = KEYTBL(my_n, my_s, my_c);
	tables(b, &bc2);
	emit("P6 Keytbl(my) eq_c=%d b_norm_eq_n0=%d b_shft_eq_s0=%d b_caps_eq_c0=%d"
	     " b_bytes_unchanged=%d\r\n", q == c, field(b, 0) == n0,
	     field(b, 1) == s0, field(b, 2) == c0, same_crcs(&bc, &bc2));
	q = KEYTBL(-1, -1, -1);
	emit("P6 c_norm_is_my=%d c_shft_is_my=%d c_caps_is_my=%d c_alt_eq_b=%d%d%d"
	     " b_ne_c=%d\r\n", field(q, 0) == my_n, field(q, 1) == my_s,
	     field(q, 2) == my_c, field(q, 3) == field(b, 3),
	     field(q, 4) == field(b, 4), field(q, 5) == field(b, 5), b != q);

	/* P7 */
	b2 = BIOSKEYS();
	cp = KEYTBL(-1, -1, -1);
	eq6(d, cp, b);
	ok = field(cp, 0) != my_n && field(cp, 1) != my_s && field(cp, 2) != my_c;
	tables(cp, &cc);
	emit("P7 b2_eq_b=%d c'_eq_c=%d fields_eq_b=%s not_my=%d c'_bytes_eq_b=%d\r\n",
	     b2 == b, cp == c, d, ok, same_crcs(&bc, &cc));

done:
	emit("end\r\n");
	fh = Fcreate("BKPROBE.LOG", 0);
	if (fh < 0)
		return 1;
	Fwrite((short)fh, (long)olen, out);
	Fclose((short)fh);
	return 0;
}
