#!/usr/bin/env python3
"""gap.py OX OY png... : on the screen, 2 pixel rows/columns inside every frame of a choice
bar, button and help box (and above/below the help box and the footer rule) hold one colour,
i.e. no text reaches them. Geometry of core/draw.c, work area at (OX,OY)."""
import sys,os
from PIL import Image
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
ox,oy=int(sys.argv[1]),int(sys.argv[2])
CH={'cpu':[['Fixed at maximum','Firmware-controlled']],
 'disp':[['16-plane high colour','32-plane true colour'],['1920x1080','1280x1024','1280x720','1024x768','640x480']],
 'mem':[['Off','On','Strict'],['Off','On','Test (rollover)']],
 'sd':[['Fast (multi-block)','Compatibility'],['Off','8 MB','16 MB','32 MB','64 MB'],['5 %','10 %','25 %','50 %']],
 'inp':[['On','Off'],['On','Off']],'sys':[]}
NAMES={'sys','cpu','disp','mem','sd','inp'}
bad=0; n=0
for f in sys.argv[3:]:
    im=Image.open(f).convert('RGB'); px=im.load()
    b=os.path.basename(f)[:-4]
    page=b.split('-')[-1].rstrip('123') if '-' in b else {'part':'disp','undone':'disp'}.get(b)
    rects=[]
    def band(name,x0,y0,x1,y1):   # half open, work-area units
        global bad,n
        cols={px[ox+x,oy+y] for x in range(x0,x1) for y in range(y0,y1)}
        n+=1
        if len(cols)!=1: bad+=1; print('NOT FREE',b,name,(x0,y0,x1,y1),sorted(cols)[:4])
    def inner(name,x,y,w,h,t=1):
        band(name+' top',x+t,y+t,x+w-t,y+t+2); band(name+' bottom',x+t,y+h-t-2,x+w-t,y+h-t)
        band(name+' left',x+t,y+t,x+t+2,y+h-t); band(name+' right',x+w-t-2,y+t,x+w-t,y+h-t)
    rows=CH[page]
    for r,ch in enumerate(rows):
        x=185; y=34+r*(44 if len(rows)>2 else 48)+18
        for c in ch:
            w=8*len(c)+17; inner(f'bar {r} {c}',x,y,w+1,22); x+=w
    h=399 if len([1 for _ in [0]]) else 0
    for name,x,t in (('Save',378,2),('Undo',462,1),('Close',546,1)): inner(name,x,h-27,72,22,t)
    # help box: the frame is the column x=185 below y=150 in a colour that is not white
    white=px[ox+630-2,oy+100]
    ys=[y for y in range(150,h-33) if px[ox+185,oy+y]!=white and px[ox+617,oy+y]!=white]
    y0=ys[0]; y1=y0
    while px[ox+185,oy+y1]!=white: y1+=1
    inner('help',185,y0,433,y1-y0)
    band('above help',185,y0-2,618,y0); band('below help',185,y1,618,y1+2)
    band('above footer rule',173,h-35,630,h-33); band('below footer rule',173,h-32,630,h-30)
print('files',len(sys.argv)-3,'bands',n,'not free',bad)
