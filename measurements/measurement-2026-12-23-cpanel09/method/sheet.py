#!/usr/bin/env python3
"""sheet.py OUT COLS SCALE png..."""
import sys,os
from PIL import Image,ImageDraw
out,cols,scale=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]); fs=sys.argv[4:]
ims=[Image.open(f).convert('RGB') for f in fs]
w,h=max(i.width for i in ims),max(i.height for i in ims); w,h=int(w*scale),int(h*scale)
s=Image.new('RGB',(cols*(w+4),((len(ims)+cols-1)//cols)*(h+18)),(255,0,255))
d=ImageDraw.Draw(s)
for n,(f,i) in enumerate(zip(fs,ims)):
    x,y=(n%cols)*(w+4),(n//cols)*(h+18)
    d.text((x+4,y+3),os.path.basename(f),fill=(0,0,0))
    s.paste(i.resize((int(i.width*scale),int(i.height*scale)),Image.NEAREST),(x,y+16))
s.save(out)
