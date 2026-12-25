#!/usr/bin/env python3
# usage (from the repository root): python3 -I textrules.py FILE...
import sys, unicodedata
for p in sys.argv[1:]:
    b = open(p, 'rb').read(); s = b.decode('utf-8'); L = s.split('\n')
    print(p)
    print('  bytes', len(b), 'BOM', b[:3] == b'\xef\xbb\xbf', 'CR', b.count(13), 'TAB', b.count(9),
          'final-LF', b.endswith(b'\n'), 'trailing-blank', sum(l != l.rstrip() for l in L),
          'TODO-REL', s.count('TODO-REL'), '"0.7.2"', s.count('0.7.2'))
    print('  non-ascii', sorted({unicodedata.name(c) for c in s if ord(c) > 127}))
    print('  lines over 78 (line, length)', [(i + 1, len(l)) for i, l in enumerate(L) if len(l) > 78])
