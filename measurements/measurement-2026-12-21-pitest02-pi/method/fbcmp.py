# usage: fbcmp.py BASE.FBP (txt|fbp) NEW   -- row-by-row, 10 % spread
import re,sys
def fbp(p):
    out=[]
    for l in open(p):
        m=re.match(r'^([A-Z0-9_.]+)\s*=\s*([0-9.]+)\s*;\s*(.*)$',l.rstrip())
        if m: out.append((m.group(1),float(m.group(2)),m.group(3).strip()))
    return out
def rep(p):
    out=[];on=False
    for l in open(p):
        if l.startswith('-- Results'): on=True; continue
        if not on: continue
        m=re.match(r'^(\S.*?)\s{2,}([0-9.]+)(\s{2}\(.*\))?\s*$',l.rstrip())
        if m: out.append((m.group(1).strip(),float(m.group(2))))
    return out
base=fbp(sys.argv[1]); mode=sys.argv[2]
if mode=='fbp': new=[(k,v) for k,v,_ in fbp(sys.argv[3])]
else: new=rep(sys.argv[3])
print("base rows",len(base),"new rows",len(new))
bad=[];lab=0
for (k,v,l),(nk,x) in zip(base,new):
    if mode=='fbp' and k!=nk: print("KEY MISMATCH",k,nk)
    if mode=='txt' and l.split('(')[0].strip()!=nk and l!=nk: lab+=1; print("LABEL?",repr(l),repr(nk))
    pct=(x-v)/v*100 if v else 0
    f=' <<<' if abs(pct)>10 else ''
    if f: bad.append((k,l,v,x,round(pct,1)))
    print(f"{k:14s} {l:34s} base {v:10g} new {x:10g} {pct:+7.1f}%{f}")
print(f"outside 10%: {len(bad)} of {min(len(base),len(new))}; label mismatches {lab}")
for b in bad: print("OUT",b)
