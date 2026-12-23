#!/usr/bin/env python3
"""cmp.py PICTURE png:OX:OY... : parts of the approved picture (work area at 4,68 there)
against the same parts of a screen (work area at OX,OY); differing pixels and largest
channel difference. Footer is 18 rows lower on the screen (lead point 1)."""
import sys
from PIL import Image,ImageChops
ref=Image.open(sys.argv[1]).convert('RGB')
PARTS={'list':(0,0,173,354,0),'heading':(185,0,618,30,0),'colour depth name+bar':(185,34,618,74,0),
 'resolution name+bar':(185,82,618,122,0),'footer rule+buttons':(176,348,630,381,18),'status text':(185,354,373,378,18)}
for a in sys.argv[2:]:
    f,ox,oy=a.rsplit(':',2); im=Image.open(f).convert('RGB'); ox,oy=int(ox),int(oy)
    print(f)
    for n,(x0,y0,x1,y1,dy) in PARTS.items():
        A=ref.crop((4+x0,68+y0,4+x1,68+y1)); B=im.crop((ox+x0,oy+y0+dy,ox+x1,oy+y1+dy))
        d=ImageChops.difference(A,B); c=sum(1 for p in d.getdata() if p!=(0,0,0))
        print(f'  {n:24} differing {c:6}  max channel {max(e[1] for e in d.getextrema())}')
