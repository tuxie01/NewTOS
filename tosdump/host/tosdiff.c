/*
 * tosdiff.c -- host-side comparator for TOS reference dumps.
 *
 * Spec: docs/TOS-REFERENCE-DUMPER.md sections 3, 6 and 7.
 *
 * All interpretation of a dump happens here, where there are tools and a
 * debugger; the target programs only write bytes.  A difference is reported
 * by field name and element index, never as a hex offset.
 *
 * usage: tosdiff --validate DUMP.BIN [CASES.TSV]
 *        tosdiff --selfcheck CASES.TSV ORACLE.BIN
 *        tosdiff --check-profile CASES.TSV DUMP.BIN
 *        tosdiff CASES.TSV A.BIN B.BIN
 *
 * exit: 0 = accepted / no differences, 1 = differences found (a value
 *       difference, an address cell that is not < 0x80000000, a device
 *       cell that is no plane count or changes within a dump, an MFDB
 *       pointer cell the call changed -- the kept check -- or, in a call
 *       area, a return value that fails its case's retclass), 2 = refused.
 *
 * --selfcheck applies every relational rule (address, device, kept check,
 * the per-side retclasses and layout field classes) to one oracle
 * reference alone.  A comparison
 * rule is only valid if the oracle passes it: a violation there is a bug
 * in the rule or the case table (route: Researcher), never a NewTOS
 * finding.  Exit 1 on a violation.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "casefile.h"
#include "cases.h"
#include "profiles.h"      /* build/profiles.h, from tosdump/profiles.tsv */

struct td_dump {
	const char       *path;
	const char       *label;
	struct td_header  h;
	uint8_t          *records;   /* record_count * record_size bytes */
	size_t            bytes;
};

static const char *basename_of(const char *path)
{
	const char *slash = strrchr(path, '/');
	return slash ? slash + 1 : path;
}

static const char *header_error(int rc)
{
	switch (rc) {
	case TD_ERR_MAGIC:    return "not a TDMP dump (bad magic)";
	case TD_ERR_VERSION:  return "unsupported format version (2 and 3 are read)";
	case TD_ERR_PTRINFO:  return "format 3 header states no valid pointer width "
	                             "(4 or 8) or word order (1 or 2)";
	case TD_ERR_RESERVED: return "reserved header bytes are not zero";
	case TD_ERR_RECSIZE:  return "record size does not match the area";
	case TD_ERR_AREA:     return "unknown area code";
	case TD_ERR_SIZE:     return "file is shorter than the header";
	default:              return "malformed header";
	}
}

static const char *word_order_name(uint16_t order)
{
	switch (order) {
	case TD_WORD_ORDER_MSW_FIRST: return "most significant word first";
	case TD_WORD_ORDER_LSW_FIRST: return "least significant word first";
	default:                      return "word order not stated";
	}
}

static int dump_load(struct td_dump *d, const char *path)
{
	FILE *f;
	long size;
	uint8_t *raw;
	size_t got, want;
	int rc;

	memset(d, 0, sizeof *d);
	d->path  = path;
	d->label = basename_of(path);

	f = fopen(path, "rb");
	if (!f) {
		fprintf(stderr, "tosdiff: %s: cannot open\n", path);
		return -1;
	}
	if (fseek(f, 0, SEEK_END) != 0 || (size = ftell(f)) < 0 ||
	    fseek(f, 0, SEEK_SET) != 0) {
		fclose(f);
		fprintf(stderr, "tosdiff: %s: cannot seek\n", path);
		return -1;
	}
	raw = (uint8_t *)malloc((size_t)size ? (size_t)size : 1);
	if (!raw) {
		fclose(f);
		fprintf(stderr, "tosdiff: out of memory\n");
		return -1;
	}
	got = fread(raw, 1, (size_t)size, f);
	fclose(f);
	if (got != (size_t)size) {
		free(raw);
		fprintf(stderr, "tosdiff: %s: short read\n", path);
		return -1;
	}

	rc = td_header_parse(raw, got, &d->h);
	if (rc != 0) {
		free(raw);
		fprintf(stderr, "tosdiff: %s: %s\n", path, header_error(rc));
		return -1;
	}

	want = (size_t)d->h.record_count * (size_t)d->h.record_size;
	if (got != TD_HEADER_SIZE + want) {
		free(raw);
		fprintf(stderr,
		        "tosdiff: %s: file is %lu bytes, header describes %lu "
		        "(%u records of %u bytes plus a %d byte header)\n",
		        path, (unsigned long)got,
		        (unsigned long)(TD_HEADER_SIZE + want),
		        d->h.record_count, d->h.record_size, TD_HEADER_SIZE);
		return -1;
	}

	d->records = (uint8_t *)malloc(want ? want : 1);
	if (!d->records) {
		free(raw);
		fprintf(stderr, "tosdiff: out of memory\n");
		return -1;
	}
	memcpy(d->records, raw + TD_HEADER_SIZE, want);
	d->bytes = want;
	free(raw);
	return 0;
}

static void dump_free(struct td_dump *d)
{
	free(d->records);
	d->records = NULL;
}

static const uint8_t *record_at(const struct td_dump *d, uint16_t i)
{
	return d->records + (size_t)i * (size_t)d->h.record_size;
}

static uint16_t record_case_id(const struct td_dump *d, uint16_t i)
{
	return td_load_be16(record_at(d, i));   /* case id is at offset 0 in all */
}

static uint16_t record_opcode(const struct td_dump *d, uint16_t i)
{
	return td_load_be16(record_at(d, i) + 2);
}

/* ------------------------------------------------------------------ */
/* --validate                                                          */
/* ------------------------------------------------------------------ */

static int cmd_validate(const char *dump_path, const char *cases_path)
{
	struct td_dump d;
	struct td_casefile cf;
	const char *why = NULL;
	int status = 0;
	uint16_t i;

	if (dump_load(&d, dump_path) != 0)
		return 2;

	printf("%s: area %s, %u records of %u bytes, build %s, case CRC %08X\n",
	       d.label, td_area_name(d.h.area), d.h.record_count,
	       d.h.record_size, d.h.build_id, d.h.case_crc);
	if (td_header_states_ptr(&d.h))
		printf("%s: format %u, pointer %u bytes, %s\n", d.label,
		       d.h.version, d.h.ptr_width, word_order_name(d.h.word_order));
	else
		printf("%s: format %u, pointer width and word order not stated\n",
		       d.label, d.h.version);

	/* case ids must be unique and ascending: they are line numbers */
	for (i = 1; i < d.h.record_count; i++) {
		if (record_case_id(&d, i) <= record_case_id(&d, (uint16_t)(i - 1))) {
			fprintf(stderr,
			        "tosdiff: %s: case id %u at record %u does not follow "
			        "%u -- ids are case-table line numbers and must ascend\n",
			        d.label, record_case_id(&d, i), i,
			        record_case_id(&d, (uint16_t)(i - 1)));
			status = 2;
		}
	}

	if (cases_path) {
		if (td_casefile_read(&cf, cases_path, d.h.area, &why) != 0) {
			fprintf(stderr, "tosdiff: %s: %s\n", cases_path,
			        why ? why : "cannot read");
			dump_free(&d);
			return 2;
		}
		if (cf.crc != d.h.case_crc) {
			fprintf(stderr,
			        "tosdiff: case table CRC mismatch: %s carries %08X, "
			        "%s is %08X -- the dump was not produced from this table\n",
			        d.label, d.h.case_crc, basename_of(cases_path), cf.crc);
			status = 2;
		}
		if (cf.count != d.h.record_count) {
			fprintf(stderr,
			        "tosdiff: %s holds %u records but %s holds %u cases\n",
			        d.label, d.h.record_count, basename_of(cases_path),
			        cf.count);
			status = 2;
		}
		if (status == 0) {
			for (i = 0; i < d.h.record_count; i++) {
				if (record_case_id(&d, i) != cf.line[i]) {
					fprintf(stderr,
					        "tosdiff: record %u carries case id %u, the case "
					        "table has %u on that position\n",
					        i, record_case_id(&d, i), cf.line[i]);
					status = 2;
				}
			}
		}
		if (status == 0)
			printf("%s: matches %s (%u cases)\n", d.label,
			       basename_of(cases_path), cf.count);
	}

	if (status == 0)
		printf("%s: accepted\n", d.label);
	dump_free(&d);
	return status;
}

/* ------------------------------------------------------------------ */
/* profile check (TOOL19)                                              */
/* ------------------------------------------------------------------ */

#define LOG_MAX 65536

/* The LOG beside a dump: <name>.BIN -> <name>.LOG.  0 on success. */
static int log_path_of(const char *bin, char *out, size_t outsz)
{
	size_t n = strlen(bin);

	if (n < 4 || bin[n - 4] != '.' ||
	    (bin[n - 3] != 'B' && bin[n - 3] != 'b') ||
	    (bin[n - 2] != 'I' && bin[n - 2] != 'i') ||
	    (bin[n - 1] != 'N' && bin[n - 1] != 'n') || n + 1 > outsz)
		return -1;
	memcpy(out, bin, n - 3);
	memcpy(out + n - 3, "LOG", 4);
	return 0;
}

/* Does `line` (len bytes, no line end) start with `prefix`?  The rest. */
static const char *after(const char *line, size_t len, const char *prefix)
{
	size_t p = strlen(prefix);

	return (len >= p && memcmp(line, prefix, p) == 0) ? line + p : NULL;
}

/*
 * The dump's LOG records the profile value the table needs, and it is the
 * value of the profile row of the machine that wrote the dump.  0 = checked
 * (a line to stdout; nothing when the table needs no value), -1 = refused
 * (the reason to stderr).
 */
static int profile_check(const struct td_casefile *cf, const struct td_dump *d)
{
	int need_unit = cf->calls && cf->calls->unit_token;
	int need_ext  = cf->calls && cf->calls->prog_ext;
	const struct td_profile *row = NULL;
	char logp[1024], *buf;
	FILE *f;
	size_t n, pos;
	int i, seen_ptr = 0, seen_crc = 0, n_unit = 0, n_ext = 0;
	long unit = -1;
	char ext[8] = "";

	if (!need_unit && !need_ext)
		return 0;
	if (!td_header_states_ptr(&d->h)) {
		fprintf(stderr, "tosdiff: refusing %s: the table leaves %s to the "
		        "run's profile, and a format %u dump states no pointer "
		        "width or word order -- no profile row (tosdump/profiles."
		        "tsv) can be named for it\n", d->label,
		        need_unit ? "the unit (u:0)" : "the program extension (x:)",
		        d->h.version);
		return -1;
	}
	for (i = 0; i < TD_PROFILES_N; i++)
		if (td_profiles[i].ptr_width == d->h.ptr_width &&
		    td_profiles[i].word_order == d->h.word_order)
			row = &td_profiles[i];
	if (!row) {
		fprintf(stderr, "tosdiff: refusing %s: no profile in tosdump/"
		        "profiles.tsv names the values for a %u-byte-pointer, %s "
		        "machine (no default)\n", d->label, d->h.ptr_width,
		        word_order_name(d->h.word_order));
		return -1;
	}
	if (log_path_of(d->path, logp, sizeof logp) != 0) {
		fprintf(stderr, "tosdiff: refusing %s: not named <name>.BIN, so "
		        "its LOG cannot be found -- the table leaves a value to "
		        "the profile, which only the LOG records\n", d->label);
		return -1;
	}
	f = fopen(logp, "rb");
	if (!f) {
		fprintf(stderr, "tosdiff: refusing %s: its LOG %s is missing -- "
		        "the table leaves a value to the profile, which only the "
		        "LOG records\n", d->label, basename_of(logp));
		return -1;
	}
	buf = (char *)malloc(LOG_MAX);
	if (!buf) {
		fclose(f);
		fprintf(stderr, "tosdiff: out of memory\n");
		return -1;
	}
	n = fread(buf, 1, LOG_MAX, f);
	fclose(f);

	for (pos = 0; pos < n; ) {
		const char *line = buf + pos, *r;
		size_t len = 0;
		unsigned long a, b;
		char tail;

		while (pos + len < n && buf[pos + len] != '\n')
			len++;
		pos += len + 1;
		if (len && line[len - 1] == '\r')
			len--;
		/* a copy, NUL-terminated, for sscanf */
		{
			char l[256];
			size_t k = len < sizeof l - 1 ? len : sizeof l - 1;

			memcpy(l, line, k);
			l[k] = '\0';
			if (sscanf(l, "pointer %lu bytes, word order %lu%c", &a, &b,
			           &tail) == 2) {
				seen_ptr = 1;
				if (a != d->h.ptr_width || b != d->h.word_order) {
					fprintf(stderr, "tosdiff: refusing %s: its LOG %s "
					        "says pointer %lu bytes, word order %lu, the "
					        "dump %u and %u -- not the run of this dump\n",
					        d->label, basename_of(logp), a, b,
					        d->h.ptr_width, d->h.word_order);
					free(buf);
					return -1;
				}
			}
			r = strstr(l, " cases, CRC ");
			if (r && !seen_crc) {
				seen_crc = 1;
				if (strtoul(r + 12, NULL, 16) != d->h.case_crc ||
				    strlen(r + 12) != 8) {
					fprintf(stderr, "tosdiff: refusing %s: its LOG %s "
					        "names table CRC %s, the dump %08X -- not the "
					        "run of this dump\n", d->label,
					        basename_of(logp), r + 12, d->h.case_crc);
					free(buf);
					return -1;
				}
			}
			r = after(l, k, "unit token u:0 = physical unit ");
			if (r) {
				char *end;

				n_unit++;
				unit = strtol(r, &end, 10);
				if (end == r || strcmp(end, " (DISKUNIT.TXT, the run's "
				                            "profile)") != 0)
					unit = -1;
			}
			r = after(l, k, "program extension x:<path>.");
			if (r) {
				const char *sp = strchr(r, ' ');

				n_ext++;
				ext[0] = '\0';
				if (sp && sp - r >= 1 && sp - r <= 3 &&
				    strcmp(sp, " (PROGEXT.TXT, the run's profile)") == 0) {
					memcpy(ext, r, (size_t)(sp - r));
					ext[sp - r] = '\0';
				}
			}
		}
	}
	free(buf);

	if (!seen_ptr || !seen_crc) {
		fprintf(stderr, "tosdiff: refusing %s: its LOG %s states no %s -- "
		        "not a dumper LOG of this run\n", d->label,
		        basename_of(logp), !seen_ptr ? "pointer width and word order"
		                                     : "table CRC");
		return -1;
	}
	if (need_unit && n_unit != 1) {
		fprintf(stderr, "tosdiff: refusing %s: the table names u:0 and its "
		        "LOG %s %s\n", d->label, basename_of(logp),
		        n_unit ? "records the unit more than once"
		               : "records no unit -- the run's profile named none");
		return -1;
	}
	if (need_unit && unit != row->unit) {
		fprintf(stderr, "tosdiff: refusing %s: its LOG %s records unit "
		        "%ld for u:0, the profile %s %s (tosdump/profiles.tsv) "
		        "names %ld\n", d->label, basename_of(logp), unit,
		        row->runner, row->profile, row->unit);
		return -1;
	}
	if (need_ext && n_ext != 1) {
		fprintf(stderr, "tosdiff: refusing %s: the table names x: and its "
		        "LOG %s %s\n", d->label, basename_of(logp),
		        n_ext ? "records the program extension more than once"
		              : "records no program extension -- the run's "
		                "profile named none");
		return -1;
	}
	if (need_ext && strcmp(ext, row->ext) != 0) {
		fprintf(stderr, "tosdiff: refusing %s: its LOG %s records "
		        "extension \"%s\" for x:, the profile %s %s "
		        "(tosdump/profiles.tsv) names %s\n", d->label,
		        basename_of(logp), ext, row->runner, row->profile,
		        row->ext);
		return -1;
	}
	printf("profile check, %s: %s %s (tosdump/profiles.tsv)", d->label,
	       row->runner, row->profile);
	if (need_unit)
		printf(", u:0 = unit %ld", row->unit);
	if (need_ext)
		printf(", x: = .%s", row->ext);
	printf(", as its LOG %s records\n", basename_of(logp));
	return 0;
}

static int cmd_check_profile(const char *cases_path, const char *dump_path)
{
	struct td_casefile cf;
	struct td_dump d;
	const char *why = NULL;
	int rc;

	if (dump_load(&d, dump_path) != 0)
		return 2;
	if (td_casefile_read(&cf, cases_path, d.h.area, &why) != 0) {
		fprintf(stderr, "tosdiff: %s: %s\n", cases_path,
		        why ? why : "cannot read");
		dump_free(&d);
		return 2;
	}
	if (cf.crc != d.h.case_crc) {
		fprintf(stderr, "tosdiff: refusing: %s carries case table CRC "
		        "%08X, %s is %08X\n", d.label, d.h.case_crc,
		        basename_of(cases_path), cf.crc);
		dump_free(&d);
		return 2;
	}
	if (!(cf.calls && (cf.calls->unit_token || cf.calls->prog_ext))) {
		printf("profile check, %s: %s leaves no value to the profile\n",
		       d.label, basename_of(cases_path));
		dump_free(&d);
		return 0;
	}
	rc = profile_check(&cf, &d);
	dump_free(&d);
	return rc == 0 ? 0 : 2;
}

/* ------------------------------------------------------------------ */
/* compare                                                             */
/* ------------------------------------------------------------------ */

static uint32_t field_get(const uint8_t *rec, const struct td_field *f,
                          uint16_t idx)
{
	const uint8_t *p = rec + f->off + (size_t)idx * f->width;

	switch (f->width) {
	case 1:  return (uint32_t)p[0];
	case 2:  return (uint32_t)td_load_be16(p);
	default: return td_load_be32(p);
	}
}

static void print_value(const struct td_field *f, uint32_t v)
{
	switch (f->width) {
	case 1:
		printf("0x%02X", (unsigned)v);
		break;
	case 2:
		if (f->is_signed)
			printf("0x%04X (%d)", (unsigned)v, (int)(int16_t)(uint16_t)v);
		else
			printf("0x%04X", (unsigned)v);
		break;
	default:
		if (f->is_signed)
			printf("0x%08X (%ld)", (unsigned)v, (long)(int32_t)v);
		else
			printf("0x%08X", (unsigned)v);
		break;
	}
}

static void print_case_header(const struct td_casefile *cf, uint16_t case_id,
                              uint16_t opcode, int *printed)
{
	const char *c;

	if (*printed)
		return;
	c = td_casefile_comment(cf, case_id);
	printf("\ncase %u  opcode %u%s%s\n", case_id, opcode, *c ? "  " : "", c);
	*printed = 1;
}

/*
 * The address check, per dump: every cell of every address-class field
 * must be below TD_ADDR_LIMIT (record.h; TASK/MEM11.md).  Its own verdict,
 * reported per side and per cell, never folded into "cases differ".  A dump
 * whose header does not state pointer width and word order (format 2) is
 * not read at all -- reading it would mean guessing both -- and its summary
 * says "not checkable".
 */
struct addr_check {
	unsigned long checked;
	unsigned long violations;
	unsigned long fields;      /* address fields met, for format 2 */
};

static void addr_check_side(const struct td_dump *d, const uint8_t *rec,
                            const struct td_field *f, struct addr_check *ac,
                            int label_w, const struct td_casefile *cf,
                            uint16_t case_id, uint16_t opcode, int *printed)
{
	uint16_t n, cells, words;

	ac->fields++;
	cells = td_addr_cell_count(f, &d->h);
	words = td_addr_cell_words(f, &d->h);
	for (n = 0; n < cells; n++) {
		uint64_t v = td_addr_cell_value(rec, f, &d->h, n);
		unsigned w0 = (unsigned)(f->first + n * words);
		char name[48];

		ac->checked++;
		if (td_addr_ok(v))
			continue;
		ac->violations++;
		print_case_header(cf, case_id, opcode, printed);
		snprintf(name, sizeof name, "%s[%u..%u]", f->name, w0,
		         w0 + words - 1u);
		printf("    %-24s ADDRESS %-*s = 0x%0*llX, not < 0x%08lX\n", name,
		       label_w, d->label, (int)(words * 4u),
		       (unsigned long long)v, (unsigned long)TD_ADDR_LIMIT);
	}
}

static void addr_check_summary(const struct td_dump *d,
                               const struct addr_check *ac)
{
	if (ac->fields == 0)
		return;   /* the area has no address field */
	if (!td_header_states_ptr(&d->h)) {
		printf("address check, %s: not checkable -- format %u states no "
		       "pointer width or word order (%lu address fields unread)\n",
		       d->label, d->h.version, ac->fields);
		return;
	}
	printf("address check, %s: format %u, pointer %u bytes, %s; "
	       "%lu address cells checked, %lu not < 0x%08lX\n",
	       d->label, d->h.version, d->h.ptr_width,
	       word_order_name(d->h.word_order), ac->checked, ac->violations,
	       (unsigned long)TD_ADDR_LIMIT);
}

/*
 * The device check, per dump: a field of class device (record.h) is never
 * compared between the two dumps.  On each side alone its WORD must be a
 * plane count and the same in every record.  Its own verdict, like the
 * address check; it needs no word order, so it runs on a format 2 dump too.
 */
struct device_check {
	const struct td_field *field;       /* the area's device field, or NULL */
	uint16_t               first;       /* its value in the first record     */
	unsigned long          checked;
	unsigned long          violations;
};

static void device_check_side(const struct td_dump *d, const uint8_t *rec,
                              const struct td_field *f,
                              struct device_check *dc, int label_w,
                              const struct td_casefile *cf, uint16_t case_id,
                              uint16_t opcode, int *printed)
{
	uint16_t v = td_load_be16(rec + f->off);
	char name[48];

	if (dc->checked++ == 0) {
		dc->field = f;
		dc->first = v;
	}
	if (td_device_ok(v) && v == dc->first)
		return;
	dc->violations++;
	print_case_header(cf, case_id, opcode, printed);
	snprintf(name, sizeof name, "%s[%u]", f->name, (unsigned)f->first);
	printf("    %-24s DEVICE %-*s = ", name, label_w, d->label);
	print_value(f, v);
	if (!td_device_ok(v))
		printf(", not 1, 2, 4, 8, 16 or 32\n");
	else
		printf(", but %u in the first record\n", (unsigned)dc->first);
}

static void device_check_summary(const struct td_dump *d,
                                 const struct device_check *dc)
{
	if (dc->checked == 0)
		return;   /* the area has no device field */
	printf("device cell %s[%u] (ap_planes), %s: %u", dc->field->name,
	       (unsigned)dc->field->first, d->label, (unsigned)dc->first);
	if (dc->violations)
		printf(" in the first record; %lu of %lu records fail the check",
		       dc->violations, dc->checked);
	printf("\n");
}

/*
 * The kept check, per dump: a relational property within ONE side, like the
 * address check.  The raster frame records the MFDB pointer slots twice,
 * after the call (contrl_mfdb) and as they stood going in
 * (contrl_before_mfdb).  The VDI reads the two MFDB pointers and must not
 * write them: every address cell after the call must equal its twin before
 * the call.  The two values come from the same run of the same dumper, so
 * -- unlike a comparison across two machines -- their equality measures the
 * API, not the linker.
 *
 * The table names the pair; the cells come from the descriptors
 * (td_addr_cell_count / td_addr_cell_value), so the check follows the
 * dump's own pointer width and word order: contrl[7..8] and [9..10] on a
 * four-byte m68k, contrl[7..10] and [11..14] on an eight-byte AArch64.  Like
 * the address check it needs a format 3 header, and a format 2 dump is
 * reported as not checkable.  A violation is its own verdict, never folded
 * into "cases differ".
 */
struct kept_pair {
	uint16_t    area;
	const char *after;    /* address field, recorded after the call   */
	const char *before;   /* its twin, recorded before the call       */
};

static const struct kept_pair kept_pairs[] = {
	{ TD_AREA_RASTER, "contrl_mfdb", "contrl_before_mfdb" },
	{ TD_AREA_RASTER32, "contrl_mfdb", "contrl_before_mfdb" },
	{ 0, NULL, NULL }
};

/* At most this many pairs per area; kept_resolve refuses more. */
#define KEPT_MAX 4

struct kept_field {
	const struct td_field *after;
	const struct td_field *before;
};

static const struct td_field *field_by_name(const struct td_field *fields,
                                            const char *name)
{
	for (; fields->name; fields++)
		if (strcmp(fields->name, name) == 0)
			return fields;
	return NULL;
}

/*
 * The pairs of `area`, resolved against its descriptors.  Returns the number
 * of pairs, or -1 when a pair does not resolve to two address fields of the
 * same shape -- a renamed or reshaped descriptor must stop the comparison,
 * not switch the check off without a word.
 */
static int kept_resolve(uint16_t area, const struct td_field *fields,
                        struct kept_field *out)
{
	const struct kept_pair *p;
	int n = 0;

	for (p = kept_pairs; p->after; p++) {
		const struct td_field *fa, *fb;

		if (p->area != area)
			continue;
		fa = field_by_name(fields, p->after);
		fb = field_by_name(fields, p->before);
		if (!fa || !fb || n >= KEPT_MAX ||
		    fa->compare != TD_FIELD_ADDRESS ||
		    fb->compare != TD_FIELD_ADDRESS ||
		    fa->addr_cell != fb->addr_cell || fa->count != fb->count ||
		    fa->width != fb->width) {
			fprintf(stderr,
			        "tosdiff: refusing: kept check %s / %s does not "
			        "resolve to two address fields of one shape in area %s\n",
			        p->after, p->before, td_area_name(area));
			return -1;
		}
		out[n].after  = fa;
		out[n].before = fb;
		n++;
	}
	return n;
}

struct kept_check {
	unsigned long checked;
	unsigned long changed;
};

static void kept_check_side(const struct td_dump *d, const uint8_t *rec,
                            const struct kept_field *k, struct kept_check *kc,
                            int label_w, const struct td_casefile *cf,
                            uint16_t case_id, uint16_t opcode, int *printed)
{
	uint16_t n, cells, words;

	cells = td_addr_cell_count(k->after, &d->h);   /* 0 on format 2 */
	words = td_addr_cell_words(k->after, &d->h);
	for (n = 0; n < cells; n++) {
		uint64_t va = td_addr_cell_value(rec, k->after, &d->h, n);
		uint64_t vb = td_addr_cell_value(rec, k->before, &d->h, n);
		unsigned w0 = (unsigned)(k->after->first + n * words);
		char name[48];

		kc->checked++;
		if (va == vb)
			continue;
		kc->changed++;
		print_case_header(cf, case_id, opcode, printed);
		snprintf(name, sizeof name, "%s[%u..%u]", k->after->name, w0,
		         w0 + words - 1u);
		printf("    %-24s KEPT %-*s = 0x%0*llX, before the call 0x%0*llX\n",
		       name, label_w, d->label, (int)(words * 4u),
		       (unsigned long long)va, (int)(words * 4u),
		       (unsigned long long)vb);
	}
}

static void kept_check_summary(const struct td_dump *d,
                               const struct kept_field *k, int nkept,
                               const struct kept_check *kc)
{
	int i;

	for (i = 0; i < nkept; i++) {
		if (!td_header_states_ptr(&d->h))
			printf("kept check, %s: not checkable -- format %u states no "
			       "pointer width or word order (%s against %s unread)\n",
			       d->label, d->h.version, k[i].after->name,
			       k[i].before->name);
		else
			printf("kept check, %s: format %u; %s against %s, %lu cells "
			       "checked, %lu changed by the call\n",
			       d->label, d->h.version, k[i].after->name,
			       k[i].before->name, kc[i].checked, kc[i].changed);
	}
}

/*
 * The call areas (BIOS / XBIOS / GEMDOS): `ret` is judged by the case's
 * retclass column (docs/TOS-REFERENCE-DUMPER.md section 6), on the 64-bit
 * return register ret_hi:ret (section 3) cut to the class width.
 */
static int is_call_area(uint16_t area)
{
	return area == TD_AREA_BIOS || area == TD_AREA_XBIOS ||
	       area == TD_AREA_GEMDOS;
}

static int64_t call_ret(const uint8_t *rec, uint8_t width)
{
	uint64_t v = ((uint64_t)td_load_be32(rec + TD_CALL_OFF_RET_HI) << 32) |
	             (uint64_t)td_load_be32(rec + TD_CALL_OFF_RET);

	switch (width) {
	case TD_RET_WIDTH_WORD: return (int64_t)(int16_t)(uint16_t)(v & 0xFFFFu);
	case TD_RET_WIDTH_BYTE: return (int64_t)(int8_t)(uint8_t)(v & 0xFFu);
	default:                return (int64_t)v;   /* LONG: the register */
	}
}

static void print_ret(int64_t v, uint8_t width)
{
	switch (width) {
	case TD_RET_WIDTH_WORD:
		printf("0x%04X (%d)", (unsigned)(uint16_t)v, (int)v);
		break;
	case TD_RET_WIDTH_BYTE:
		printf("0x%02X (%d)", (unsigned)(uint8_t)v, (int)v);
		break;
	default:
		printf("0x%016llX (%lld)", (unsigned long long)v, (long long)v);
		break;
	}
}

/* The per-side property of a class, or NULL when it holds. */
static const char *retclass_violation(uint8_t retclass, int64_t v)
{
	switch (retclass) {
	case TD_RET_NONZERO:
		return v == 0 ? "is zero" : NULL;
	case TD_RET_HANDLE:
		return v < 0 ? "is negative" : NULL;
	case TD_RET_PTR_RAM:
		/* non-zero, TD_PTR_LOW <= v < TD_ADDR_LIMIT, even: one rule
		 * with the runner's "r:" read (record.h, TASK/TOOL11.md) */
		return td_ptr_ram_violation((uint64_t)v);
	default:
		return NULL;
	}
}

/* A cookie tag as its four characters, or as a number when one of them
 * is not printable. */
static void print_tag(uint32_t tag)
{
	int i, ok = 1;

	for (i = 0; i < 4; i++) {
		uint8_t ch = (uint8_t)(tag >> (24 - 8 * i));

		if (ch < 0x21 || ch > 0x7E)
			ok = 0;
	}
	if (!ok) {
		printf("0x%08lX", (unsigned long)tag);
		return;
	}
	for (i = 0; i < 4; i++)
		putchar((int)(uint8_t)(tag >> (24 - 8 * i)));
}

static void print_call_case_header(const struct td_casefile *cf,
                                   uint16_t case_id, const uint8_t *rec,
                                   int *printed)
{
	const char *c;

	if (*printed)
		return;
	c = td_casefile_comment(cf, case_id);
	if (td_load_be16(rec + TD_CALL_OFF_TRAP) == TD_CALL_TRAP_JAR) {
		/* a jar case (TOOL18) names its cookie, not a trap */
		printf("\ncase %u  jar ", case_id);
		if (td_load_be16(rec + TD_CALL_OFF_OPCODE) == TD_JAR_FN_ALL)
			printf("*");
		else
			print_tag(td_load_be32(rec + TD_CALL_OFF_ARGS));
		printf("%s%s\n", *c ? "  " : "", c);
		*printed = 1;
		return;
	}
	if (td_load_be16(rec + TD_CALL_OFF_TRAP) == TD_CALL_TRAP_PEEK) {
		/* a peek case (BIOS21) names its cell, not a trap */
		printf("\ncase %u  peek $%03lX:%u%s%s\n", case_id,
		       (unsigned long)td_load_be32(rec + TD_CALL_OFF_ARGS),
		       td_load_be16(rec + TD_CALL_OFF_OPCODE), *c ? "  " : "", c);
		*printed = 1;
		return;
	}
	printf("\ncase %u  trap %u function 0x%02X%s%s\n", case_id,
	       td_load_be16(rec + TD_CALL_OFF_TRAP),
	       td_load_be16(rec + TD_CALL_OFF_OPCODE), *c ? "  " : "", c);
	*printed = 1;
}

/* Judge one record's `ret` by its retclass.  Returns 1 when the case
 * differs on account of it. */
static int retclass_check(const struct td_casefile *cf, uint16_t index,
                          const struct td_dump *a, const uint8_t *ra,
                          const struct td_dump *b, const uint8_t *rb,
                          int label_w, uint16_t case_id, int *printed,
                          int nsides)
{
	uint8_t cls = cf->retclass[index], w = cf->retwidth[index];
	int64_t va = call_ret(ra, w), vb = call_ret(rb, w);
	const char *why;
	int differs = 0, side;

	if (cls == TD_RET_IGNORE)
		return 0;
	if (cls == TD_RET_EXACT) {
		if (va == vb)
			return 0;
		print_call_case_header(cf, case_id, ra, printed);
		printf("    %-24s %-7s %-*s = ", "ret", "EXACT", label_w, a->label);
		print_ret(va, w);
		printf("   %-*s = ", label_w, b->label);
		print_ret(vb, w);
		printf("\n");
		return 1;
	}
	for (side = 0; side < nsides; side++) {
		const struct td_dump *d = side ? b : a;
		int64_t v = side ? vb : va;

		why = retclass_violation(cls, v);
		if (!why)
			continue;
		print_call_case_header(cf, case_id, ra, printed);
		/* hex only, like an address verdict: the property is about the
		 * bit pattern, not the number */
		printf("    %-24s %s %-*s = ", "ret", td_retclass_name(cls),
		       label_w, d->label);
		if (w == TD_RET_WIDTH_WORD)
			printf("0x%04X", (unsigned)(uint16_t)v);
		else if (w == TD_RET_WIDTH_BYTE)
			printf("0x%02X", (unsigned)(uint8_t)v);
		else
			printf("0x%016llX", (unsigned long long)v);
		printf(", %s\n", why);
		differs = 1;
	}
	return differs;
}

/*
 * A jar case (TOOL18; docs/TOS-REFERENCE-DUMPER.md section 6, "The cookie
 * jar"; tosdump.h, "A JAR CASE").  ret_hi:ret is the cookie's value,
 * zero-extended, or TD_JAR_ABSENT -- a present value has no high half, so
 * the high half alone tells the two apart.  jar:* holds the number of
 * entries and, in its capture, the tags in order.  Judged here instead of
 * by retclass_check; jar:*'s capture is not compared byte-wise.
 * Returns 1 when the case differs.
 */
static int is_jar(const struct td_casefile *cf, uint16_t index)
{
	return cf->calls && index < cf->calls->count &&
	       cf->calls->cases[index].trap == TD_CALL_TRAP_JAR;
}

static uint64_t jar_ret(const uint8_t *rec)
{
	return ((uint64_t)td_load_be32(rec + TD_CALL_OFF_RET_HI) << 32) |
	       (uint64_t)td_load_be32(rec + TD_CALL_OFF_RET);
}

static int jar_absent(uint64_t v)
{
	return (v >> 32) != 0;
}

static void print_jar_value(uint64_t v)
{
	if (jar_absent(v))
		printf("absent");
	else
		printf("0x%08lX", (unsigned long)v);
}

static void print_jar_tags(const uint8_t *rec)
{
	uint64_t v = jar_ret(rec);
	uint64_t i, n;

	if (jar_absent(v)) {
		printf("no jar (_p_cookies is 0)\n");
		return;
	}
	n = v < TD_JAR_TAGS_MAX ? v : TD_JAR_TAGS_MAX;
	printf("%lu:", (unsigned long)v);
	for (i = 0; i < n; i++) {
		putchar(' ');
		print_tag(td_load_be32(rec + TD_CALL_OFF_CAPTURE + i * 4));
	}
	if (v > n)
		printf(" ...");
	printf("\n");
}

static int jar_check(const struct td_casefile *cf, uint16_t index,
                     const struct td_dump *a, const uint8_t *ra,
                     const struct td_dump *b, const uint8_t *rb,
                     int label_w, uint16_t case_id, int *printed,
                     int nsides)
{
	const struct td_call_case *c = &cf->calls->cases[index];
	uint64_t va = jar_ret(ra), vb = jar_ret(rb);
	int differs = 0, side;

	if (c->opcode == TD_JAR_FN_ALL) {
		/* EXACT: the count and the tags, in order */
		if (nsides == 1 ||
		    (va == vb && memcmp(ra + TD_CALL_OFF_CAPTURE,
		                        rb + TD_CALL_OFF_CAPTURE,
		                        TD_CALL_CAPTURE_LEN) == 0))
			return 0;
		print_call_case_header(cf, case_id, ra, printed);
		printf("    %-24s %-7s %-*s = ", "jar", "EXACT", label_w, a->label);
		print_jar_tags(ra);
		printf("    %-24s %-7s %-*s = ", "", "", label_w, b->label);
		print_jar_tags(rb);
		return 1;
	}
	if (c->retclass == TD_RET_EXACT) {
		if (nsides == 1 || va == vb)
			return 0;
		print_call_case_header(cf, case_id, ra, printed);
		printf("    %-24s %-7s %-*s = ", "cookie", "EXACT", label_w,
		       a->label);
		print_jar_value(va);
		printf("   %-*s = ", label_w, b->label);
		print_jar_value(vb);
		printf("\n");
		return 1;
	}
	for (side = 0; side < nsides; side++) {
		const struct td_dump *d = side ? b : a;
		uint64_t v = side ? vb : va;
		const char *why;

		if (c->retclass == TD_RET_ABSENT)
			why = jar_absent(v) ? NULL : "present";
		else if (jar_absent(v))
			why = "not in the jar";
		else
			why = retclass_violation(c->retclass, (int64_t)v);
		if (!why)
			continue;
		print_call_case_header(cf, case_id, ra, printed);
		printf("    %-24s %s %-*s = ", "cookie",
		       td_retclass_name(c->retclass), label_w, d->label);
		if (jar_absent(v))
			printf("%s\n", why);
		else
			printf("0x%08lX, %s\n", (unsigned long)v, why);
		differs = 1;
	}
	return differs;
}

/*
 * A MONOTONE peek case (BIOS21; docs/TOS-REFERENCE-DUMPER.md section 6,
 * "System variables: the peek case"; tosdump.h, "A PEEK CASE").  ret holds
 * the counter's first read, capture[0..3] the second, after
 * TD_PEEK_MONO_VSYNCS Vsync calls.  Judged on each side alone, never by
 * value between the dumps (two machines count from different starts): the
 * second read must be later than the first by 1 .. 0x7FFFFFFF modulo 2^32
 * -- 0 is a counter that stands, more is one that went back.  The capture
 * is not compared byte-wise.  Returns 1 when the case differs.
 */
static int is_peek_monotone(const struct td_casefile *cf, uint16_t index)
{
	return cf->calls && index < cf->calls->count &&
	       cf->calls->cases[index].trap == TD_CALL_TRAP_PEEK &&
	       cf->calls->cases[index].retclass == TD_RET_MONOTONE;
}

static int monotone_check(const struct td_casefile *cf,
                          const struct td_dump *a, const uint8_t *ra,
                          const struct td_dump *b, const uint8_t *rb,
                          int label_w, uint16_t case_id, int *printed,
                          int nsides)
{
	int differs = 0, side;

	for (side = 0; side < nsides; side++) {
		const struct td_dump *d = side ? b : a;
		const uint8_t *r = side ? rb : ra;
		uint32_t v1 = td_load_be32(r + TD_CALL_OFF_RET);
		uint32_t v2 = td_load_be32(r + TD_CALL_OFF_CAPTURE);
		uint32_t delta = v2 - v1;
		const char *why = NULL;

		if (td_load_be32(r + TD_CALL_OFF_RET_HI) != 0)
			why = "has a high half";
		else if (delta == 0)
			why = "did not advance";
		else if (delta >= 0x80000000uL)
			why = "went back";
		if (!why)
			continue;
		print_call_case_header(cf, case_id, ra, printed);
		printf("    %-24s %s %-*s = 0x%08lX then 0x%08lX, %s\n", "cell",
		       "MONOTONE", label_w, d->label, (unsigned long)v1,
		       (unsigned long)v2, why);
		differs = 1;
	}
	return differs;
}

/*
 * A layout capture (TOOL16; docs/TOS-REFERENCE-DUMPER.md section 6,
 * "Structures behind a pointer"): the capture holds one 64-bit slot per
 * field of the case's layout, and each slot is judged by the field's class
 * from the table -- EXACT by value between the two dumps, NONZERO / HANDLE
 * / PTR_RAM on each side, IGNORE not at all.  A slot the runner did not
 * read (TD_LAYOUT_NOREAD) is printed with its reason; for a per-side class
 * it is a violation of its own, for EXACT a value like any other.  The
 * bytes after the last slot are compared by value (they keep the poison).
 * Returns 1 when the case differs on account of a slot.
 */
static uint64_t slot_get(const uint8_t *rec, int i)
{
	const uint8_t *p = rec + TD_CALL_OFF_CAPTURE + i * TD_LAYOUT_SLOT_BYTES;

	return ((uint64_t)td_load_be32(p) << 32) | (uint64_t)td_load_be32(p + 4);
}

static uint8_t slot_noread(uint64_t v)
{
	uint64_t r = v - TD_LAYOUT_NOREAD_BASE;

	return (v >= TD_LAYOUT_NOREAD_BASE && r >= 1 && r <= TD_NOREAD_MAX)
	       ? (uint8_t)r : 0;
}

static void print_slot(uint64_t v)
{
	uint8_t r = slot_noread(v);

	if (r)
		printf("not read (%s)", td_layout_noread_text(r));
	else
		printf("0x%016llX", (unsigned long long)v);
}

static int layout_check(const struct td_casefile *cf, uint16_t index,
                        const struct td_dump *a, const uint8_t *ra,
                        const struct td_dump *b, const uint8_t *rb,
                        int label_w, uint16_t case_id, int *printed,
                        int nsides)
{
	const struct td_call_case *c = &cf->calls->cases[index];
	const struct td_layout *l = &cf->calls->layouts[c->cap_layout - 1];
	int differs = 0, i, side;
	unsigned k;

	for (i = 0; i < (int)l->nslots; i++) {
		const struct td_layout_slot *s = &l->slot[i];
		uint64_t va = slot_get(ra, i), vb = slot_get(rb, i);
		char name[TD_LAYOUT_NAME_LEN + TD_LAYOUT_PATH_LEN + 1];

		snprintf(name, sizeof name, "%s:%s", l->name, s->name);
		if (s->cls == TD_RET_IGNORE)
			continue;
		if (s->cls == TD_RET_EXACT) {
			if (nsides == 1 || va == vb)
				continue;
			print_call_case_header(cf, case_id, ra, printed);
			printf("    %-24s %-7s %-*s = ", name, "EXACT", label_w,
			       a->label);
			print_slot(va);
			printf("   %-*s = ", label_w, b->label);
			print_slot(vb);
			printf("\n");
			differs = 1;
			continue;
		}
		for (side = 0; side < nsides; side++) {
			const struct td_dump *d = side ? b : a;
			uint64_t v = side ? vb : va;
			const char *why = NULL;

			if (slot_noread(v))
				why = td_layout_noread_text(slot_noread(v));
			else
				why = retclass_violation(s->cls, (int64_t)v);
			if (!why)
				continue;
			print_call_case_header(cf, case_id, ra, printed);
			printf("    %-24s %s %-*s = ", name, td_retclass_name(s->cls),
			       label_w, d->label);
			if (slot_noread(v))
				printf("not read, %s\n", why);
			else
				printf("0x%016llX, %s\n", (unsigned long long)v, why);
			differs = 1;
		}
	}
	if (nsides == 1)
		return differs;
	for (k = (unsigned)l->nslots * TD_LAYOUT_SLOT_BYTES;
	     k < TD_CALL_CAPTURE_LEN; k++) {
		uint8_t xa = ra[TD_CALL_OFF_CAPTURE + k];
		uint8_t xb = rb[TD_CALL_OFF_CAPTURE + k];

		if (xa == xb)
			continue;
		print_call_case_header(cf, case_id, ra, printed);
		printf("    capture[%u]%*s%-*s = 0x%02X   %-*s = 0x%02X  (after "
		       "the layout's slots)\n", k, 10, "", label_w, a->label, xa,
		       label_w, b->label, xb);
		differs = 1;
	}
	return differs;
}

static int has_layout(const struct td_casefile *cf, uint16_t index)
{
	return cf->calls && index < cf->calls->count &&
	       cf->calls->cases[index].cap_layout != 0;
}

/*
 * Compare A against B, or -- `single`, the self-check -- judge A alone: B is
 * then the same file and only A's side of each relational rule runs.
 */
static int cmd_compare(const char *cases_path, const char *a_path,
                       const char *b_path, int single)
{
	struct td_casefile cf;
	struct td_dump a, b;
	const struct td_field *fields;
	const char *why = NULL;
	struct addr_check acheck_a, acheck_b;
	struct device_check dcheck_a, dcheck_b;
	struct kept_field kept[KEPT_MAX];
	struct kept_check kcheck_a[KEPT_MAX], kcheck_b[KEPT_MAX];
	unsigned long kept_changed = 0;
	uint16_t rec, differing = 0;
	int label_w, nkept, ki;

	memset(&acheck_a, 0, sizeof acheck_a);
	memset(&acheck_b, 0, sizeof acheck_b);
	memset(&dcheck_a, 0, sizeof dcheck_a);
	memset(&dcheck_b, 0, sizeof dcheck_b);
	memset(kcheck_a, 0, sizeof kcheck_a);
	memset(kcheck_b, 0, sizeof kcheck_b);

	/* The dumps come first: the case table's comment column is per area
	 * (casefile.h), and the area is the dump's to state, not the caller's
	 * to guess from a file name. */
	if (dump_load(&a, a_path) != 0)
		return 2;
	if (dump_load(&b, b_path) != 0) {
		dump_free(&a);
		return 2;
	}
	if (td_casefile_read(&cf, cases_path, a.h.area, &why) != 0) {
		fprintf(stderr, "tosdiff: %s: %s\n", cases_path,
		        why ? why : "cannot read");
		dump_free(&a);
		dump_free(&b);
		return 2;
	}

	/* Spec section 3: refuse rather than compare files that cannot be
	 * compared.  Comparing dumps from different case tables silently
	 * produces nonsense. */
	if (a.h.area != b.h.area) {
		fprintf(stderr, "tosdiff: refusing: %s is area %s, %s is area %s\n",
		        a.label, td_area_name(a.h.area),
		        b.label, td_area_name(b.h.area));
		goto refuse;
	}
	if (a.h.record_size != b.h.record_size) {
		fprintf(stderr, "tosdiff: refusing: record size %u vs %u\n",
		        a.h.record_size, b.h.record_size);
		goto refuse;
	}
	if (a.h.version != b.h.version) {
		/* Format 3 states pointer width and word order, format 2 does
		 * not: the address check would run on one side and not the
		 * other, and a format 2 side cannot be made to say.  Re-record
		 * it instead (docs/TOS-REFERENCE-DUMPER.md section 3). */
		fprintf(stderr,
		        "tosdiff: refusing: %s is format %u, %s is format %u -- "
		        "dumps of different formats are not compared; re-record "
		        "the older one\n",
		        a.label, a.h.version, b.label, b.h.version);
		goto refuse;
	}
	if (a.h.case_crc != b.h.case_crc) {
		fprintf(stderr,
		        "tosdiff: refusing: case table CRC %08X vs %08X -- the two "
		        "dumps were not produced from the same table\n",
		        a.h.case_crc, b.h.case_crc);
		goto refuse;
	}
	if (a.h.case_crc != cf.crc) {
		fprintf(stderr,
		        "tosdiff: refusing: both dumps carry case table CRC %08X, "
		        "%s is %08X\n",
		        a.h.case_crc, basename_of(cases_path), cf.crc);
		goto refuse;
	}
	if (a.h.record_count != b.h.record_count) {
		fprintf(stderr, "tosdiff: refusing: %u records vs %u\n",
		        a.h.record_count, b.h.record_count);
		goto refuse;
	}

	/* A value the table leaves to the profile (TOOL19): each side's LOG
	 * must record its own profile's, or nothing is compared. */
	if (profile_check(&cf, &a) != 0)
		goto refuse;
	if (!single && profile_check(&cf, &b) != 0)
		goto refuse;

	fields = td_area_fields(a.h.area);
	if (!fields) {
		fprintf(stderr, "tosdiff: refusing: no field table for area %u\n",
		        a.h.area);
		goto refuse;
	}
	nkept = kept_resolve(a.h.area, fields, kept);
	if (nkept < 0)
		goto refuse;

	label_w = (int)strlen(a.label);
	if ((int)strlen(b.label) > label_w)
		label_w = (int)strlen(b.label);

	if (single)
		printf("self-check %s -- area %s, %u cases from %s\n", a.label,
		       td_area_name(a.h.area), a.h.record_count,
		       basename_of(cases_path));
	else
		printf("%s vs %s -- area %s, %u cases from %s\n",
		       a.label, b.label, td_area_name(a.h.area), a.h.record_count,
		       basename_of(cases_path));
	/* Only NewTOS writes the wide raster area (tosdump.h): neither side
	 * is an oracle dump, and the report says so before any difference. */
	if (a.h.area == TD_AREA_RASTER32)
		printf("NewTOS contract (ADR-038, 32-plane setting): no oracle; "
		       "a difference is against a NewTOS baseline\n");

	for (rec = 0; rec < a.h.record_count; rec++) {
		const uint8_t *ra = record_at(&a, rec);
		const uint8_t *rb = record_at(&b, rec);
		uint16_t case_id = record_case_id(&a, rec);
		int printed_header = 0, value_differs = 0;
		int fi;

		if (record_case_id(&b, rec) != case_id) {
			fprintf(stderr,
			        "tosdiff: refusing: record %u is case %u in %s but case "
			        "%u in %s\n",
			        rec, case_id, a.label, record_case_id(&b, rec), b.label);
			goto refuse;
		}

		/* The retclass is the case table's, by position: the record must
		 * be the case the table has there. */
		if (is_call_area(a.h.area) && cf.line[rec] != case_id) {
			fprintf(stderr,
			        "tosdiff: refusing: record %u is case %u, %s has case %u "
			        "on that position\n", rec, case_id,
			        basename_of(cases_path), cf.line[rec]);
			goto refuse;
		}

		/* A call area: `ret` is judged by the case's retclass, not by
		 * value (docs/TOS-REFERENCE-DUMPER.md section 6). */
		if (is_call_area(a.h.area) && is_jar(&cf, rec)) {
			/* a jar case (TOOL18): its own rule, below */
			if (jar_check(&cf, rec, &a, ra, &b, rb, label_w, case_id,
			              &printed_header, single ? 1 : 2))
				value_differs = 1;
		} else if (is_call_area(a.h.area) && is_peek_monotone(&cf, rec)) {
			/* a counter (BIOS21): its two reads, on each side */
			if (monotone_check(&cf, &a, ra, &b, rb, label_w, case_id,
			                   &printed_header, single ? 1 : 2))
				value_differs = 1;
		} else if (is_call_area(a.h.area) &&
		           retclass_check(&cf, rec, &a, ra, &b, rb, label_w,
		                          case_id, &printed_header,
		                          single ? 1 : 2)) {
			value_differs = 1;
		}
		/* A layout capture (TOOL16): slot by slot, by the field's class
		 * -- the capture field below is then not compared byte-wise. */
		if (is_call_area(a.h.area) && has_layout(&cf, rec) &&
		    layout_check(&cf, rec, &a, ra, &b, rb, label_w, case_id,
		                 &printed_header, single ? 1 : 2))
			value_differs = 1;

		for (fi = 0; fields[fi].name; fi++) {
			const struct td_field *f = &fields[fi];
			uint16_t idx, cells;

			if (is_call_area(a.h.area) && f->off == TD_CALL_OFF_RET)
				continue;   /* judged above */
			if (is_call_area(a.h.area) && f->off == TD_CALL_OFF_CAPTURE &&
			    has_layout(&cf, rec))
				continue;   /* slot by slot, above */
			if (is_call_area(a.h.area) && f->off == TD_CALL_OFF_CAPTURE &&
			    is_jar(&cf, rec) &&
			    cf.calls->cases[rec].opcode == TD_JAR_FN_ALL)
				continue;   /* the tags, in jar_check */
			if (is_call_area(a.h.area) && f->off == TD_CALL_OFF_CAPTURE &&
			    is_peek_monotone(&cf, rec))
				continue;   /* the second read, in monotone_check */

			/* Field class address: never compared by value -- the two
			 * values cannot be equal by construction, so a difference
			 * would measure the linker rather than the API.  Each
			 * side's cells are checked against the relational
			 * property instead (record.h). */
			if (f->compare == TD_FIELD_ADDRESS) {
				addr_check_side(&a, ra, f, &acheck_a, label_w, &cf,
				                case_id, record_opcode(&a, rec),
				                &printed_header);
				if (!single)
					addr_check_side(&b, rb, f, &acheck_b, label_w, &cf,
					                case_id, record_opcode(&a, rec),
					                &printed_header);
				continue;
			}

			/* Field class device: the machine's own parameter, never
			 * compared between the dumps; each side checked alone. */
			if (f->compare == TD_FIELD_DEVICE) {
				device_check_side(&a, ra, f, &dcheck_a, label_w, &cf,
				                  case_id, record_opcode(&a, rec),
				                  &printed_header);
				if (!single)
					device_check_side(&b, rb, f, &dcheck_b, label_w,
					                  &cf, case_id,
					                  record_opcode(&a, rec),
					                  &printed_header);
				continue;
			}

			/* A LONG value field: LONG by LONG, each side put together
			 * by its own word order.  Without one (format 2) there are
			 * no cells and the WORDs are compared below. */
			cells = td_long_cell_count(f, &a.h);
			for (idx = 0; idx < cells; idx++) {
				uint32_t va = (uint32_t)td_addr_cell_value(ra, f,
				                                           &a.h, idx);
				uint32_t vb = (uint32_t)td_addr_cell_value(rb, f,
				                                           &b.h, idx);
				unsigned w0 = (unsigned)f->first + idx * 2u;
				char name[48];

				if (va == vb)
					continue;
				print_case_header(&cf, case_id, record_opcode(&a, rec),
				                  &printed_header);
				value_differs = 1;
				snprintf(name, sizeof name, "%s[%u..%u]", f->name, w0,
				         w0 + 1u);
				printf("    %-24s%-*s = 0x%08lX   %-*s = 0x%08lX\n", name,
				       label_w, a.label, (unsigned long)va, label_w,
				       b.label, (unsigned long)vb);
			}
			if (cells)
				continue;

			for (idx = 0; idx < f->count; idx++) {
				uint32_t va = field_get(ra, f, idx);
				uint32_t vb = field_get(rb, f, idx);

				if (va == vb)
					continue;

				if (is_call_area(a.h.area))
					print_call_case_header(&cf, case_id, ra,
					                       &printed_header);
				else
					print_case_header(&cf, case_id,
					                  record_opcode(&a, rec),
					                  &printed_header);
				value_differs = 1;
				printf("    %s[%u]", f->name, f->first + idx);
				printf("%*s", (int)(20 - strlen(f->name)) > 0
				              ? (int)(20 - strlen(f->name)) : 1, "");
				printf("%-*s = ", label_w, a.label);
				print_value(f, va);
				printf("   %-*s = ", label_w, b.label);
				print_value(f, vb);
				printf("\n");
			}
		}
		for (ki = 0; ki < nkept; ki++) {
			kept_check_side(&a, ra, &kept[ki], &kcheck_a[ki], label_w, &cf,
			                case_id, record_opcode(&a, rec), &printed_header);
			if (!single)
				kept_check_side(&b, rb, &kept[ki], &kcheck_b[ki], label_w,
				                &cf, case_id, record_opcode(&a, rec),
				                &printed_header);
		}
		if (value_differs)
			differing++;
	}

	if (single) {
		/* B is A: no value can differ, so every flagged case is a
		 * relational rule the oracle fails */
		addr_check_summary(&a, &acheck_a);
		device_check_summary(&a, &dcheck_a);
		kept_check_summary(&a, kept, nkept, kcheck_a);
		for (ki = 0; ki < nkept; ki++)
			kept_changed += kcheck_a[ki].changed;
		if (differing || acheck_a.violations || dcheck_a.violations ||
		    kept_changed)
			printf("\nself-check, %s: the oracle fails a rule -- %u "
			       "case(s) by retclass, %lu address cell(s), %lu device "
			       "cell(s), %lu kept cell(s); a bug in the rule or the case table (route: "
			       "Researcher), not a NewTOS finding\n", a.label,
			       differing, acheck_a.violations, dcheck_a.violations,
			       kept_changed);
		else
			printf("\nself-check, %s: the oracle passes every relational "
			       "rule (%u cases)\n", a.label, a.h.record_count);
		dump_free(&a);
		dump_free(&b);
		return (differing || acheck_a.violations || dcheck_a.violations ||
		        kept_changed) ? 1 : 0;
	}

	printf("\n%u of %u cases differ\n", differing, a.h.record_count);
	addr_check_summary(&a, &acheck_a);
	addr_check_summary(&b, &acheck_b);
	device_check_summary(&a, &dcheck_a);
	device_check_summary(&b, &dcheck_b);
	kept_check_summary(&a, kept, nkept, kcheck_a);
	kept_check_summary(&b, kept, nkept, kcheck_b);
	for (ki = 0; ki < nkept; ki++)
		kept_changed += kcheck_a[ki].changed + kcheck_b[ki].changed;
	dump_free(&a);
	dump_free(&b);
	return (differing || acheck_a.violations || acheck_b.violations ||
	        dcheck_a.violations || dcheck_b.violations || kept_changed)
	       ? 1 : 0;

refuse:
	dump_free(&a);
	dump_free(&b);
	return 2;
}

int main(int argc, char **argv)
{
	if (argc >= 3 && strcmp(argv[1], "--validate") == 0) {
		if (argc > 4) {
			fprintf(stderr, "usage: tosdiff --validate DUMP.BIN [CASES.TSV]\n");
			return 2;
		}
		return cmd_validate(argv[2], argc == 4 ? argv[3] : NULL);
	}
	if (argc == 4 && strcmp(argv[1], "--selfcheck") == 0)
		return cmd_compare(argv[2], argv[3], argv[3], 1);
	if (argc == 4 && strcmp(argv[1], "--check-profile") == 0)
		return cmd_check_profile(argv[2], argv[3]);
	if (argc == 4)
		return cmd_compare(argv[1], argv[2], argv[3], 0);

	fprintf(stderr,
	        "usage: tosdiff --validate DUMP.BIN [CASES.TSV]\n"
	        "       tosdiff --selfcheck CASES.TSV ORACLE.BIN\n"
	        "       tosdiff --check-profile CASES.TSV DUMP.BIN\n"
	        "       tosdiff CASES.TSV A.BIN B.BIN\n");
	return 2;
}
