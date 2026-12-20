import sys,struct
for fn in sys.argv[1:]:
    d=open(fn,'rb').read()
    print("==",fn,len(d),d[:6])
    w,h,fl,bg,ar=struct.unpack('<HHBBB',d[6:13])
    gct=fl&0x80; gsz=2<<(fl&7)
    print(" screen %dx%d flags=%02x gct=%d size=%d bg=%d aspect=%d"%(w,h,fl,bool(gct),gsz,bg,ar))
    p=13+(3*gsz if gct else 0)
    while p<len(d):
        b=d[p]
        if b==0x2c:
            l,t,iw,ih,f=struct.unpack('<HHHHB',d[p+1:p+10]); p+=10
            print(" image @%d left=%d top=%d %dx%d flags=%02x lct=%d interlace=%d"%(p-10,l,t,iw,ih,f,bool(f&0x80),bool(f&0x40)))
            if f&0x80: p+=3*(2<<(f&7))
            mcs=d[p]; p+=1; n=0;tot=0
            while p<len(d) and d[p]!=0:
                n+=1; tot+=d[p]; p+=d[p]+1
            print("  lzw min code size=%d subblocks=%d bytes=%d end@%d"%(mcs,n,tot,p))
            p+=1
        elif b==0x21:
            lab=d[p+1]; p+=2; n=0
            blocks=[]
            while p<len(d) and d[p]!=0:
                blocks.append(d[p+1:p+1+d[p]]); p+=d[p]+1
            p+=1
            print(" ext %02x blocks=%d first=%r"%(lab,len(blocks),blocks[0][:16] if blocks else b''))
        elif b==0x3b:
            print(" trailer @%d, trailing bytes %d"%(p,len(d)-p-1)); break
        else:
            print(" unknown byte %02x @%d, remaining %d"%(b,p,len(d)-p)); break
    else:
        print(" EOF without trailer")
