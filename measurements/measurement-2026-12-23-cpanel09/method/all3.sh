cd /Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/m
for n in life2; do bash arm.sh $n desktop=$n > /Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/log/arm-$n.log 2>&1 || echo ARM FAIL $n; done
bash drv.sh life2 life2 new &
for v in old new; do
 CONFIG=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/m/ref/include.txt bash drv.sh ref-include-$v ref-$v $v &
 CONFIG=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/m/ref/key.txt bash drv.sh ref-key-$v ref-$v $v &
 CONFIG=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/m/ref/ctrl.txt bash drv.sh ref-ctrl-$v ref-$v $v &
 CONFIG=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/m/ref/filter.txt bash drv.sh ref-filter-$v ref-$v $v &
 wait
 CONFIG=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/m/ref/twice.txt bash drv.sh ref-twice-$v ref-$v $v &
 CONFIG=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/m/ref/big.txt bash drv.sh ref-big-$v ref-$v $v &
 CMDLINE=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/m/ref/bigcmd.txt bash drv.sh ref-bigcmd-$v ref-$v $v &
 DAMAGE="CMDLINE TXT" bash drv.sh ref-dmg-$v ref-$v $v &
 CONFIG=none bash drv.sh ref-none-$v ref-$v $v &
 wait
done
