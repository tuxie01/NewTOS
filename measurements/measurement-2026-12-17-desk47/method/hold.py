import sys
p=sys.argv[1]+'/kernel/src/shell_loop.rs'
s=open(p).read()
a="    let ret = crate::launch::run_program_with_tail_rc(&cmd, &tail[..tlen]);\n"
assert s.count(a)==1
b=a+("    if !shell::gl_shgem() {\n"
"        crate::kprintln!(\"[hold] CONSOLE-HOLD-BEGIN\");\n"
"        let t0 = tos_api::bios::tick::hz_200();\n"
"        while tos_api::bios::tick::hz_200().wrapping_sub(t0) < 600 { core::hint::spin_loop(); }\n"
"        crate::kprintln!(\"[hold] CONSOLE-HOLD-END\");\n    }\n")
open(p,'w').write(s.replace(a,b))
