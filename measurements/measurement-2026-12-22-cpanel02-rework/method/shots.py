#!/usr/bin/env python3
"""shots.py SOCK LOG OUTDIR TIMEOUT_S TICKS:NAME ... -- screendump when the injector's own
serial line '[inj] ... (+d)' reports d >= TICKS (guest 200 Hz clock since arming)."""
import json, os, re, socket, sys, time
sock_path, log_path, outdir, tmo = sys.argv[1:5]; tmo=float(tmo)
specs=[(int(a.split(':')[0]),a.split(':')[1]) for a in sys.argv[5:]]
t0=time.time()
while not os.path.exists(sock_path):
    if time.time()-t0>30: sys.exit("no sock")
    time.sleep(.2)
s=socket.socket(socket.AF_UNIX,socket.SOCK_STREAM)
for _ in range(100):
    try: s.connect(sock_path); break
    except OSError: time.sleep(.2)
f=s.makefile('rw',encoding='utf-8',newline='\n')
def cmd(o):
    f.write(json.dumps(o)+'\n'); f.flush()
    while True:
        m=json.loads(f.readline())
        if 'return' in m or 'error' in m: return m
f.readline(); cmd({"execute":"qmp_capabilities"})
done=0
while done<len(specs) and time.time()-t0<tmo:
    try: txt=open(log_path,errors='replace').read()
    except OSError: txt=''
    ds=[int(x) for x in re.findall(r'\(\+(\d+)\)',txt)]
    mx=max(ds) if ds else -1
    if mx>=specs[done][0]:
        time.sleep(0.5)
        p=os.path.abspath(os.path.join(outdir,specs[done][1]+'.png'))
        print(cmd({"execute":"screendump","arguments":{"filename":p,"format":"png"}}),specs[done][1],mx,flush=True)
        if specs[done][1].startswith('snap'):
            import subprocess
            time.sleep(1.5); subprocess.run(['cp','-c',os.environ['IMG'],p[:-4]+'.img'],check=True)
        done+=1
    else: time.sleep(.3)
print("shots done",done,"of",len(specs))
