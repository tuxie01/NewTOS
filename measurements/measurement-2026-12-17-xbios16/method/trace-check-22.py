#!/usr/bin/env python3
"""trace-check.py -- the input check of an hkprobe run on NewTOS (TASK/XBIOS16).

usage: trace-check.py HKPROBE.LOG BOOT-SERIAL.txt

The probe (tosdump/probes/hkprobe.c) issues, in this order, the trap #14 calls
of Part M (Mfpint x3, Xbtimer x3), Part J (Jdisint/Jenabint for 5, then 12),
one Kbdvbase and the six Initmous calls of Part I (I02 I03 I04 I04r I05 I05r).
The check: the [biostrace] lines of caller U0 for trap 14 (Supexec counted,
not sequenced) carry exactly that sequence; every WORD argument's low 16 bits
equal the source's value; the LONG vectors of Part M equal the Setexc(0x45,-1)
and Setexc(0x4C,-1) results traced before them; of Part I, "NULL" is a zero
pointer, "vdi" the same non-zero pointer in I02 and I04r, "saved" the same
non-zero value in all four calls that pass it; every traced 64-bit result
equals the ret/hi of the line in HKPROBE.LOG. Exit 0 = every call matched.
"""
import re
import sys

log = [l.rstrip("\r\n") for l in open(sys.argv[1], encoding="ascii")]
ser = [l.rstrip("\n") for l in open(sys.argv[2], encoding="latin-1")]

ret_re = re.compile(r"^(\S+) (\S+) ret=([0-9a-f]{8}) hi=([0-9a-f]{8})")
rets = {}
for l in log:
    m = ret_re.match(l)
    if m:
        rets[m.group(1)] = int(m.group(4) + m.group(3), 16)

# (log id, slot name, [argument spec]); spec: int (WORD), or a symbol.
expect = [
    ("M02", "Mfpint", [5, "timerC"]),
    ("M03", "Mfpint", [0x15, "timerC"]),
    ("M04", "Mfpint", [12, "rs232rx"]),
    ("M05", "Xbtimer", [2, 0x50, 192, "timerC"]),
    ("M06", "Xbtimer", [4, 0x1234, 0, "zero"]),
    ("M07", "Xbtimer", [-1, 0x8001, 0, "zero"]),
    ("J02", "Jdisint", [5]),
    ("J03", "Jenabint", [5]),
    ("J04", "Jdisint", [12]),
    ("J05", "Jenabint", [12]),
    (None, "Kbdvbase", []),
    ("I02", "Initmous", [1, "vdi", "saved"]),
    ("I03", "Initmous", [1, "NULL", "saved"]),
    ("I04", "Initmous", [0, "NULL", "NULL"]),
    ("I04r", "Initmous", [1, "vdi", "saved"]),
    ("I05", "Initmous", [3, "NULL", "NULL"]),
    ("I05r", "Initmous", [1, "NULL", "saved"]),
    ("I06", "Initmous", [1, "NULL", "marker"]),
    ("I07", "Initmous", [0, "NULL", "NULL"]),
    ("I08", "Initmous", [1, "NULL", "marker"]),
    ("I09", "Initmous", [3, "NULL", "NULL"]),
    ("I09r", "Initmous", [1, "vdi", "saved"]),
]

tr_re = re.compile(r"^\[biostrace\] (\d+) (\S+)\s+(\d+):0x(\w+) (\w+)\s+(.*?) -> (\S+)")
trace, supexec, setexc, other = [], 0, {}, []
for l in ser:
    m = tr_re.match(l)
    if not m:
        if l.startswith("[biostrace]"):
            other.append(l)
        continue
    if m.group(2) != "U0":
        other.append(l)
        continue
    trap, name, argtxt, res = m.group(3), m.group(5), m.group(6), m.group(7)
    vals = [] if argtxt.strip() == "-" else [int(a.split(":")[1].split("=")[0], 16)
                                             for a in argtxt.split()]
    if trap == "13":
        if name == "Setexc" and len(vals) == 2 and vals[1] == 0xFFFFFFFF:
            setexc.setdefault(vals[0], int(res, 16))
        continue
    if name == "Supexec":
        supexec += 1
        continue
    trace.append((name, vals, res, l))

sym = {"timerC": setexc.get(0x45), "rs232rx": setexc.get(0x4C), "zero": 0, "NULL": 0}
bind = {}
bad = 0
if len(trace) != len(expect):
    print(f"COUNT trace {len(trace)} trap-14 calls (Supexec aside), expected {len(expect)}")
    bad += 1
for (lid, name, spec), (tname, vals, res, line) in zip(expect, trace):
    ok = tname == name and len(vals) == len(spec)
    for s, v in zip(spec, vals):
        if not ok:
            break
        if isinstance(s, int):
            ok = (s & 0xFFFF) == v
        elif s in ("vdi", "saved", "marker"):
            ok = v != 0 and bind.setdefault(s, v) == v
        else:
            ok = sym[s] is not None and sym[s] == v
    if ok and lid is not None:
        ok = int(res, 16) == rets.get(lid, -1)
    print(f"{'OK  ' if ok else 'FAIL'} {lid or '-':5} {name:9} {line}")
    bad += 0 if ok else 1
print(f"Setexc(-1) reads: {', '.join(f'0x{k:x}=0x{v:x}' for k, v in sorted(setexc.items()))}")
print(f"Supexec calls: {supexec}; other [biostrace] lines: {len(other)}")
for l in other:
    print("  " + l)
print(f"RESULT {'OK' if bad == 0 else 'FAIL'}, {len(trace)} calls checked, {bad} bad")
sys.exit(0 if bad == 0 else 1)
