# find-module.py <dump.bin> <dump base (int)> <pc (hex)> <module.NLD>...
# Looks for the .text section of every given ELF module in a physical memory
# dump and prints, for the module(s) found, the load base (= address of VMA 0)
# and pc - load base = the VMA of pc in that module's link map.
import sys, struct
dump = open(sys.argv[1], 'rb').read(); base = int(sys.argv[2], 0); pc = int(sys.argv[3], 16)
def text_of(path):
    e = open(path, 'rb').read()
    shoff, = struct.unpack_from('<Q', e, 0x28); shentsize, shnum, shstrndx = struct.unpack_from('<HHH', e, 0x3a)
    secs = [struct.unpack_from('<IIQQQQIIQQ', e, shoff + i * shentsize) for i in range(shnum)]
    stro = secs[shstrndx][4]
    for s in secs:
        name = e[stro + s[0]:e.index(b'\0', stro + s[0])].decode()
        if name == '.text':
            return s[3], e[s[4]:s[4] + s[5]]
for m in sys.argv[4:]:
    vma, t = text_of(m)
    i = dump.find(t)
    if i < 0:
        print("%-14s .text (%d bytes) not in the dump" % (m.split('/')[-1], len(t)))
        continue
    load = base + i - vma
    print("%-14s .text (%d bytes) found at PA 0x%x (VMA 0x%x) -> load base 0x%x, pc - base = VMA 0x%x %s"
          % (m.split('/')[-1], len(t), base + i, vma, load, pc - load,
             "(inside .text)" if vma <= pc - load < vma + len(t) else "(outside .text)"))
