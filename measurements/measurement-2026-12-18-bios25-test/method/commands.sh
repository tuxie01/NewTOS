# tester commands (wt = detached worktree of 50f4fcedb under target-agents/agent-a09554bb7542b2512)
make -C tosdump dumpbios-m68k ; make -C tosdump host-test
tools/hatari-oracle.sh tt|falcontc tosdump/build/DUMPBIOS.PRG tosdump/cases/bios-sysvars-hw-r1.tsv <out>
cargo xtask tosdump bios tosdump/cases/bios-sysvars-hw-r1.tsv --out <o> --reference tosdump/reference/EMUTOS-1a7484ab-BIOS-sysvars-hw.BIN --reference ...-hw-falcontc.BIN
cargo xtask tosdump bios tosdump/cases/bios-sysvars-r1.tsv --out <o> --reference ...BIOS-sysvars.BIN --reference ...BIOS-sysvars-falcontc.BIN
cargo xtask build --board qemu-virt ; cargo xtask build --board rpi4 ; cargo xtask test
