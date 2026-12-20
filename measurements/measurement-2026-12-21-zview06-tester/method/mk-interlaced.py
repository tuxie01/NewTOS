# mk-interlaced.py <outdir>: TI.GIF = 96x64 256-colour interlaced GIF87a/89a
# from Pillow (intact); TICUT.GIF = the same file cut inside the LZW data
# (the image data sub-blocks end after about half of them, no trailer), so
# DGifGetLine fails part way through the interlaced passes.
import sys, os, struct
from PIL import Image
out = sys.argv[1]
W, H = 96, 64
im = Image.new("P", (W, H))
im.putpalette([v for i in range(256) for v in ((i * 7) & 255, (i * 13) & 255, (i * 29) & 255)])
im.putdata([((x // 6) * 16 + (y // 4)) & 255 for y in range(H) for x in range(W)])
p = os.path.join(out, "TI.GIF")
im.save(p, interlace=1, optimize=False)
d = open(p, "rb").read()
fl = d[10]
q = 13 + (3 * (2 << (fl & 7)) if fl & 0x80 else 0)
while d[q] != 0x2c:
    q += 2
    while d[q]:
        q += d[q] + 1
    q += 1
desc_flags = d[q + 9]
assert desc_flags & 0x40, "not interlaced"
lflags = desc_flags
q += 10 + (3 * (2 << (lflags & 7)) if lflags & 0x80 else 0)
q += 1  # LZW min code size
start = q
blocks = []
while d[q]:
    blocks.append(q); q += d[q] + 1
cut = blocks[len(blocks) // 2]
open(os.path.join(out, "TICUT.GIF"), "wb").write(d[:cut])
print("TI.GIF %d bytes, interlaced, %d data sub-blocks; TICUT.GIF cut at %d (data from %d)" % (len(d), len(blocks), cut, start))
