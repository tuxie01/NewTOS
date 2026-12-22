import re,textwrap
from PIL import Image,ImageDraw
src=open('/Volumes/Daten/Development/PiRusTOS/references/emutos/bios/fnt_st_8x16.c',encoding='latin1').read()
i=src.index('dat_table'); w=[int(x,16) for x in re.findall(r'0x([0-9a-fA-F]{4})',src[i:])][:2048]
F=[]
for v in w: F+= [v>>8,v&255]
K=(0,0,0);W=(255,255,255)
class M:
  def __init__(s,mono=False):
    s.mono=mono; s.im=Image.new('RGB',(640,480),W if mono else (150,180,240)); s.d=ImageDraw.Draw(s.im)
  def c(s,col): 
    if not s.mono: return col
    return K if sum(col)<380 else W
  def t(s,x,y,str,col=K,big=1,bold=False):
    for n,ch in enumerate(str):
      o=ord(ch)
      for r in range(16):
        b=F[r*256+o]
        for k in range(8):
          if b>>(7-k)&1:
            X=x+(n*8+k)*big;Y=y+r*big
            s.d.rectangle((X,Y,X+big-1+(1 if bold else 0),Y+big-1),fill=s.c(col))
  def r(s,x,y,w,h,fill=None,out=None,wd=1): s.d.rectangle((x,y,x+w-1,y+h-1),fill=None if fill is None else s.c(fill),outline=None if out is None else s.c(out),width=wd)
  def ln(s,*p,col=K,w=1): s.d.line(p,fill=s.c(col),width=w)
def ico(m,k,x,y,inv):
  L=W if inv else K; d=m.d
  def f(c): return (W if inv else K) if m.mono else c
  bg=K if inv else W
  if k==0: # system: computer
    m.r(x+4,y+2,24,17,W if not inv else K,L,1); d.rectangle((x+7,y+5,x+24,y+15),fill=f((40,90,220))); m.r(x+1,y+21,30,6,bg,L); m.ln(x+20,y+24,x+27,y+24,col=L)
  if k==1: # cpu
    for i in range(5):
      a=6+i*5; m.ln(x+a,y+0,x+a,y+27,col=L); m.ln(x+1,y+3+i*5,x+30,y+3+i*5,col=L)
    d.rectangle((x+5,y+4,x+26,y+23),fill=f((200,40,40)) if not m.mono else bg,outline=L); m.r(x+11,y+9,10,10,bg,L)
  if k==2: # monitor
    m.r(x+1,y+1,30,20,bg,L)
    cs=[(220,40,40),(240,180,20),(40,170,60),(40,90,220)]
    for i,c in enumerate(cs):
      if m.mono:
        if i%2==0: d.rectangle((x+4+i*6,y+4,x+9+i*6,y+17),fill=L)
      else: d.rectangle((x+4+i*6,y+4,x+9+i*6,y+17),fill=c)
    m.r(x+13,y+21,6,4,L); m.r(x+8,y+25,16,2,L)
  if k==3: # memory
    d.rectangle((x+1,y+6,x+30,y+19),fill=f((30,140,60)) if not m.mono else bg,outline=L)
    for i in range(4): m.r(x+4+i*7,y+9,5,7,K if not inv or not m.mono else W)
    for i in range(9): m.ln(x+3+i*3,y+20,x+3+i*3,y+23,col=L)
  if k==4: # sd
    d.polygon([(x+6,y+1),(x+20,y+1),(x+26,y+7),(x+26,y+27),(x+6,y+27)],fill=f((60,110,210)) if not m.mono else bg,outline=L)
    for i in range(4): m.r(x+9+i*3,y+3,2,5,(250,210,60) if not m.mono else (W if inv else K))
    m.r(x+9,y+14,15,9,W,None); m.r(x+9,y+14,15,9,None,L)
  if k==5: # mouse/console
    m.r(x+1,y+3,22,16,bg,L); m.t(x+3,y+3,'>',(30,140,60) if not m.mono else L); m.ln(x+12,y+15,x+18,y+15,col=L)
    d.ellipse((x+19,y+11,x+30,y+27),fill=f((230,150,30)) if not m.mono else bg,outline=L); m.ln(x+25,y+11,x+25,y+18,col=L)
TOP=['System','Processor','Display','Memory','SD card','Input & console']
LW=172
def win(m,sel,title):
  m.r(0,0,640,18,W); m.ln(0,18,639,18); 
  for x,s in ((24,'Desk'),(72,'File'),(120,'View'),(168,'Options')): m.t(x,1,s)
  X,Y,WW,HH=3,48,632,402
  m.r(X+2,Y+2,WW,HH,K); m.r(X,Y,WW,HH,W,K)
  m.r(X,Y,WW,20,(205,205,205),K); m.r(X,Y,20,20,W,K); 
  m.ln(X+6,Y+5,X+13,Y+14); m.ln(X+13,Y+5,X+6,Y+14); 
  m.t(X+WW//2-52,Y+2,'Control Panel')
  y=Y+20
  for i,n in enumerate(TOP):
    h=57; inv=i==sel
    if inv: m.r(X+1,y,LW,h,K if m.mono else (28,60,140))
    ico(m,i,X+9,y+14,inv); m.t(X+48,y+20,n,W if inv else K)
    m.ln(X+1,y+h,X+LW,y+h,col=K if m.mono else (170,170,170)); y+=h+1
  m.ln(X+LW+1,Y+20,X+LW+1,Y+HH-1)
  rx=X+LW+14
  m.t(rx,Y+26,title,big=1,bold=True) if m.mono else m.t(rx,Y+24,title,(28,60,140),bold=True)
  m.ln(rx,Y+46,X+WW-13,Y+46,w=1)
  return X,Y,WW,HH,rx
def but(m,x,y,w,s,col=W,tc=K,th=False,sh=False,arrow=False,h=22):
  if sh: m.r(x+2,y+2,w,h,K)
  m.r(x,y,w,h,col,K,2 if th else 1); 
  m.t(x+(w-len(s)*8-(16 if arrow else 0))//2,y+3,s,tc)
  if arrow: 
    a=x+w-15; m.d.polygon([(a,y+8),(a+8,y+8),(a+4,y+13)],fill=K)
def foot(m,X,Y,WW,HH,rx,st):
  m.ln(X+LW+1,Y+HH-34,X+WW-1,Y+HH-34)
  for x,w,s,th in ((X+WW-13-72,72,'Close',False),(X+WW-13-72-84,72,'Undo',False),(X+WW-13-72-168,72,'Save',True)): but(m,x,Y+HH-28,w,s,th=th)
  m.t(rx,Y+HH-25,st[:22],(90,90,90) if not m.mono else K)
def helpb(m,X,Y,WW,rx,y,name,lines):
  w=X+WW-13-rx
  m.r(rx,y,w,20+len(lines)*16+6,(238,243,252) if not m.mono else W,(150,165,200) if not m.mono else K)
  m.t(rx+8,y+3,name,bold=True)
  for i,l in enumerate(lines): m.t(rx+8,y+20+i*16,l)
def wrap(s,n=52):
  o=[]
  for p in s.split('\n'): o+=textwrap.wrap(p,n)
  return o
cache=wrap("Memory that keeps recently read parts of the card, so they need not be read again. This cache never holds unsaved data.\nChange it: larger if you work with many large files.\nDefault: 32 MB.\nRisk: the cache is taken from TT-RAM.")
planes=wrap("How many colours programs are told the screen has.\nChange it: to 32 for a program that can use true colour.\nDefault: 16-plane high colour.\nRisk: with 32 planes, a program made only for 16 planes may show empty areas instead of pictures.")
def A(mono,openp):
  m=M(mono); X,Y,WW,HH,rx=win(m,4,'SD card')
  rows=[('SD card mode','Fast (multi-block)','Fast (multi-block)'),('Block cache','32 MB','32 MB'),('Cache share','5 %','5 %'),]
  y=Y+56
  for a,b,n in rows:
    m.t(rx,y+3,a+':'); but(m,rx+120,y,176,b,sh=True,arrow=True); m.t(rx+312,y+3,'Now '+(n if len(n)<10 else 'Fast'),(90,90,90) if not mono else K); y+=32
  m.t(rx,y+3,'Data lines:'); m.t(rx+128,y+3,'4-bit'); 
  helpb(m,X,Y,WW,rx,Y+188,'Block cache',cache)
  foot(m,X,Y,WW,HH,rx,'Nothing changed.')
  if openp:
    px,py=rx+120,Y+56+32-41
    it=['Off','8 MB','16 MB','32 MB','64 MB']; m.r(px+3,py+3,176,len(it)*20+4,K); m.r(px,py,176,len(it)*20+4,W,K)
    for i,s in enumerate(it):
      if i==2: m.r(px+2,py+2+i*20,172,20,K if mono else (28,60,140))
      m.t(px+24,py+4+i*20,s,W if i==2 else K)
      if i==3: m.t(px+8,py+4+i*20,chr(8))
  return m.im
def B():
  m=M(); X,Y,WW,HH,rx=win(m,2,'Display'); y=Y+54
  def seg(y,items,sel):
    x=rx
    for i,s in enumerate(items):
      w=len(s)*8+17; m.r(x,y,w+1,22,(28,60,140) if i==sel else W,K); m.t(x+9,y+3,s,W if i==sel else K); x+=w
  g=(90,90,90)
  m.t(rx,y,'Colour depth'); m.t(rx+232,y,'Now 16-plane',g); seg(y+18,['16-plane high colour','32-plane true colour'],0); y+=48
  m.t(rx,y,'Resolution'); m.t(rx+232,y,'Now 1920 x 1080',g); seg(y+18,['1920x1080','1280x1024','1280x720','1024x768','640x480'],2); y+=46
  m.t(rx,y,'GPU memory'); m.t(rx+232,y,'256 MB',g)
  helpb(m,X,Y,WW,rx,Y+188-10,'Colour depth',planes)
  foot(m,X,Y,WW,HH,rx,'Not saved yet.')
  return m.im
A(False,False).save('a.png');A(False,True).save('a-open.png');B().save('b.png');A(True,False).save('a-mono.png')
s=Image.new('RGB',(1300,980),(60,60,60))
for n,p in enumerate(('a','a-open','b','a-mono')): s.paste(Image.open(p+'.png'),((n%2)*660,(n//2)*500))
s.save('sheet.png')
