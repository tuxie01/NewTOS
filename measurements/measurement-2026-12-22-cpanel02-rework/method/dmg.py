#!/usr/bin/env python3
"""dmg.py IMG NAME11 : start cluster of the root entry NAME11 -> 0xFFF0 (card of tools/mkcard.sh, partition at LBA 63)."""
import struct,sys
p,name=sys.argv[1],sys.argv[2].encode(); off=32256
f=open(p,'r+b'); f.seek(off); bs=f.read(512)
res=struct.unpack_from('<H',bs,14)[0]; nf=bs[16]; re=struct.unpack_from('<H',bs,17)[0]; spf=struct.unpack_from('<H',bs,22)[0]
root=off+(res+nf*spf)*512
f.seek(root); d=bytearray(f.read(re*32))
i=next(i for i in range(0,len(d),32) if d[i:i+11]==name)
print(name.decode(),'old cluster',struct.unpack_from('<H',d,i+26)[0],'size',struct.unpack_from('<I',d,i+28)[0],'-> fff0')
struct.pack_into('<H',d,i+26,0xFFF0); f.seek(root); f.write(d)
