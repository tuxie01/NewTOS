#!/usr/bin/env python3
"""decode.py FONT_DATA.rs DESIGN.md PNG...: read the help box and status line of screendumps cell by
cell against the kernel's 8x16 font and compare the help text with design 7.2 / 7.3 word for word."""
import re, sys
from PIL import Image
src=open(sys.argv[1]).read().split('SYSTEM_FONT_8X16')[1].split('];\n')[0]
glyphs={}
for i,row in enumerate(re.findall(r'\[((?:0x[0-9a-f]{2},){16})\]',src)):
    g=tuple(int(v,16) for v in row.split(',')[:16])
    if 32<=i<127 or i==0xf8: glyphs.setdefault(g,chr(i))
def line(im,x,y,n):
    s=''
    for c in range(n):
        g=[]
        for r in range(16):
            b=0
            for k in range(8):
                p=im.getpixel((x+c*8+k,y+r))
                if sum(p)<200: b|=0x80>>k
            g.append(b)
        s+=glyphs.get(tuple(g),'?')
    return s.rstrip()
d=open(sys.argv[2]).read()
exp={}
sec=d.split('### 7.2')[1].split('## 8.')[0]
for h,t in re.findall(r'\*\*([^*\n]+)\*\*\n\n```text\n(.*?)\n```',sec,re.S): exp['intro '+h]=t.split('\n')
for h,t in re.findall(r'#### ([^\n]+)\n\n```text\n(.*?)\n```',sec,re.S): exp['help '+h]=t.split('\n')
for f in sys.argv[3:]:
    im=Image.open(f).convert('RGB')
    got=[line(im,156,274+16*i,58) for i in range(7)]
    while got and not got[-1]: got.pop()
    m=[k for k,v in exp.items() if v==got]
    print(f.split('/')[-1], 'HELP=', m[0] if m else 'NO-EXACT-MATCH '+repr(got))
    print('     status:', repr(line(im,148,396,58)))
    for n in range(3):
        a=line(im,164,114+48*n,56)
        if a: print('     row%d: %r'%(n,a))
