#!/usr/bin/env python3
"""vwk.py serial.log... : the probe lines "[vwk] o|c <handle>": opens, closes, highest handle,
most open at once, handles still open at the end of the log."""
import re,sys,os
for f in sys.argv[1:]:
    opened=set(); o=c=peak=hi=0
    for op,h in re.findall(r'\[vwk\] (o|c) (\d+)',open(f,errors='replace').read()):
        h=int(h)
        if op=='o': opened.add(h); o+=1; hi=max(hi,h); peak=max(peak,len(opened))
        else: opened.discard(h); c+=1
    print(f'{os.path.basename(f):28} opens {o:4} closes {c:4} highest handle {hi} peak open {peak} still open {sorted(opened)}')
