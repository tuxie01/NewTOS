import sys
from PIL import Image, ImageDraw
# sheet.py OUT COLS SCALE PNG...
out,cols,scale=sys.argv[1],int(sys.argv[2]),float(sys.argv[3]); fs=sys.argv[4:]
ims=[Image.open(f).convert('RGB') for f in fs]
w,h=int(ims[0].width*scale),int(ims[0].height*scale)
s=Image.new('RGB',(cols*w,((len(ims)+cols-1)//cols)*(h+14)),(255,0,255)); d=ImageDraw.Draw(s)
for i,(f,im) in enumerate(zip(fs,ims)):
    x,y=(i%cols)*w,(i//cols)*(h+14); s.paste(im.resize((w,h),Image.LANCZOS) if scale!=1 else im,(x,y+14)); d.text((x+4,y+1),f.split('/')[-1],fill=(0,0,0))
s.save(out)
