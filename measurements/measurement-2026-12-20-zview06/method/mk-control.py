# mk-control.py <in.gif> <out.gif> -- control image: the same file with the
# logical screen height and the (single, top=0) image descriptor's height
# lowered by one. The LZW stream then holds more pixels than the header asks
# for (width*(h-1) <= decoded pixel count), so giflib's DGifGetLine succeeds
# for every row; all other bytes are unchanged.
import sys, struct
d = bytearray(open(sys.argv[1], 'rb').read())
w, h = struct.unpack('<HH', d[6:10])
fl = d[10]
p = 13 + (3 * (2 << (fl & 7)) if fl & 0x80 else 0)
while d[p] != 0x2c:            # skip extensions
    p += 2
    while d[p]:
        p += d[p] + 1
    p += 1
l, t, iw, ih = struct.unpack('<HHHH', d[p+1:p+9])
assert t == 0 and ih == h, (t, ih, h)
struct.pack_into('<H', d, 8, h - 1)
struct.pack_into('<H', d, p + 7, ih - 1)
open(sys.argv[2], 'wb').write(d)
print("%s: %dx%d -> %dx%d (screen and image descriptor)" % (sys.argv[2], w, h, w, h - 1))
