#!/usr/bin/env python3
"""act.py : writes the injector action files (gen.py syntax). The same operations for the
accessory of ee92ce6cf (old layout: coordinates read from its screens) and of 948332efc
(new layout: computed from core/draw.c, work area at 5,61 on 640x480, 645,361 on 1920x1080)."""
import os
HERE=os.path.dirname(os.path.abspath(__file__))
PAGES=['sys','cpu','disp','mem','sd','inp']
CH={'clock':['Fixed at maximum','Firmware-controlled'],'planes':['16-plane high colour','32-plane true colour'],
 'res':['1920x1080','1280x1024','1280x720','1024x768','640x480'],'memprot':['Off','On','Strict'],
 'asid':['Off','On','Test (rollover)'],'sd':['Fast (multi-block)','Compatibility'],'bc':['Off','8 MB','16 MB','32 MB','64 MB'],
 'pct':['5 %','10 %','25 %','50 %'],'mouse':['On','Off'],'serial':['On','Off']}
AT={'clock':('cpu',0),'planes':('disp',0),'res':('disp',1),'memprot':('mem',0),'asid':('mem',1),
 'sd':('sd',0),'bc':('sd',1),'pct':('sd',2),'mouse':('inp',0),'serial':('inp',1)}
OLDX={'clock':[239,419],'planes':[255,455],'res':[208,308,404,496,584],'memprot':[187,247,319],'asid':[187,247,355],
 'sd':[247,411],'bc':[187,255,331,411,491],'pct':[187,255,327,399],'mouse':[183,243],'serial':[183,243]}
class A:
    def __init__(s,old=False,W=640,H=480):
        s.old=old; s.W=W; s.H=H; s.t=1000; s.l=['100 parkbr','1000 nop']; s.page=None
        s.ox,s.oy=(5,61) if W==640 else (645,361)
    def add(s,d,o): s.t+=d; s.l.append(f'{s.t} {o}')
    def xy(s,x,y): s.add(200,f'move {x} {y}'); s.add(80,'click'); s.add(100,'nop')
    def shot(s,n,d=200): s.add(d,f'move {s.W//2} {s.H-8}'); s.add(130,f'shot {n}')
    def ret(s): s.add(250,'key 1C'); s.add(4,'key 9C'); s.add(400,'nop')
    def key(s,sc): s.add(200,f'key {sc:02X}'); s.add(4,f'key {sc|0x80:02X}'); s.add(200,'nop')
    def menu(s,y=59): s.add(220,'move 26 9'); s.add(300,f'move 60 {y}'); s.add(150,'click'); s.add(700,'nop')
    def drag(s,x,y,nx,ny):
        s.add(220,f'move {x} {y}'); s.add(90,'down'); s.add(120,f'drag {nx} {ny}'); s.add(120,'up'); s.add(300,'nop')
    def topic(s,p):
        i=PAGES.index(p); s.page=p
        if s.old: s.xy(70,106+32*i)
        else: s.xy(s.ox+86,s.oy+58*i+28)
    def _y(s,n,npage):  # new: top of setting block n
        return 34+n*(44 if npage>2 else 48)
    def _npage(s,p): return sum(1 for v in AT.values() if v[0]==p)
    def pick(s,set_,i,topic=True):
        p,n=AT[set_]
        if topic and s.page!=p: s.topic(p)
        if s.old: s.xy(OLDX[set_][i],135+48*n)
        else:
            x=185
            for k,c in enumerate(CH[set_]):
                w=8*len(c)+17
                if k==i: break
                x+=w
            s.xy(s.ox+x+w//2,s.oy+s._y(n,s._npage(p))+18+11)
    def name(s,p,n):
        if s.page!=p: s.topic(p)
        if s.old: s.xy(184,114+48*n)
        else: s.xy(s.ox+215,s.oy+s._y(n,s._npage(p))+8)
    def button(s,b):
        if s.old: s.xy(*{'save':(188,423),'undo':(283,423),'close':(580,423)}[b])
        else: s.xy(s.ox+{'save':414,'undo':498,'close':582}[b],s.oy+399-16)
    def closer(s): s.xy(14,70) if s.old else s.xy(14,s.oy-10)
    def pages(s,tag):
        for p in PAGES: s.topic(p); s.shot(f'{tag}-{p}')
    def write(s,n): open(f'{HERE}/{n}.actions','w').write('\n'.join(s.l)+'\n')

def variants(name,fn,**kw):
    for v in ('old','new'):
        a=A(old=v=='old',**kw); fn(a); a.write(f'{name}-{v}')

# ---- pages (new only): six pages, ten explanations, leftovers against a full repaint
def pages(a):
    a.menu(); a.pages('p')
    for p,k in (('cpu',1),('disp',2),('mem',2),('sd',3),('inp',2)):
        for n in range(k): a.name(p,n); a.shot(f'help-{p}{n+1}')
    a.pick('res',2); a.pick('planes',1); a.pick('planes',0); a.name('disp',0); a.shot('part')
    def full(tag):
        a.add(200,f'move 30 26'); a.add(90,'dclick'); a.add(600,'nop'); a.shot(f'covered-{tag}')
        a.xy(30 if a.W==640 else 670, a.H-60); a.shot(f'full-{tag}')
    full('disp')
    a.button('undo'); a.shot('undone')
    a.pick('asid',2); a.pick('asid',1); a.name('mem',1); a.pick('memprot',2); a.shot('part-mem')
    a.pick('serial',0); a.pick('serial',1); a.pick('serial',0); a.shot('part-inp')
    a.button('undo'); a.shot('undone-inp')
    for p in ('sys','sd','disp'): a.topic(p)
    a.shot('after-many')
a=A(); pages(a); a.write('pages')
a=A(W=1920,H=1080); pages(a); a.write('big')
# ---- rounds: every setting chosen, saved, read back, three times
def rounds(a):
    a.menu(); a.pages('p')
    for s,i in (('clock',1),('planes',1),('res',2),('memprot',2),('asid',1),('sd',1),('bc',1),('pct',2),('mouse',1),('serial',0)):
        a.pick(s,i)
        if s in ('clock','res','asid','pct','serial'): a.shot(f'r1-{a.page}')
    a.button('save'); a.shot('r1-alert',350); a.ret(); a.shot('snap-r1',700); a.shot('r1-saved')
    a.pick('bc',4); a.pick('bc',2); a.pick('res',1); a.pick('res',3); a.pick('pct',1)
    a.shot('r2-unsaved'); a.button('undo'); a.shot('r2-undone')
    for s,i in (('memprot',0),('asid',2),('bc',0),('pct',3),('res',4)): a.pick(s,i)
    a.button('close'); a.shot('r2-question',350); a.ret(); a.shot('snap-r2',700); a.shot('r2-closed')
    a.menu(); a.page=None; a.pages('r2')
    for s,i in (('clock',0),('planes',0),('res',0),('memprot',1),('asid',0),('sd',0),('bc',3),('pct',0),('mouse',0),('serial',1)):
        a.pick(s,i)
    a.button('save'); a.shot('r3-alert',350); a.ret(); a.shot('snap-r3',700); a.shot('r3-saved')
variants('rounds',rounds)
def readback(a): a.menu(); a.pages('back')
a=A(); readback(a); a.write('readback')
# ---- refusals and damaged files
def ref(a):
    a.menu(); a.topic('disp'); a.shot('open')
    a.pick('res',2); a.shot('res-click',350); a.ret(); a.shot('res-after')
    a.pick('planes',1); a.shot('planes-click',350); a.button('save'); a.shot('save-click',350); a.ret(); a.shot('snap-after',700)
variants('ref',ref)
# ---- life: moved, partly off the screen, covered, topped, closed, reopened
def life(a):
    a.menu(); a.topic('disp'); a.shot('open')
    a.drag(200,50,216,74); a.shot('moved')
    a.drag(216,74,200,50); a.shot('moved-back')
    a.drag(200,50,520,300); a.shot('off-br')
    a.key(0x50); a.shot('off-br-down'); a.key(0x48); a.shot('off-br-up')
    a.drag(520,300,200,50); a.shot('back-from-br')
    a.drag(500,50,60,50); a.shot('off-left')
    a.drag(60,50,500,50); a.shot('back-from-left')
    a.add(200,'move 30 26'); a.add(90,'dclick'); a.add(600,'nop'); a.shot('covered')
    a.xy(30,420); a.shot('topped')
    a.closer(); a.shot('closed-closer'); a.menu(); a.shot('reopened1')
    a.button('close'); a.shot('closed-button'); a.menu(); a.shot('reopened2')
a=A(); life(a); a.write('life')
def small(a): a.menu(); a.shot('small',400)
a=A(W=640,H=400); small(a); a.write('small')
# ---- behaviour: cursor keys, Cancel/Discard/Cancel of the questions, Undo, save from the closer
def beh(a):
    a.menu(); a.shot('open')
    a.key(0x50); a.shot('k-down1')
    for i in range(6): a.key(0x50)
    a.shot('k-bottom'); a.key(0x48); a.shot('k-up1')
    for i in range(6): a.key(0x48)
    a.shot('k-top'); a.page=None
    a.pick('asid',1); a.button('save'); a.shot('save-alert',350); a.xy(359,268); a.shot('snap-cancel',400)
    a.closer(); a.shot('q-closer',350); a.xy(408,268); a.shot('q-cancelled',300)
    a.button('close'); a.shot('q-button',350); a.xy(320,268); a.shot('discarded',400)
    a.menu(); a.page=None; a.topic('mem'); a.shot('after-discard')
    a.pick('asid',2); a.shot('chosen'); a.button('undo'); a.shot('undone')
    a.pick('clock',1); a.closer(); a.shot('q-save',350); a.ret(); a.shot('snap-closer-save',700)
    a.menu(); a.page=None; a.topic('cpu'); a.shot('after-save'); a.button('close'); a.shot('closed-no-question',300)
    a.menu(); a.shot('reopened')
variants('beh',beh)
# ---- life2: partly off the right edge (keys and a choice there), back, covered, topped
def life2(a):
    a.menu(); a.topic('disp'); a.shot('open')
    a.drag(200,50,620,50); a.shot('off-right')
    a.key(0x50); a.shot('off-down'); a.key(0x48); a.shot('off-up')
    a.xy(424+100,61+34+18+11); a.shot('off-click')      # second topic or choice: visible strip only
    a.drag(620,50,200,50); a.shot('back')
    a.add(200,'move 30 26'); a.add(90,'dclick'); a.add(600,'nop'); a.shot('covered')
    a.xy(20,440); a.shot('topped')
    a.closer(); a.shot('closed-closer'); a.menu(); a.shot('reopened1')
    a.button('close'); a.shot('closed-button'); a.menu(); a.shot('reopened2')
    a.xy(300,300); a.add(200,'nop'); a.shot('dummy')
a=A(); life2(a); a.write('life2')
# ---- programs: unsaved choice across a program's start and end; QED beside the panel
def qed(a):
    a.shot('qed',600); a.menu(); a.shot('over-qed'); a.pick('asid',1); a.shot('unsaved-in-qed')
    a.add(220,'move 110 9'); a.add(300,'move 110 27'); a.add(150,'click'); a.add(900,'nop'); a.shot('qed-window')
    a.xy(20,438); a.shot('panel-topped')
    a.xy(320,30); a.shot('qed-topped')
    a.add(300,'key 1D'); a.add(10,'key 10'); a.add(10,'key 90'); a.add(10,'key 9D'); a.add(1500,'nop'); a.shot('after-quit')
    a.menu(); a.shot('reopened-desktop')
    # a program started from the desktop while the panel is open with the unsaved choice
    a.add(200,'move 30 26'); a.add(90,'dclick'); a.add(900,'nop'); a.shot('c-window')
    a.add(200,'move 90 132'); a.add(90,'dclick'); a.add(900,'nop'); a.shot('qed-folder')
    a.add(200,'move 90 96'); a.add(90,'dclick'); a.add(2500,'nop'); a.shot('qed-started')
    a.menu(); a.shot('second-qed-panel')
    a.add(220,'move 110 9'); a.add(300,'move 110 27'); a.add(150,'click'); a.add(900,'nop')
    a.xy(320,30); a.add(300,'key 1D'); a.add(10,'key 10'); a.add(10,'key 90'); a.add(10,'key 9D'); a.add(1500,'nop'); a.shot('second-quit')
    a.menu(); a.shot('second-reopened')
    a.button('close'); a.shot('question',350); a.xy(320,268); a.shot('discarded',400)
variants('qed',qed)
def tera(a):
    a.shot('tera',900); a.menu(); a.shot('over-tera'); a.pick('asid',1); a.shot('unsaved')
    a.drag(200,50,520,50); a.shot('off-right')
    a.add(200,'move 196 50'); a.add(90,'dclick'); a.add(900,'nop'); a.shot('tera-window')
    a.xy(622,440); a.shot('panel-topped')
    a.drag(520,50,200,50); a.shot('moved-back')
    a.add(200,'move 196 50'); a.add(90,'dclick'); a.add(900,'nop'); a.shot('again')
a=A(); tera(a); a.write('tera')
