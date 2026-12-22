import sys
from PIL import Image
# zoom.py OUT FILE x0 y0 x1 y1 [...]
o=sys.argv[1]; a=sys.argv[2:]
parts=[Image.open(a[i]).convert('RGB').crop(tuple(map(int,a[i+1:i+5]))).resize(((int(a[i+3])-int(a[i+1]))*6,(int(a[i+4])-int(a[i+2]))*6),Image.NEAREST) for i in range(0,len(a),5)]
W=Image.new('RGB',(max(p.width for p in parts),sum(p.height+8 for p in parts)),(255,0,255))
y=0
for p in parts: W.paste(p,(0,y)); y+=p.height+8
W.save(o)
