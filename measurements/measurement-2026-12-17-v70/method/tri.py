import sys, struct, os
def load(path):
    b = open(os.path.join(path, "VDPROBE.BIN"), "rb").read()
    off = 6; cases = []
    while off < len(b):
        no, = struct.unpack(">H", b[off+1:off+3]); name = b[off+3:off+11].rstrip(b"\0").decode()
        x, y, w, h = struct.unpack(">hhhh", b[off+11:off+19]); off += 19
        words = b[off:off+2*w*h]; off += 2*w*h
        cases.append((no, name, x, y, w, h, words))
    return cases
fc, tt, n = (load(p) for p in sys.argv[1:4])
from collections import Counter
cnt = Counter()
for a, b, c in zip(fc, tt, n):
    assert a[:6] == b[:6] == c[:6]
    sent = set(b[6]) == {0x5a}
    key = ("fcDIFF" if a[6] != c[6] else "fcEQ", "ttSENT" if sent else ("ttEQfc" if a[6] == b[6] else "ttNEfc"))
    cnt[key] += 1
    if key[1] == "ttNEfc" or (key[1]=="ttEQfc" and key[0]=="fcDIFF"):
        print(a[0], a[1], key)
print(cnt)
