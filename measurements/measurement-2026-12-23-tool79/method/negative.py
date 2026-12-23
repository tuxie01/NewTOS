"""Negative tests of the AESGLOBAL rule: patch copies of the r1 dumps, run tosdiff.
usage: negative.py <tosdiff> <cases.tsv> <reference.BIN> <newtos.BIN> <outdir>"""
import struct, subprocess, sys, pathlib
tosdiff, cases, refp, newp, out = sys.argv[1:6]
out = pathlib.Path(out); out.mkdir(parents=True, exist_ok=True)
ref, new = pathlib.Path(refp).read_bytes(), pathlib.Path(newp).read_bytes()
HDR, GLOBAL, INTOUT = 32, 14, 76

def put(dump, rec, off, val):
    d = bytearray(dump); size = struct.unpack_from(">H", d, 8)[0]
    struct.pack_into(">H", d, HDR + rec * size + off, val); return bytes(d)
def get(dump, rec, off):
    size = struct.unpack_from(">H", dump, 8)[0]
    return struct.unpack_from(">H", dump, HDR + rec * size + off)[0]
def g(n): return GLOBAL + 2 * n
def every(dump, off, val):
    for r in range(struct.unpack_from(">H", dump, 10)[0]): dump = put(dump, r, off, val)
    return dump
def hdr(dump, off, val):
    d = bytearray(dump); struct.pack_into(">H", d, off, val); return bytes(d)

print("r1 record 5 as written: ref g3,g4=%04x,%04x new g3,g4=%04x,%04x"
      % (get(ref,5,g(3)), get(ref,5,g(4)), get(new,5,g(3)), get(new,5,g(4))))
swap = lambda d, r: put(put(d, r, g(3), get(d, r, g(4))), r, g(4), get(d, r, g(3)))
# name, side A, side B, expected exit, text that must appear
T = [
 ("00-unchanged", ref, new, 0, "0 of 95 cases differ"),
 ("01-ap_private-wrong-low", ref, put(new,5,g(3),0x1144), 1, "global[3..4]"),
 ("02-ap_private-wrong-high", ref, put(new,5,g(4),1), 1, "global[3..4]"),
 ("03-newtos-words-swapped", ref, swap(new,5), 1, "0x11430000"),
 ("04-oracle-words-swapped", swap(ref,5), new, 1, "global[3..4]"),
 ("05-newtos-header-order-flipped", ref, hdr(new,22,1), 1, "95 of 95 cases differ"),
 ("06-global2-beside", ref, put(new,5,g(2),7), 1, "global[2]"),
 ("07-global5-beside", ref, put(new,5,g(5),7), 1, "global[5..6]"),
 ("08-global9-beside", ref, put(new,5,g(9),7), 1, "global[9]"),
 ("09-global13-beside", ref, put(new,5,g(13),7), 1, "global[13..14]"),
 ("10-int_out-beside", ref, put(new,5,INTOUT,get(new,5,INTOUT)^1), 1, "int_out[0]"),
 ("11-planes-3", ref, every(new,g(10),3), 1, "DEVICE"),
 ("12-planes-changes-in-dump", ref, put(new,5,g(10),32), 1, "DEVICE"),
 ("13-planes-8-constant-is-equal", ref, every(new,g(10),8), 0, "(ap_planes), B-13.BIN: 8"),
 ("14-oracle-planes-3", every(ref,g(10),3), new, 1, "DEVICE"),
]
bad = 0
for name, a, b, rc, text in T:
    n = name[:2]
    pa, pb = out / ("A-%s.BIN" % n), out / ("B-%s.BIN" % n)
    pa.write_bytes(a); pb.write_bytes(b)
    r = subprocess.run([tosdiff, cases, str(pa), str(pb)], capture_output=True, text=True)
    log = r.stdout + r.stderr
    (out / (name + ".txt")).write_text(log)
    ok = r.returncode == rc and text in log
    bad += not ok
    hit = [l.strip() for l in log.splitlines() if text in l][:1]
    total = [l for l in log.splitlines() if "cases differ" in l]
    print("%-32s exit %d want %d %s | %s | %s" % (name, r.returncode, rc, "OK" if ok else "WRONG",
          " ".join(total), " ".join(hit[0].split()) if hit else "-"))
    pa.unlink(); pb.unlink()
print("wrong:", bad); sys.exit(1 if bad else 0)
