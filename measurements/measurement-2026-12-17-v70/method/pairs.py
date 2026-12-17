import sys, struct, os, collections
def load(path):
    b = open(os.path.join(path, "VDPROBE.BIN"), "rb").read()
    off = 6; cases = {}
    while off < len(b):
        name = b[off+3:off+11].rstrip(b"\0").decode()
        x, y, w, h = struct.unpack(">hhhh", b[off+11:off+19]); off += 19
        cases[name] = ((x, y, w, h), struct.unpack(">%dH" % (w*h), b[off:off+2*w*h])); off += 2*w*h
    return cases
A = load(sys.argv[1]); B = load(sys.argv[2])
for nm in sys.argv[3:]:
    (x, y, w, h), a = A[nm]; _, b = B[nm]
    c = collections.Counter((p, q) for p, q in zip(a, b) if p != q)
    print(nm, sum(c.values()), " ".join("E%04x/N%04x:%d" % (k[0], k[1], v) for k, v in c.most_common(8)))
