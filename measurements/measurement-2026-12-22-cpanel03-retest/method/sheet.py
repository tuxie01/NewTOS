import sys
from PIL import Image, ImageDraw
out, names = sys.argv[1], sys.argv[2:]
cols = 2; w, h = 640, 480
rows = (len(names)+1)//2
S = Image.new('RGB', (cols*w+8, rows*(h+8)), (255,0,255))
for i, n in enumerate(names):
    S.paste(Image.open(n).convert('RGB'), ((i%cols)*(w+8), (i//cols)*(h+8)))
S.save(out)
