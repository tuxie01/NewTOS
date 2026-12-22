#!/usr/bin/env python3
# sheet.py out.png cols png... : contact sheet (needs Pillow)
import sys
from PIL import Image, ImageDraw
out,cols,files=sys.argv[1],int(sys.argv[2]),sys.argv[3:]
ims=[Image.open(f).convert('RGB') for f in files]
w=max(i.width for i in ims); h=max(i.height for i in ims)+14
s=Image.new('RGB',(cols*(w+6),((len(ims)+cols-1)//cols)*(h+6)),(255,0,255))
for n,(im,f) in enumerate(zip(ims,files)):
    x,y=(n%cols)*(w+6),(n//cols)*(h+6); d=ImageDraw.Draw(s); d.rectangle([x,y,x+w,y+13],fill=(0,0,0)); d.text((x+2,y+1),f.split('/')[-1],fill=(255,255,255)); s.paste(im,(x,y+14))
s.save(out)
