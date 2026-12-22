#!/usr/bin/env python3
"""act.py RUN W H -> RUN.actions. Click points are 640x480 screen coordinates, shifted to the centred window."""
import sys, os
name, W, H, kind = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4]; X, Y = (W-640)//2, (H-480)//2
T = {n:(70, 106+32*i) for i,n in enumerate(['sys','cpu','disp','mem','sd','inp'])}
T.update({'n1':(184,114),'n2':(184,162),'n3':(184,210),'save':(188,423),'undo':(284,423),'close':(580,423)})
# choices: <setting>:<value>
for k,x in (('max',240),('fw',420)): T['cpu:'+k]=(x,135)
for k,x in (('16',256),('32',456)): T['col:'+k]=(x,135)
for k,x in (('off',188),('on',248),('strict',320)): T['mp:'+k]=(x,135)
for k,x in (('off',188),('on',248),('tiny',356)): T['as:'+k]=(x,183)
for k,x in (('fast',248),('compat',412)): T['sd:'+k]=(x,135)
for k,x in (('0',188),('8',256),('16',332),('32',412),('64',492)): T['bc:'+k]=(x,183)
for k,x in (('5',188),('10',256),('25',328),('50',400)): T['pc:'+k]=(x,231)
for k,x in (('on',184),('off',244)): T['bm:'+k]=(x,135); T['se:'+k]=(x,183)
for k,x in (('1080',208),('1024',308),('720',404),('768',496),('480',584)): T['res:'+k]=(x,183)
PAGEOF={'res':'disp','cpu':'cpu','col':'disp','mp':'mem','as':'mem','sd':'sd','bc':'sd','pc':'sd','bm':'inp','se':'inp'}
PAGES=['sys','cpu','disp','mem','sd','inp']
class A:
    def __init__(s, start=True):
        s.t=1000; s.l=['100 parkbr']
    def add(s,d,o): s.t+=d; s.l.append(f'{s.t} {o}')
    def xy(s,x,y,d=220): s.add(d,f'move {x} {y}'); s.add(90,'click')
    def click(s,k): x,y=T[k]; s.xy(x+X,y+Y)
    def shot(s,n,d=250): s.add(d,f'move {W-320} {H-8}'); s.add(150,f'shot {n}')
    def key(s): s.add(250,'key 1C'); s.add(4,'key 9C')
    def menu(s,y=59): s.add(220,'move 26 9'); s.add(300,f'move 60 {y}'); s.add(150,'click'); s.add(700,'nop')
    def pages(s,tag):
        for p in PAGES: s.click(p); s.shot(f'{tag}-{p}')
    def helps(s,tag,pages=('cpu','disp','mem','sd','inp')):
        n={'cpu':1,'disp':1,'mem':2,'sd':3,'inp':2}
        for p in pages:
            s.click(p)
            for i in range(n[p]): s.click(f'n{i+1}'); s.shot(f'{tag}-help-{p}{i+1}')
    def choose(s,sets,tag):
        last=None
        for c in sets:
            p=PAGEOF[c.split(':')[0]]
            if p!=last:
                if last: s.shot(f'{tag}-{last}')
                s.click(p); last=p
            s.click(c)
        s.shot(f'{tag}-{last}')
    def save(s,tag): s.click('save'); s.shot(f'{tag}-alert',400); s.key(); s.shot(f'snap-{tag}',700)
    def write(s): open(os.path.join(os.path.dirname(__file__),name+'.actions'),'w').write('\n'.join(s.l)+'\n')
NINE=['cpu:fw','col:32','mp:strict','as:on','sd:compat','bc:16','pc:25','bm:off','se:on']
DEF=['cpu:max','col:16','mp:on','as:off','sd:fast','bc:32','pc:5','bm:on','se:off']


a=A(); a.add(0,'nop')
def opendisp(): a.menu(); a.click('disp')
def sv(tag): a.save(tag)
if kind=='five':   # all five sizes and back to the original, running 640x480
    opendisp(); a.shot('first')
    for k,t in (('720','s1'),('1024','s2'),('768','x')):
        pass
    for k,t in (('720','s720'),('768','s1024'),('1024','s1280x1024'),('480','s640'),('1080','s1080')):
        a.click('res:'+k); a.shot('chosen-'+t); sv(t)
    a.click('close'); a.add(500,'nop'); a.menu(); a.shot('reopened')
elif kind=='two':
    opendisp(); a.shot('first'); a.click('res:720'); a.shot('chosen'); sv('first'); a.click('res:480'); sv('second')
elif kind=='two2':
    opendisp(); a.shot('first'); a.click('res:768'); sv('third')
elif kind=='both':
    opendisp(); a.click('n2'); a.shot('help-res'); a.click('save'); a.shot('no-change',500)
    a.click('res:720'); a.click('col:32'); a.shot('chosen'); sv('both')
    a.click('res:768'); a.shot('unsaved'); a.click('cpu'); a.shot('other-page'); a.click('close'); a.shot('close-question',400); a.key(); a.shot('snap-after-question',900)
elif kind=='layout':
    opendisp(); a.shot('disp'); a.click('n2'); a.shot('help-res')
    for k in ('1024','720','768','480','1080'): a.click('res:'+k); a.shot('sel-'+k)
    a.click('n1'); a.shot('help-col'); a.click('res:720'); a.click('save'); a.shot('save-alert',500)
elif kind=='ref':
    opendisp(); a.shot('disp'); a.click('res:720'); a.shot('refused',600); a.key(); a.shot('after',500)
    a.click('col:32'); sv('planes')
elif kind=='ro':
    opendisp(); a.click('res:720'); a.click('col:32'); a.click('save'); a.shot('alert',500); a.key(); a.shot('failure',900); a.key(); a.shot('snap-after',700)
elif kind=='pages':
    a.menu(); a.pages('p'); a.helps('h')
elif kind=='dmg_cfg':
    opendisp(); a.shot('disp'); a.click('res:720'); a.shot('refused',600); a.key(); a.shot('snap-nowrite',900)
    a.click('col:32'); sv('planes')
elif kind=='dmg_cmd':
    opendisp(); a.shot('disp'); a.click('res:720'); a.click('col:32'); a.click('save'); a.shot('after-save',900); a.shot('snap-nowrite',900)
elif kind=='cmd':
    opendisp(); a.click('col:32'); sv('cmd')
elif kind=='empty':
    opendisp(); a.shot('disp'); a.click('res:720'); a.click('col:32'); sv('empty')
else: sys.exit('?')
a.write()
