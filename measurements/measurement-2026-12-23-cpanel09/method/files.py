#!/usr/bin/env python3
"""files.py OLDRUN NEWRUN : CONFIG/CMDLINE/.BAK/.NEW/.OLD of every snapshot and the final card,
old accessory against new, byte for byte; fsck_msdos -n of every image's FAT partition."""
import subprocess,glob,os,sys,hashlib
B=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); os.chdir(B+'/run')
NAMES=['CONFIG.TXT','CONFIG.BAK','CONFIG.NEW','CONFIG.OLD','CMDLINE.TXT','CMDLINE.BAK','CMDLINE.NEW']
def rd(img,n):
    r=subprocess.run(['mtype','-i',img+'@@32256','::'+n],capture_output=True)
    return r.stdout if r.returncode==0 else None
def fsck(img):
    part=img+'.fat'
    with open(img,'rb') as f, open(part,'wb') as g:
        f.seek(32256); g.write(f.read())
    r=subprocess.run(['fsck_msdos','-n',part],capture_output=True,text=True); os.remove(part)
    return r.returncode
old,new=sys.argv[1:3]
imgs=sorted(os.path.basename(p) for p in glob.glob(new+'/snap*.img'))
pairs=[(old+'/'+i,new+'/'+i) for i in imgs]+[(old+'.sd',new+'.sd')]
bad=0
for a,b in pairs:
    print(f'== {a} | {b}  fsck {fsck(a)} {fsck(b)}')
    for n in NAMES:
        x,y=rd(a,n),rd(b,n)
        if x is None and y is None: continue
        same=x==y; bad+=not same
        print(f'   {n:12} {"SAME" if same else "DIFFERENT"} {None if y is None else (len(y),hashlib.sha256(y).hexdigest()[:16])}',
              repr(y.decode("latin1")) if n.startswith("CMD") and y is not None else '')
print('different',bad)
