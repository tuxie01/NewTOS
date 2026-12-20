import sys,struct
def data(d):
    fl=d[10]; p=13+(3*(2<<(fl&7)) if fl&0x80 else 0)
    while d[p]!=0x2c:
        p+=2
        while d[p]: p+=d[p]+1
        p+=1
    w,h=struct.unpack('<HH',d[p+5:p+9]); f=d[p+9]; p+=10
    if f&0x80: p+=3*(2<<(f&7))
    mcs=d[p];p+=1;out=b''
    while d[p]: out+=d[p+1:p+1+d[p]]; p+=d[p]+1
    return w,h,mcs,out
for fn in sys.argv[1:]:
    d=open(fn,'rb').read(); w,h,mcs,s=data(d)
    clear=1<<mcs; eoi=clear+1; cs=mcs+1; nxt=eoi+1
    tab={}; prev=None; pix=0; bitpos=0; nbits=len(s)*8; codes=0; anomalies=[]
    def get(cs):
        global bitpos
    while True:
        if bitpos+cs>nbits: anomalies.append(('eod-no-eoi',pix)); break
        v=0
        for i in range(cs):
            bp=bitpos+i
            v|=((s[bp>>3]>>(bp&7))&1)<<i
        bitpos+=cs; codes+=1
        if v==clear:
            cs=mcs+1; nxt=eoi+1; tab={}; prev=None; continue
        if v==eoi: break
        if prev is None:
            if v>=clear: anomalies.append(('first-code-not-literal',v,pix)); break
            ent=bytes([v])
        elif v<clear: ent=bytes([v])
        elif v in tab: ent=tab[v]
        elif v==nxt:
            pe=tab[prev] if prev>=clear else bytes([prev]); ent=pe+pe[:1]
        else:
            anomalies.append(('bad-code',v,'next',nxt,'pix',pix)); break
        if prev is not None and nxt<4096:
            pe=tab[prev] if prev>=clear else bytes([prev])
            tab[nxt]=pe+ent[:1]; nxt+=1
            if nxt==(1<<cs) and cs<12: cs+=1
        pix+=len(ent); prev=v
        maxpix=max(pix,0)
        mx=max(ent)
        if mx>=(1<<mcs): anomalies.append(('pixel>=colours',mx))
    print(fn,"%dx%d=%d mcs=%d codes=%d pixels=%d left_bits=%d"%(w,h,w*h,mcs,codes,pix,nbits-bitpos),anomalies[:5])
