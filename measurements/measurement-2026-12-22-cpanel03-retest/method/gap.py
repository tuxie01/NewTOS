import sys
from PIL import Image
for p in sys.argv[1:]:
    im=Image.open(p).convert('RGB'); P=im.load()
    def runs(seq):
        out=[];s=0
        for i in range(1,len(seq)+1):
            if i==len(seq) or seq[i][1]!=seq[s][1]: out.append((seq[s][0],seq[i-1][0],'%02x%02x%02x'%seq[s][1])); s=i
        return out
    print(p)
    print(' right, row 350  :',runs([(x,P[x,350]) for x in range(618,640)]))
    print(' bottom, x 550   :',runs([(y,P[550,y]) for y in range(424,446)]))
    print(' bottom, x 300   :',runs([(y,P[300,y]) for y in range(424,446)]))
    print(' left, row 190   :',runs([(x,P[x,190]) for x in range(0,30)]))
