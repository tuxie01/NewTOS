#!/usr/bin/env python3
"""gap.py png... : free pixels between frames and texts, and between frames, inside the panel's work area.
Work area = 632x356 (design section 3), found from the window title row: its top left is given by the
largest field of the panel's background. Frames = connected pixel groups wider than 40 px; texts = the rest."""
import sys
from collections import Counter
from PIL import Image
W,H=632,356
def comps(px):
    seen=set(); out=[]
    for p in px:
        if p in seen: continue
        st=[p]; seen.add(p); c=[]
        while st:
            x,y=st.pop(); c.append((x,y))
            for dx in (-1,0,1):
                for dy in (-1,0,1):
                    q=(x+dx,y+dy)
                    if q in px and q not in seen: seen.add(q); st.append(q)
        out.append(c)
    return out
def box(c): xs=[p[0] for p in c]; ys=[p[1] for p in c]; return min(xs),min(ys),max(xs),max(ys)
for arg in sys.argv[1:]:
    path,ox,oy=arg.split(':'); ox,oy=int(ox),int(oy)
    im=Image.open(path).convert('RGB')
    area=im.crop((ox,oy,ox+W,oy+H)); d=area.load(); w,h=area.size
    bg=Counter(area.getdata()).most_common(1)[0][0]
    px={(x,y) for x in range(w) for y in range(h) if d[x,y]!=bg}
    cs=comps(px); fr=[c for c in cs if box(c)[2]-box(c)[0]>40]; tx=[c for c in cs if box(c)[2]-box(c)[0]<=40]
    owner={p:i for i,c in enumerate(fr) for p in c}
    # a button's own label is AES drawing and outside the rule (as in the CPANEL05 run): reported apart
    btn=[box(c) for c in fr if box(c)[3]-box(c)[1]<30]
    inside=lambda c:any(b[0]<box(c)[0] and box(c)[2]<b[2] and b[1]<box(c)[1] and box(c)[3]<b[3] for b in btn)
    labels=[c for c in tx if inside(c)]; tx=[c for c in tx if not inside(c)]
    best={'label-own-button':99,'text-frame':99,'frame-frame':99,'text-edge':99}; where={}
    def scan(c,skip,key):
        for x,y in c:
            for r in range(1,min(best[key]+2,12)):
                hit=False
                for dx in range(-r,r+1):
                    for dy in (-r,r) if abs(dx)!=r else range(-r,r+1):
                        j=owner.get((x+dx,y+dy))
                        if j is not None and j!=skip: hit=True
                if hit:
                    if r-1<best[key]: best[key]=r-1; where[key]=(x,y)
                    break
    for c in labels: scan(c,-1,'label-own-button')
    for c in tx:
        scan(c,-1,'text-frame')
        b=box(c); e=min(b[0],b[1],w-1-b[2],h-1-b[3])
        if e<best['text-edge']: best['text-edge']=e; where['text-edge']=(b[0],b[1])
    for i,c in enumerate(fr): scan(c,i,'frame-frame')
    print(path.split('hat/')[-1],'size',w,h,'frames',len(fr),[box(c) for c in fr],'min free',best,'at',where)
