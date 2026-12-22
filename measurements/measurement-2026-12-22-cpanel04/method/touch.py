#!/usr/bin/env python3
"""touch.py PNG...: text pixels directly on the row above a button's 3D frame (640x480 raster:
frame top rows 130, 178, 226 below the setting names, 412 above Save/Undo/Close)."""
import sys
from PIL import Image
for f in sys.argv[1:]:
    im=Image.open(f).convert('RGB'); d=lambda x,y: sum(im.getpixel((x,y)))<200
    out=[]
    for fr in (130,178,226,412):
        xs=[x for x in range(145,626) if d(x,fr) and d(x,fr-1) and d(x-1,fr) and d(x+1,fr) and not (d(x,fr+1) and d(x,fr+2))]
        if xs: out.append('frame row %d touched at x=%s'%(fr,','.join(map(str,xs))))
    print(f.split('/')[-2]+'/'+f.split('/')[-1], '; '.join(out) or 'no contact')
