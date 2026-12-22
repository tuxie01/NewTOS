#!/usr/bin/env python3
"""act.py RUN W H -> RUN.actions. Click points are 640x480 screen coordinates, shifted to the centred window."""
import sys, os
name, W, H = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]); X, Y = (W-640)//2, (H-480)//2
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

def si_click(a,k,cur,new):
    by=223+21*k; ph_top=by-cur*16
    a.xy(486,by+8); a.add(600,'nop'); a.xy(486,ph_top+new*16+8); a.add(300,'nop')
def nshot(a,n,d=250): a.add(d,f'shot {n}')
a=A(); a.add(0,'nop')
if name=='a':      # all pages, all help texts, nine settings chosen, saved, reopened, set to defaults, saved
    a.menu(); a.pages('p'); a.helps('a'); a.choose(NINE,'chosen'); a.save('nine')
    a.click('close'); a.menu(); a.pages('reopen'); a.choose(DEF,'def'); a.save('defaults'); a.click('close'); a.menu(); a.pages('afterdef')
elif name=='b':    # booted with the nine saved tokens: running values, 32 planes
    a.menu(); a.pages('p'); a.helps('b',('cpu','disp','inp')); a.choose(DEF,'def'); a.save('defaults'); a.pages('after')
elif name in ('c','d'):
    a.menu(); a.pages('p'); a.helps(name,('cpu','disp','inp'))
elif name=='e':   # System Info <-> Control Panel, same boot (card: CPANEL.NAC, SYSACC.NAC)
    CUR=[1,0,0,0,3,0,0,1,0]; S2=[0,2,1,1,1,1,1,0,1]
    S3=['mp:strict','as:on','sd:fast','cpu:max','bc:64','pc:50','bm:on','se:off','col:16']
    a.add(220,'move 26 9'); a.add(400,'move 60 60'); nshot(a,'menu'); a.add(100,'move 60 59'); a.add(150,'click'); a.add(900,'nop'); a.shot('si-open',400)
    for k in range(9): si_click(a,k,CUR[k],S2[k])
    a.shot('si-chosen',400); a.xy(74,455); a.shot('si-alert',500); a.key(); a.shot('snap-si-saved',900)
    a.xy(566,455); a.add(900,'nop'); a.shot('si-closed')
    a.menu(75); a.pages('panel-after-si'); a.choose(S3,'panel-choose'); a.save('panel-saved'); a.click('close'); a.add(600,'nop')
    a.menu(59); a.shot('si-after-panel',900); a.xy(470,455); a.shot('si-closed2',600)
elif name in ('t','q'):
    a.add(500,'move 26 9'); a.add(400,'move 60 60'); nshot(a,'menu',300); a.add(100,'move 60 '+os.environ.get('Y','59')); a.add(150,'click'); a.add(900,'nop'); a.shot('open',300)
    for p,n in (('cpu',1),('disp',1),('inp',2)):
        a.click(p); a.shot('page-'+p)
        for i in range(n): a.click(f'n{i+1}'); a.shot(f'help-{p}{i+1}')
    a.choose(['cpu:fw','col:32','res:720','se:on'],'chosen'); a.save('saved'); a.click('close'); a.shot('closed',500)
    a.menu(int(os.environ.get('Y','59'))); a.shot('reopened',500)
elif name=='s':   # the standard image: both Desk entries
    a.add(220,'move 26 9'); a.add(400,'move 120 59'); nshot(a,'menu',300); a.add(150,'click'); a.add(900,'nop'); a.shot('first',300)
    a.click('cpu'); a.shot('first-cpu'); a.click('close'); a.add(600,'nop'); a.menu(75); a.shot('second',500); a.click('inp'); a.shot('second-inp')
else: sys.exit('?')
a.write()
