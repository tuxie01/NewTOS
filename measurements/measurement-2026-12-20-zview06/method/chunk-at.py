# chunk-at.py <dump.bin> <dump base> <address>... -- prints the libshare
# struct mem_chunk (LP64: long valid, pointer next, unsigned long size; lib.h)
# stored at each address of a physical memory dump, plus ALLOC_SIZE (the long
# after it, meaningful for a VAL_BORDER chunk).
import sys, struct
d = open(sys.argv[1], 'rb').read(); base = int(sys.argv[2], 0)
names = {0xf4ee0abc: 'VAL_FREE', 0xa11c0abc: 'VAL_ALLOC', 0xb04d0abc: 'VAL_BORDER'}
for a in sys.argv[3:]:
    a = int(a, 0); o = a - base
    v, n, s, x = struct.unpack_from('<QQQQ', d, o)
    print("0x%x: valid=0x%08x (%s) next=0x%x size=0x%x alloc_size=0x%x" % (a, v, names.get(v, '?'), n, s, x))
