# actions writer: act.py NAME  -> NAME.actions
import sys
TOP={'sys':(80,106),'mem':(80,138),'sd':(80,170)}
PT={'name1':(184,114),'name2':(184,162),'name3':(184,210),
 'mp0':(188,135),'mp1':(248,135),'mp2':(320,135),
 'as0':(188,183),'as1':(248,183),'as2':(356,183),
 'sdF':(248,135),'sdC':(412,135),
 'c0':(188,183),'c8':(256,183),'c16':(332,183),'c32':(412,183),'c64':(492,183),
 'p5':(188,231),'p10':(256,231),'p25':(328,231),'p50':(400,231),
 'save':(188,423),'undo':(284,423),'close':(580,423),'closer':(14,70),
 'cancel':(405,268),'discard':(319,268)}
PT.update(TOP)
class A:
    def __init__(s): s.t=100; s.l=['100 parkbr','400 move 38 35','700 dclick','1700 move 26 9','2000 move 60 75','2200 click']; s.t=2200
    def add(s,dt,op): s.t+=dt; s.l.append(f'{s.t} {op}')
    def click(s,k):
        x,y=PT[k] if isinstance(k,str) else k
        s.add(220,f'move {x} {y}'); s.add(90,'click')
    def shot(s,n,d=250): s.add(d,'move 320 472'); s.add(150,f'shot {n}')
    def key(s):
        s.add(250,'key 1C'); s.add(4,'key 9C')
    def openpanel(s):
        s.add(220,'move 26 9'); s.add(300,'move 60 75'); s.add(150,'click'); s.add(700,'nop')
    def write(s,n): open(n+'.actions','w').write('\n'.join(s.l)+'\n')
R={1:(['mp0','as1'],['sdC','c0','p10']),2:(['mp2','as2'],['sdF','c8','p25']),3:(['mp1','as0'],['sdC','c16','p50']),
   4:(['mp0','as1'],['sdF','c64','p5']),5:(['mp1','as0'],['sdF','c32','p5'])}
def helps(a,p):
    a.click('mem'); a.shot(p+'02-mem')
    a.click('name1'); a.shot(p+'03-help-memprot')
    a.click('name2'); a.shot(p+'04-help-asid')
    a.click('sd'); a.shot(p+'05-sd')
    a.click('name1'); a.shot(p+'06-help-sdmode')
    a.click('name2'); a.shot(p+'07-help-cache')
    a.click('name3'); a.shot(p+'08-help-share')

# c: all helps, five save rounds, Undo, Cancel, Discard, Save on close
a=A(); a.shot('01-system',600); helps(a,'')
for n,(m,s) in R.items():
    a.click('mem')
    for k in m: a.click(k)
    a.shot(f'r{n}-mem-chosen')
    a.click('sd')
    for k in s: a.click(k)
    a.shot(f'r{n}-sd-chosen')
    a.click('save'); a.shot(f'r{n}-alert',350)
    a.key(); a.shot(f'snap-r{n}',600)
a.click('c8'); a.shot('u1-unsaved'); a.click('undo'); a.shot('u2-undone')
a.click('c8'); a.click('close'); a.shot('u3-close-alert',350); a.click('cancel'); a.shot('u4-cancelled',350)
a.click('closer'); a.shot('u5-closer-alert',350); a.click('discard'); a.shot('u6-discarded',350)
a.openpanel(); a.shot('u7-reopened',300)
a.click('p10'); a.click('close'); a.shot('u8-close-alert',350); a.key(); a.shot('snap-u9',600)
a.openpanel(); a.shot('u10-reopened',300); a.click('mem'); a.shot('u11-mem',300)
a.write('c')
# rb: 32 planes (start file as kernel command line): all pages, all help texts
a=A(); a.shot('01-system',600); helps(a,''); a.write('rb')
# o: values without a button ("Now: ..., next: ...")
a=A(); a.shot('01-system',600); helps(a,''); a.click('mem'); a.shot('09-mem'); a.click('mp2'); a.shot('10-mem-unsaved'); a.click('sd'); a.shot('11-sd')
a.click('save'); a.shot('12-alert',350); a.key(); a.shot('snap-13',600); a.write('o')
# n: no start file
a=A(); a.click('mem'); a.shot('01-nofile'); a.click('mp2'); a.shot('03-chosen'); a.click('save'); a.shot('04-alert',350); a.key(); a.shot('snap-05',600); a.click('sd'); a.shot('06-sd'); a.write('n')
# l: file of 4 KB or more
a=A(); a.click('mem'); a.shot('01-mem'); a.click('name1'); a.shot('02-help'); a.click('sd'); a.shot('05-sd'); a.write('l')
