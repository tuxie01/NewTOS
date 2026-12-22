import sys,os
px=py=None;out=[]
def mv(t,dx,dy,b=0xF8): out.append(f"{t} {b} {dx&255} {dy&255}")
for l in open(sys.argv[1]):
    a=l.split()
    if not a or a[0].startswith('#'): continue
    t=int(a[0]);op=a[1]
    if op=='parkbr':
        for k in range(20): mv(t+k,127,127)
        px,py=int(os.environ.get("W",640))-1,int(os.environ.get("H",480))-1
    elif op=='move':
        x,y=int(a[2]),int(a[3]);dx,dy=x-px,y-py;k=0
        while dx or dy:
            sx=max(-127,min(127,dx));sy=max(-127,min(127,dy));mv(t+k,sx,sy);dx-=sx;dy-=sy;k+=1
        px,py=x,y
    elif op=='down': out.append(f"{t} 0xFA 0 0")
    elif op=='up': out.append(f"{t} 0xF8 0 0")
    elif op=='drag':
        x,y=int(a[2]),int(a[3]);dx,dy=x-px,y-py;k=0
        while dx or dy:
            sx=max(-127,min(127,dx));sy=max(-127,min(127,dy));mv(t+k,sx,sy,0xFA);dx-=sx;dy-=sy;k+=1
        px,py=x,y
    elif op=='click': out += [f"{t} 0xFA 0 0", f"{t+3} 0xF8 0 0"]
    elif op=='dclick': out += [f"{t} 0xFA 0 0", f"{t+3} 0xF8 0 0", f"{t+10} 0xFA 0 0", f"{t+13} 0xF8 0 0"]
    elif op in ('nop','shot'): out.append(f"{t} 0xF8 0 0")
    elif op=='key': out.append(f"{t} 0x{a[2]}")
print("\n".join(out))
