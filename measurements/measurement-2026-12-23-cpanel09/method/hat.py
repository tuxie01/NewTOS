#!/usr/bin/env python3
"""hat.py <run dir> <actions file> [hatari args...]
Pinned oracle ROM, pinned hatari.cfg (tools/oracle/oracle.env), empty HOME, SDL dummy video.
STAGE="name=hostpath ..." fills the GEMDOS drive C:. The mouse is EmuTOS' keyboard mouse
(Alt+arrows 8 px, Alt+Insert = left button) over Hatari's command fifo.
Actions: wait S | go X Y | click | dclick | drag X Y | key SCAN | ctrl SCAN | shot NAME
The pointer position is tracked from the home corner (0,0)."""
import os,sys,subprocess,time,shutil,glob
W='/Volumes/Daten/Development/PiRusTOS'
env=dict(l.strip().split('=',1) for l in open(W+'/tools/oracle/oracle.env') if '=' in l and l[0]!='#')
run,act=sys.argv[1:3]; extra=sys.argv[3:]
run=os.path.abspath(run)
for d in ('hd','home','shots'): os.makedirs(f'{run}/{d}')
for f in os.environ.get('STAGE','').split():
    n,p=f.split('=',1); os.makedirs(os.path.dirname(f'{run}/hd/{n}'),exist_ok=True); shutil.copy(p,f'{run}/hd/{n}')
fifo=run+'/fifo'
argv=[env['ORACLE_HATARI'],'--configfile',env['ORACLE_HATARI_CFG'],*extra,'--tos',env['ORACLE_ROM'],
  '--sound','off','--conout','2','--statusbar','off','--drive-led','off','--screenshot-dir',run+'/shots',
  '--screenshot-format','png','--cmd-fifo',fifo,'-d',run+'/hd','--gemdos-drive','C']
open(run+'/cmdline.txt','w').write(' '.join(argv)+'\n')
p=subprocess.Popen(argv,env=dict(os.environ,HOME=run+'/home',SDL_VIDEODRIVER='dummy'),
  stdout=open(run+'/hatari.log','w'),stderr=subprocess.STDOUT)
while not os.path.exists(fifo): time.sleep(.1)
f=open(fifo,'w')
def cmd(s,t=.04): f.write(s+'\n'); f.flush(); time.sleep(t)
ALT,CTL,UP,DN,LT,RT,INS=0x38,0x1d,0x48,0x50,0x4b,0x4d,0x52
def kd(k): cmd(f'hatari-event keydown {k}')
def ku(k): cmd(f'hatari-event keyup {k}')
def tap(k): kd(k); ku(k)
pos=[0,0]
def home():
    kd(ALT)
    for k in (LT,UP):
        for _ in range(170): tap(k)
    ku(ALT); pos[:]=[0,0]
def move(x,y,unit=8):
    """from the tracked position, in 8 px steps only (Shift would move the pointer by itself:
    references/emutos/bios/ikbd.c:362); y first"""
    kd(ALT)
    for ax,(neg,pos_) in ((1,(UP,DN)),(0,(LT,RT))):
        n=round(((x,y)[ax]-pos[ax])/unit); k=pos_ if n>0 else neg
        for _ in range(abs(n)): tap(k)
        pos[ax]+=unit*n
    ku(ALT); time.sleep(.3)
# With the button key held, the release of an arrow key sends the last packet once more
# (bios/ikbd.c, handle_mouse_mode, default case): a tap then moves 16 px, hence unit=16.
def press(): kd(ALT); kd(INS)
def release(): ku(INS); ku(ALT)
try:
    for l in open(act):
        a=l.split('#')[0].split()
        if not a: continue
        c=a[0]
        if c=='dbg': cmd('hatari-debug '+' '.join(a[1:]),1.0)
        elif c=='wait': time.sleep(float(a[1]))
        elif c=='home': home()
        elif c=='go': move(int(a[1]),int(a[2]))
        elif c=='click': press(); time.sleep(.15); release(); time.sleep(.8)
        elif c=='dclick': press(); release(); press(); release(); time.sleep(1.5)
        elif c=='drag': press(); time.sleep(.4); move(int(a[1]),int(a[2]),16); time.sleep(.4); release(); time.sleep(1.2)
        elif c=='key': tap(int(a[1],0)); time.sleep(.8)
        elif c=='ctrl': kd(CTL); tap(int(a[1],0)); ku(CTL); time.sleep(1.5)
        elif c=='shot':
            old=set(glob.glob(run+'/shots/*.png')); cmd('hatari-shortcut screenshot',.7)
            new=set(glob.glob(run+'/shots/*.png'))-old
            assert new,'no screenshot '+a[1]
            for n in new: os.rename(n,f'{run}/shots/{a[1]}.png')
        else: sys.exit('unknown '+c)
        assert p.poll() is None,'Hatari ended'
    print('done',run)
finally: p.kill(); p.wait(); os.remove(fifo); shutil.rmtree(run+'/home',ignore_errors=True)
