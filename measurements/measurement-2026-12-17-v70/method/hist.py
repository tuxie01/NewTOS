"""hist.py E_now N_now E_v41 N_head N_c9 N_c39 -> per differing case (E_now != N_now) a row:
name, px, inV41, E_now==E_v41, N_now==N_head, c9==E_v41, c39==E_v41, N_head==E_v41"""
import sys, struct, os
def load(path):
    b = open(os.path.join(path, "VDPROBE.BIN"), "rb").read()
    off = 6; cases = {}; order = []
    while off < len(b):
        no, = struct.unpack(">H", b[off+1:off+3]); name = b[off+3:off+11].rstrip(b"\0").decode()
        x, y, w, h = struct.unpack(">hhhh", b[off+11:off+19]); off += 19
        words = b[off:off+2*w*h]; off += 2*w*h
        key = name
        assert key not in cases, key
        cases[key] = ((x, y, w, h), words); order.append((no, name))
    return cases, order
E, order = load(sys.argv[1]); N, _ = load(sys.argv[2])
Ev, _ = load(sys.argv[3]); Nh, _ = load(sys.argv[4]); C9, _ = load(sys.argv[5]); C39, _ = load(sys.argv[6])
def px(a, b):
    return sum(1 for i in range(0, len(a), 2) if a[i:i+2] != b[i:i+2])
def yn(v): return "y" if v else ("n" if v is not None else "-")
print("no name px inV41 Esame Nsame c9eq c39eq headdiff")
for no, nm in order:
    if E[nm] == N[nm]: continue
    inv = nm in Ev and Ev[nm][0] == E[nm][0]
    es = Ev[nm][1] == E[nm][1] if inv else None
    ns = Nh[nm][1] == N[nm][1] if inv else None
    c9 = C9[nm][1] == Ev[nm][1] if inv else None
    c39 = C39[nm][1] == Ev[nm][1] if inv else None
    hd = Nh[nm][1] != Ev[nm][1] if inv else None
    print(no, nm, px(E[nm][1], N[nm][1]), yn(inv), yn(es), yn(ns), yn(c9), yn(c39), yn(hd))
