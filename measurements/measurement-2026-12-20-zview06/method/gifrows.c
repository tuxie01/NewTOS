/* gifrows.c -- host check of this run: decodes each given GIF row by row
 * with the SDK's pinned giflib (sdk/giflib/giflib-6.1.3, the library GIF.NLD
 * links) exactly as zView's gifldg.c reader_init does for a non-interlaced
 * image (DGifOpenFileName, DGifGetRecordType, DGifGetImageDesc, DGifGetLine
 * per row) and prints the first failing row with giflib's error code, then
 * what DGifGetRecordType returns next (the call reader_init makes after it). */
#include <stdio.h>
#include <stdlib.h>
#include "gif_lib.h"
int main(int argc, char **argv) {
	for (int a = 1; a < argc; a++) {
		int err = 0; GifRecordType rec;
		GifFileType *g = DGifOpenFileName(argv[a], &err);
		if (!g) { printf("%s: open error %d\n", argv[a], err); continue; }
		printf("%s: screen %dx%d\n", argv[a], g->SWidth, g->SHeight);
		do {
			if (DGifGetRecordType(g, &rec) == GIF_ERROR) { printf("  DGifGetRecordType: GIF_ERROR, Error=%d (%s)\n", g->Error, GifErrorString(g->Error)); break; }
			if (rec == IMAGE_DESC_RECORD_TYPE) {
				if (DGifGetImageDesc(g) == GIF_ERROR) { printf("  DGifGetImageDesc error %d\n", g->Error); break; }
				int W = g->Image.Width, H = g->Image.Height, bad = -1;
				GifPixelType *line = malloc(W + 128);
				for (int r = 0; r < H; r++)
					if (DGifGetLine(g, line, W) != GIF_OK) { bad = r; break; }
				if (bad < 0) printf("  image %dx%d: all %d rows GIF_OK\n", W, H, H);
				else printf("  image %dx%d: DGifGetLine row %d of %d (the last row = %d): GIF_ERROR, Error=%d (%s)\n",
				            W, H, bad, H, H - 1, g->Error, GifErrorString(g->Error));
				free(line);
			} else if (rec == EXTENSION_RECORD_TYPE) {
				int code; GifByteType *b;
				if (DGifGetExtension(g, &code, &b) == GIF_ERROR) { printf("  ext error\n"); break; }
				while (b) if (DGifGetExtensionNext(g, &b) == GIF_ERROR) { printf("  extnext error\n"); break; }
			} else if (rec == TERMINATE_RECORD_TYPE) printf("  TERMINATE_RECORD_TYPE\n");
		} while (rec != TERMINATE_RECORD_TYPE);
		DGifCloseFile(g, &err);
	}
	return 0;
}
