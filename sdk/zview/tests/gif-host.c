/*
 * gif-host.c -- host harness for zView's GIF codec (TASK/ZVIEW06). It
 * #includes the gifldg.c under test (ZVIEW_GIFLDG_C, set by gif-host.sh) and
 * links the SDK's pinned giflib, built for the host with AddressSanitizer:
 * a double free or a write into a freed frame buffer stops the run.
 *
 * The test GIFs are made here with giflib's own encoder, no picture files:
 * a W x H image whose pixel stream (row order, or the interlaced pass order)
 * is cut after N pixels is encoded as one N x 1 line -- giflib then writes
 * its end code right after pixel N -- and the image descriptor is patched
 * back to W x H. Decoding then ends with D_GIF_ERR_EOF_TOO_SOON after N
 * pixels, as in the three files of GitHub #18 (N = W*H - 1). Truncated files
 * (the data stops inside the LZW stream) give D_GIF_ERR_READ_FAILED instead.
 *
 * Expected, per the overlay's header (sdk/zview/overlay/zview/plugins/gif/
 * gifldg.c): data that ends early -> reader_init() TRUE, the N decoded pixels
 * as encoded, every other pixel the background index's colour; any other
 * decode error -> reader_init() FALSE, no ASan report.
 *
 * Exit status: the number of failed checks (0 = all passed).
 */
#include ZVIEW_INTS_H

#define main gifldg_main
#include ZVIEW_GIFLDG_C
#undef main

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define W 40
#define H 30
#define BG 250					/* background index of the 8-bit files */

static int failures;
static const char *dir;

static void check(int ok, const char *name, const char *what)
{
	printf("%s %-22s %s\n", ok ? "ok  " : "FAIL", name, what);
	if (!ok)
		failures++;
}

/* row y of pass order position r (the order the pixels are stored in) */
static int stored_row(int r, int interlace)
{
	static const int off[4] = { 0, 4, 2, 1 }, jump[4] = { 8, 8, 4, 2 };
	int i, y;

	if (!interlace)
		return r;
	for (i = 0; i < 4; i++)
		for (y = off[i]; y < H; y += jump[i])
			if (r-- == 0)
				return y;
	return -1;
}

static int pixel(int x, int y, int mono)
{
	return mono ? 0 : 1 + (x * 7 + y * 13) % 200;	/* never BG / never the mono BG 1 */
}

static void colour(int c, int mono, uint8 rgb[3])
{
	if (mono) {
		rgb[0] = rgb[1] = rgb[2] = (uint8)(c ? 0 : 255);
		return;
	}
	rgb[0] = (uint8)c;
	rgb[1] = (uint8)(255 - c);
	rgb[2] = (uint8)((c * 7) & 255);
}

/* write <name>: W x H, the first npix pixels of the stored order, then the
 * end code; cut_at > 0 truncates the file to that many bytes. */
static const char *make_gif(const char *name, int interlace, int mono, int npix, long cut_at)
{
	static char path[1024];
	GifColorType cols[256];
	ColorMapObject *map;
	GifFileType *g;
	GifPixelType *line;
	int err, n = mono ? 2 : 256, r, x, k = 0;
	long pos;
	FILE *f;

	snprintf(path, sizeof path, "%s/%s", dir, name);
	for (r = 0; r < n; r++) {
		uint8 rgb[3];
		colour(r, mono, rgb);
		cols[r].Red = rgb[0]; cols[r].Green = rgb[1]; cols[r].Blue = rgb[2];
	}
	map = GifMakeMapObject(n, cols);
	line = malloc((size_t)W * H);
	for (r = 0; r < H; r++)
		for (x = 0; x < W; x++)
			line[k++] = (GifPixelType)pixel(x, stored_row(r, interlace), mono);
	g = EGifOpenFileName(path, false, &err);
	if (!g || EGifPutScreenDesc(g, W, H, mono ? 1 : 8, mono ? 1 : BG, map) == GIF_ERROR
	    || EGifPutImageDesc(g, 0, 0, npix, 1, interlace, NULL) == GIF_ERROR
	    || EGifPutLine(g, line, npix) == GIF_ERROR
	    || EGifCloseFile(g, &err) == GIF_ERROR) {
		fprintf(stderr, "gif-host: cannot write %s\n", path);
		exit(1);
	}
	free(line);
	GifFreeMapObject(map);

	/* image descriptor (no extensions): header 13 + global map 3*n */
	pos = 13 + 3L * n;
	f = fopen(path, "r+b");
	if (!f || fseek(f, pos, SEEK_SET) || fgetc(f) != 0x2c) {
		fprintf(stderr, "gif-host: no image descriptor in %s\n", path);
		exit(1);
	}
	fseek(f, pos + 5, SEEK_SET);
	fputc(W & 255, f); fputc(W >> 8, f); fputc(H & 255, f); fputc(H >> 8, f);
	fclose(f);
	if (cut_at > 0 && truncate(path, cut_at) != 0) {
		fprintf(stderr, "gif-host: cannot truncate %s\n", path);
		exit(1);
	}
	return path;
}

/* decode <path> through reader_init/reader_read/reader_quit; expect_ok:
 * reader_init() must return TRUE and every pixel must match (the first npix
 * of the stored order as encoded, the rest the background colour);
 * otherwise reader_init() must return FALSE. */
static void run(const char *name, const char *path, int interlace, int mono, int npix, int expect_ok)
{
	img_info info;
	uint8 buf[W * 3], want[3];
	int ok, y, x, bad = 0, filled = 0;
	char what[160];

	memset(&info, 0, sizeof info);
	info.background_color = 0xFFFFFF;
	info.thumbnail = 0;
	ok = reader_init(path, &info);
	if (!expect_ok) {
		check(!ok, name, "reader_init() FALSE (zView: \"doesn't support this image format\")");
		return;
	}
	if (!ok) {
		check(0, name, "reader_init() returned FALSE");
		return;
	}
	info.page_wanted = 0;
	for (y = 0; y < H; y++) {
		/* stored position of row y */
		int r = 0;
		while (stored_row(r, interlace) != y)
			r++;
		reader_read(&info, buf);
		for (x = 0; x < W; x++) {
			int decoded = r * W + x < npix;
			int c = decoded ? pixel(x, y, mono) : (mono ? 1 : BG);
			if (!decoded)
				filled++;
			if (mono) {
				if (buf[x] != c)
					bad++;
			} else {
				colour(c, 0, want);
				if (memcmp(&buf[x * 3], want, 3) != 0)
					bad++;
			}
		}
	}
	reader_quit(&info);
	snprintf(what, sizeof what, "reader_init() TRUE, %dx%d, %d pixels from the data, %d background, %d wrong",
	         info.width, info.height, npix < W * H ? npix : W * H, filled, bad);
	check(info.width == W && info.height == H && info.page == 1 && bad == 0, name, what);
}

int main(int argc, char **argv)
{
	const char *p;
	int all = W * H;

	if (argc != 2) {
		fprintf(stderr, "usage: gif-host <scratch dir>\n");
		return 1;
	}
	dir = argv[1];

	/* intact files: unchanged behaviour */
	run("intact", make_gif("intact.gif", 0, 0, all, 0), 0, 0, all, 1);
	run("intact-interlaced", make_gif("intact-i.gif", 1, 0, all, 0), 1, 0, all, 1);
	run("intact-mono", make_gif("intact-m.gif", 0, 1, all, 0), 0, 1, all, 1);

	/* data ends early (D_GIF_ERR_EOF_TOO_SOON): shown, background filled */
	run("short-1px", make_gif("short-1.gif", 0, 0, all - 1, 0), 0, 0, all - 1, 1);
	run("short-rows", make_gif("short-r.gif", 0, 0, W * (H - 5) + 17, 0), 0, 0, W * (H - 5) + 17, 1);
	run("short-row0", make_gif("short-0.gif", 0, 0, 3, 0), 0, 0, 3, 1);
	run("short-interlaced-p4", make_gif("short-i4.gif", 1, 0, all - 3 * W - 4, 0), 1, 0, all - 3 * W - 4, 1);
	run("short-interlaced-p2", make_gif("short-i2.gif", 1, 0, 5 * W + 9, 0), 1, 0, 5 * W + 9, 1);
	run("short-mono", make_gif("short-m.gif", 0, 1, all - 10, 0), 0, 1, all - 10, 1);
	run("short-mono-interlaced", make_gif("short-mi.gif", 1, 1, all / 2 + 1, 0), 1, 1, all / 2 + 1, 1);

	/* every other error: refused, freed once */
	p = make_gif("cut.gif", 0, 0, all, 13 + 3 * 256 + 10 + 1 + 300);
	run("truncated", p, 0, 0, all, 0);
	p = make_gif("cut-i.gif", 1, 0, all, 13 + 3 * 256 + 10 + 1 + 300);
	run("truncated-interlaced", p, 1, 0, all, 0);
	p = make_gif("cut-hdr.gif", 0, 0, all, 9);
	run("truncated-header", p, 0, 0, all, 0);

	printf("gif-host: %d failed\n", failures);
	return failures;
}
