#!/usr/bin/env python3
"""texts.py OLDREV NEWREV (cwd = tree): every explanation array of the pages, joined by
one space, compared word for word; line lengths and counts of the new ones."""
import re,subprocess,sys
def load(rev):
    out={}
    for p in ('system','cpu','display','memory','sdcard','input'):
        src=subprocess.check_output(['git','show',f'{rev}:sdk/cpanel/pages/pg_{p}.c'],text=True)
        for m in re.finditer(r'static const char \*(\w*(?:help|intro))\[\] = \{(.*?)\n\};',src,re.S):
            lines=[]
            for entry in re.split(r'",\s*(?:\n|$)',m.group(2).strip()+'\n'):
                parts=re.findall(r'"((?:[^"\\]|\\.)*)',entry) if entry.count('"')<2 else re.findall(r'"((?:[^"\\]|\\.)*)"?',entry)
                if parts: lines.append(''.join(parts))
            out[f'{p}.{m.group(1)}']=lines
    return out
o,n=load(sys.argv[1]),load(sys.argv[2])
assert o.keys()==n.keys(),(o.keys(),n.keys())
bad=0
for k in o:
    a=' '.join(o[k]).split(); b=' '.join(n[k]).split()
    same=a==b; bad+=not same
    print(f'{k:22} words {len(a):3}/{len(b):3} lines {len(o[k])}->{len(n[k])} longest {max(map(len,n[k]))} {"SAME" if same else "DIFFERENT"}')
print('arrays',len(o),'different',bad)
