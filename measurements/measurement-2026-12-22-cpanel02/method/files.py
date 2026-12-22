#!/usr/bin/env python3
"""files.py: CONFIG/CMDLINE files of every snapshot and final card, compared byte for byte."""
import subprocess,glob,os,re
B=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(B+'/run')
ship=open(B+'/wt/boot/rpi4/config.txt','rb').read()
def rd(img,n):
    r=subprocess.run(['mtype','-i',img+'@@32256','::'+n],capture_output=True)
    return r.stdout if r.returncode==0 else None
def desc(d,base):
    if d is None: return 'absent'
    if d==ship: return 'SHIPPED(%d B)'%len(d)
    if d==base: return 'ORIGINAL-OF-CARD(%d B)'%len(d)
    if base is None: return repr(d[:80])
    a=base.split(b'\n'); b=d.split(b'\n')
    if len(a)==len(b):
        df=[(i+1,x,y) for i,(x,y) in enumerate(zip(a,b)) if x!=y]
        rep=base
        for i,x,y in df: pass
        return 'differs only in lines '+'; '.join('%d %s->%s'%(i,x.decode('latin1'),y.decode('latin1')) for i,x,y in df)+' (%d B)'%len(d)
    return 'other (%d B vs %d B)'%(len(d),len(base))
runs='five both ref_sec ref_twice ref_incl ref_key ref_big ref_bad ro two two2 l640 l640p32 l1920 l1920p32 none'.split()
for r in runs:
    cfg={'ref_sec':'ref_sec','ref_twice':'ref_twice','ref_incl':'ref_incl','ref_key':'ref_key','ref_big':'ref_big'}.get(r)
    base=open(B+'/m/%s.cfg'%cfg,'rb').read() if cfg else (None if r=='none' else ship)
    for img in sorted(glob.glob(r+'/snap*.img'),key=os.path.getmtime)+[r+'.sd']:
        ls=subprocess.run(['mdir','-b','-i',img+'@@32256','::'],capture_output=True,text=True).stdout.split()
        print('=== %s %s'%(r,img)); print('  root:',' '.join(x[3:] for x in ls))
        for n in ('CONFIG.TXT','CONFIG.BAK'):
            print('  %s: %s'%(n,desc(rd(img,n),base)))
        for n in ('CMDLINE.TXT','CMDLINE.BAK'):
            d=rd(img,n); print('  %s: %r'%(n,d if d is None else d.decode('latin1')))
