#!/usr/bin/env python3
"""rows.py PNG...: free pixels on screendumps (640x480 raster) between every text and every frame,
between frames, and inside buttons/help box. Frames = black horizontal runs >= 40 px paired into
rectangles; background = the work area's majority colour; everything else outside a rectangle is text."""
import sys
from collections import Counter
from PIL import Image
def measure(path):
    im=Image.open(path).convert('RGB'); px=im.load()
    bg=Counter(px[x,y] for x in range(8,632) for y in range(90,430)).most_common(1)[0][0]
    blk=lambda x,y: sum(px[x,y])<60
    # work area: from the background's extent in column 5 / row 432
    X0,X1,Y0=4,635,82
    y=400
    while y<479 and not blk(100+400,y+1) : y+=1
    x=520
    Y1=437
    runs={}
    for y in range(Y0,Y1+1):
        x=X0
        while x<=X1:
            if blk(x,y):
                s=x
                while x<=X1 and blk(x,y): x+=1
                if x-s>=40: runs.setdefault((s,x-1),[]).append(y)
            else: x+=1
    rects=[]
    for (a,b),ys in runs.items():
        ys=sorted(ys)
        while ys:
            top=ys[0]
            # bottom line: the first run >= 21 rows below (button 22 rows, help box 124)
            bot=next((v for v in ys if v-top>=18 and all(blk(a,w) and blk(b,w) for w in range(top,v+1))),None)
            if bot is None: ys=ys[1:]; continue
            rects.append((a,top,b,bot)); ys=[v for v in ys if v>bot]
    rects.sort(key=lambda r:(r[1],r[0]))
    inside=lambda x,y: any(a<=x<=b and t<=y<=u for a,t,b,u in rects)
    text=[(x,y) for x in range(X0,X1+1) for y in range(Y0,Y1+1) if px[x,y]!=bg and not inside(x,y)]
    res={}
    def put(k,v,where):
        if k not in res or v<res[k][0]: res[k]=(v,where)
    for r in rects:
        a,t,b,u=r
        for x,y in text:
            if a<=x<=b:
                if y<t: put('text above frame',t-y-1,(x,y,r))
                if y>u: put('text below frame',y-u-1,(x,y,r))
            if t<=y<=u:
                if x<a: put('text left of frame',a-x-1,(x,y,r))
                if x>b: put('text right of frame',x-b-1,(x,y,r))
        for q in rects:
            if q==r: continue
            c,v,d,w=q
            if not (d<a or c>b) and v>u: put('frame/frame vertical',v-u-1,(r,q))
            if not (w<t or v>u) and c>b: put('frame/frame horizontal',c-b-1,(r,q))
        put('frame to work-area edge',min(a-X0,X1-b,Y1-u),r)
        if u-t>40:   # help box: 1 px frame, lines inside
            ink=[(x,y) for x in range(a+1,b) for y in range(t+1,u) if px[x,y]!=bg]
            if ink:
                put('help text to its box',min(min(x-a-1,b-x-1,y-t-1,u-y-1) for x,y in ink),r)
        else:        # button: skip outline and bevel (2 px), ink is black
            ink=[(x,y) for x in range(a+2,b-1) for y in range(t+2,u-1) if blk(x,y)]
            if ink:
                put('label to own button edge',min(min(x-a-2,b-2-x,y-t-2,u-2-y) for x,y in ink),r)
    return bg,rects,text,res
if __name__=='__main__':
    worst={}
    for f in sys.argv[1:]:
        bg,rects,text,res=measure(f)
        n='/'.join(f.split('/')[-2:])
        print(f"{n} frames={len(rects)} textpx={len(text)} "+'; '.join(f'{k}={v[0]}' for k,v in sorted(res.items())))
        for k,v in res.items():
            if k not in worst or v[0]<worst[k][0]: worst[k]=(v[0],v[1],n)
    print('SMALLEST:')
    for k,v in sorted(worst.items()): print(f'  {k}: {v[0]}  at {v[1]} in {v[2]}')
