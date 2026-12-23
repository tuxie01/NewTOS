cd /Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/m
for n in beh-old beh-new; do bash arm.sh $n desktop=$n > /Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/log/arm-$n.log 2>&1 || echo ARM FAIL $n; done
for r in r1 r2; do mkdir -p /Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/run/back-$r; cp -c /Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/run/rounds-new/snap-$r.img /Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/run/back-$r.sd; done
IMGREADY=1 bash drv.sh back-r1 readback new & IMGREADY=1 bash drv.sh back-r2 readback new &
bash drv.sh life life new & W=640 H=400 bash drv.sh small small new & W=640 H=400 bash drv.sh small-old small old &
wait
bash drv.sh beh-old beh-old old & bash drv.sh beh-new beh-new new & wait
