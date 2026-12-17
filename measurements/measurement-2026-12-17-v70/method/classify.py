#!/usr/bin/env python3
"""classify.py <E_fc> <E_tt> <N> <V41 e1> <V41 n-head> <V41 n-c9> <V41 n-cand-v39>

V70: one class per vdprobe case that differs, both oracle profiles. Prints TSV:
profile, no, name, px, class, cover, basis.  Rules (all from measured BINs):
  falcontc, E != N:
    N == V41 n-head and V41 candidate c9 == oracle         -> (b) V41 (the candidate removes it)
    N == n-head, c9 != oracle, c39 (c9 + no light) == oracle -> (b) V39 (F_LIGHT; fixed with V41, D4)
    the rest by name, from the cited records (RUNINFO/ticket lines in the report).
  tt, E_tt != N:
    E_tt all 0x5A5A (the probe's fill word: read-back refused) -> (a) device: vdi_raster.c:1360-1361
    E_tt != E_fc and N == E_fc                                -> (a) device: palette/MAP_COL, ADR-024
    else                                                      -> as falcontc
"""
import sys, struct, os

def load(path):
    b = open(os.path.join(path, "VDPROBE.BIN"), "rb").read()
    off = 6; cases = {}; order = []
    while off < len(b):
        no, = struct.unpack(">H", b[off+1:off+3]); name = b[off+3:off+11].rstrip(b"\0").decode()
        x, y, w, h = struct.unpack(">hhhh", b[off+11:off+19]); off += 19
        cases[name] = ((x, y, w, h), b[off:off+2*w*h]); off += 2*w*h
        order.append((no, name))
    return cases, order

def px(a, b):
    return sum(1 for i in range(0, len(a), 2) if a[i:i+2] != b[i:i+2])

BYNAME = {
    "K5D":   ("a", "COMPATIBILITY v_fillarea >=1024 vertices (decision C, V22)", "N == V41 n-head; c9 != E"),
    "TVZ":   ("b", "V42 (parked)", "N == V41 n-head; c9 != E; V42 names TVZ"),
    "Y145":  ("b", "V41 D1 (caller's scratch overlap, decided: replicate)", "N == V41 n-head; c9 != E; V41 RUNINFO"),
    "Y149":  ("b", "V41 D1 (caller's scratch overlap, decided: replicate)", "N == V41 n-head; c9 != E; V41 RUNINFO"),
    "ZG002": ("b", "V41 (skew in replace; d1 part fixed by V37)", "N changed by V37; V37 receipt: remains 500 words (V41)"),
    "ZG003": ("b", "V41 (skew in replace; d1 part fixed by V37)", "N changed by V37; V37 receipt: remains 1024 words (V41)"),
    "ZG008": ("b", "V41 (skew in replace; d1 part fixed by V37)", "N changed by V37; V37 receipt: remains 604 words (V41)"),
    "ZG009": ("b", "V41 (skew in replace; d1 part fixed by V37)", "N changed by V37; V37 receipt: remains 1296 words (V41)"),
    "ZG013": ("b", "V45 (parked; acceptance names ZG013), rest skew V41 per V31", "N changed by V31; V31 receipt: 485 -> 98 px"),
    "TPH":   ("b", "V52 (parked)", "new since V41; V52 names TPH (3 vs 9)"),
}

def main():
    Ef, order = load(sys.argv[1]); Et, _ = load(sys.argv[2]); N, _ = load(sys.argv[3])
    Ev, _ = load(sys.argv[4]); Nh, _ = load(sys.argv[5]); C9, _ = load(sys.argv[6]); C39, _ = load(sys.argv[7])
    print("profile\tno\tname\tpx\tclass\tcover\tbasis")
    unclassified = 0
    for no, nm in order:
        e, n = Ef[nm][1], N[nm][1]
        if e != n:
            inv = nm in Ev and Ev[nm][0] == Ef[nm][0] and Ev[nm][1] == e
            if inv and Nh[nm][1] == n and C9[nm][1] == e:
                row = ("b", "V41", "N == V41 n-head; V41 candidate c9 == E")
            elif inv and Nh[nm][1] == n and C39[nm][1] == e:
                row = ("b", "V39 (fixed with V41, D4)", "N == V41 n-head; c9 != E; c39 == E")
            elif nm in BYNAME:
                row = BYNAME[nm]
            else:
                row = ("?", "UNCLASSIFIED", "")
                unclassified += 1
            print("falcontc\t%d\t%s\t%d\t%s\t%s\t%s" % (no, nm, px(e, n), row[0], row[1], row[2]))
    for no, nm in order:
        t, e, n = Et[nm][1], Ef[nm][1], N[nm][1]
        if t != n:
            if set(t) == {0x5a}:
                row = ("a", "device: 4-plane TT screen, 16-plane read-back refused (vdi_raster.c:1360-1361)",
                       "falcontc %s" % ("EQUAL" if e == n else "DIFF, class as falcontc row"))
            elif t != e and n == e:
                row = ("a", "device: vrt_cpyfm16 palette of the TT workstation (vdi_raster.c:1234-1236), ADR-024",
                       "E_tt != E_fc, N == E_fc")
            else:
                row = ("?", "UNCLASSIFIED", "")
                unclassified += 1
            print("tt\t%d\t%s\t%d\t%s\t%s\t%s" % (no, nm, px(t, n), row[0], row[1], row[2]))
    print("# unclassified %d" % unclassified)
    return 1 if unclassified else 0

if __name__ == "__main__":
    sys.exit(main())
