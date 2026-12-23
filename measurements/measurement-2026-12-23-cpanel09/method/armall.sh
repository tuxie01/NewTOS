#!/bin/sh
cd /Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/m
for n in rounds-old rounds-new pages; do bash arm.sh $n desktop=$n > /Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/log/arm-$n.log 2>&1 || echo ARM FAIL $n; echo armed $n; done
W=1920 H=1080 bash arm.sh big desktop=big > /Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/log/arm-big.log 2>&1 || echo ARM FAIL big
W=640 H=400 bash arm.sh small desktop=small > /Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/log/arm-small.log 2>&1 || echo ARM FAIL small
for n in readback life ref-old ref-new; do bash arm.sh $n desktop=$n > /Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/log/arm-$n.log 2>&1 || echo ARM FAIL $n; echo armed $n; done
echo ALLARMED
