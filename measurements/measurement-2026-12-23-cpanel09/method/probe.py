#!/usr/bin/env python3
"""probe.py <scratch tree>: temporary instrumentation, never committed. Every successful
v_opnvwk and every v_clsvwk prints one serial line "[vwk] o|c <handle>"."""
import sys
t=sys.argv[1]
def sub(f,old,new):
    s=open(f).read()
    if new in s: return
    assert old in s,(f,old); open(f,'w').write(s.replace(old,new,1))
w=t+'/tos-api/src/vdi/workstation.rs'
sub(w,'            pb.set_contrl(6, handle);\n            true\n',
      '            pb.set_contrl(6, handle);\n            // SAFETY: probe.\n            unsafe { vwk_probe(b\'o\', handle) };\n            true\n')
sub(w,'    unsafe { vwk::free_handle(handle) };\n','    unsafe { vwk::free_handle(handle) };\n    // SAFETY: probe.\n    unsafe { vwk_probe(b\'c\', handle) };\n')
s=open(w).read()
if 'fn vwk_probe(op' not in s:
    i=s.index('/// Opcode 100')
    open(w,'w').write(s[:i]+'unsafe extern "Rust" {\n    fn vwk_probe(op: u8, handle: i16);\n}\n\n'+s[i:])
m=t+'/kernel/src/main.rs'
s=open(m).read()
if 'fn vwk_probe' not in s:
    open(m,'a').write('\n#[unsafe(no_mangle)]\nfn vwk_probe(op: u8, handle: i16) {\n    kernel::kprintln!("[vwk] {} {}", op as char, handle);\n}\n')
