#!/usr/bin/env python3
"""act.py -> pages.actions, life.actions, qed.actions for the NewTOS 640x480 drives (mine; gen.py syntax)."""
import os
HERE=os.path.dirname(os.path.abspath(__file__))
T={n:(70,106+32*i) for i,n in enumerate(['sys','cpu','disp','mem','sd','inp'])}
PAGES=list(T)
class A:
    def __init__(s): s.t=1000; s.l=['100 parkbr','1000 nop']
    def add(s,d,o): s.t+=d; s.l.append(f'{s.t} {o}')
    def xy(s,x,y): s.add(220,f'move {x} {y}'); s.add(90,'click'); s.add(120,'nop')
    def click(s,k): s.xy(*T[k])
    def shot(s,n,d=250): s.add(d,'move 320 472'); s.add(150,f'shot {n}')
    def key(s): s.add(250,'key 1C'); s.add(4,'key 9C')
    def menu(s,y=59): s.add(220,'move 26 9'); s.add(300,f'move 60 {y}'); s.add(150,'click'); s.add(700,'nop')
    def pages(s,tag):
        for p in PAGES: s.click(p); s.shot(f'{tag}-{p}')
    def drag(s,x,y,nx,ny):
        s.add(220,f'move {x} {y}'); s.add(90,'down'); s.add(120,f'drag {nx} {ny}'); s.add(120,'up'); s.add(300,'nop')
    def write(s,n): open(f'{HERE}/{n}.actions','w').write('\n'.join(s.l)+'\n')
# pages, every help text, one save of CONFIG.TXT (resolution) and one of CMDLINE.TXT (colour depth)
a=A(); a.menu(); a.pages('p')
for p,rows in (('cpu',[114]),('disp',[114,162]),('mem',[114,162]),('sd',[114,162,210]),('inp',[114,162])):
    a.click(p)
    for i,y in enumerate(rows): a.xy(184,y); a.shot(f'help-{p}{i+1}')
a.click('disp'); a.xy(404,183); a.shot('res-chosen'); a.xy(188,423); a.shot('res-alert',400); a.key(); a.shot('snap-config',900)
a.xy(456,135); a.shot('col-chosen'); a.xy(188,423); a.shot('col-alert',400); a.key(); a.shot('snap-cmdline',900)
a.xy(580,423); a.shot('closed',500); a.menu(); a.shot('reopened'); a.pages('after')
a.write('pages')
# open, move, covered, topped, closed (closer, button), reopened
a=A(); a.menu(); a.shot('open')
a.drag(200,70,216,94); a.shot('moved')
a.add(220,'move 40 40'); a.add(90,'dclick'); a.add(500,'nop'); a.shot('covered')
a.xy(30,400); a.shot('topped')
a.xy(29,94); a.shot('closed-closer'); a.menu(); a.shot('reopened1')
a.xy(596,447); a.shot('closed-button'); a.menu(); a.shot('reopened2')
a.write('life')
# beside QED; QED quits with the panel open; open again in the desktop
a=A(); a.shot('qed',600); a.menu(); a.shot('over-qed'); a.click('disp'); a.shot('over-qed-disp')
a.add(220,'move 110 9'); a.add(300,'move 110 27'); a.add(150,'click'); a.add(900,'nop'); a.shot('qed-window')
a.xy(20,438); a.shot('panel-topped')
a.xy(320,30); a.shot('qed-topped'); a.add(300,'key 1D'); a.add(10,'key 10'); a.add(10,'key 90'); a.add(10,'key 9D'); a.add(1500,'nop'); a.shot('after-ctrlq'); a.menu(); a.shot('reopened-desktop')
a.write('qed')
