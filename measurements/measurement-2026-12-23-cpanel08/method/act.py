import sys
ox,oy=5,61; W,H=640,480
class A:
    def __init__(s): s.t=1000; s.l=['100 parkbr','1000 nop']
    def add(s,d,o): s.t+=d; s.l.append(f'{s.t} {o}')
    def xy(s,x,y): s.add(200,f'move {x} {y}'); s.add(80,'click'); s.add(100,'nop')
    def shot(s,n,d=200): s.add(d,f'move {W//2} {H-8}'); s.add(130,f'shot {n}')
    def write(s,n): open(f'{n}.actions','w').write('\n'.join(s.l)+'\n')
def desk(a):  # open the Desk menu and hold it for the screendump
    a.add(220,'move 26 9'); a.add(300,'move 40 27'); a.add(300,'shot deskmenu')
a=A(); a.shot('desktop'); desk(a)
a.add(300,'move 60 59'); a.add(150,'click'); a.add(900,'nop'); a.shot('open')
for i,p in enumerate(['sys','cpu','disp','mem','sd','inp']): a.xy(ox+86,oy+58*i+28); a.shot(p)
a.write('open')
a=A(); desk(a); a.write('both')
# update claim: choose 32 planes and 1280x720, save; then (after the package is copied over the card) read back
a=A(); a.add(220,'move 26 9'); a.add(300,'move 60 59'); a.add(150,'click'); a.add(900,'nop')
a.xy(ox+86,oy+58*2+28); a.xy(455,124); a.xy(408,172); a.shot('chosen'); a.xy(ox+414,oy+383); a.shot('alert',350)
a.add(250,'key 1C'); a.add(4,'key 9C'); a.add(900,'nop'); a.shot('saved'); a.write('save')
a=A(); a.add(220,'move 26 9'); a.add(300,'move 60 59'); a.add(150,'click'); a.add(900,'nop')
a.xy(ox+86,oy+58*2+28); a.shot('back'); a.write('back')
