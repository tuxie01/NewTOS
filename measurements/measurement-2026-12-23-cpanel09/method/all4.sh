cd /Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/m
bash arm.sh qed-old up:QED=qed-old > /Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/log/arm-qed-old.log 2>&1 || echo ARM FAIL
bash arm.sh qed-new up:QED=qed-new > /Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/log/arm-qed-new.log 2>&1 || echo ARM FAIL
bash arm.sh tera up:DESKTOP=tera > /Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/log/arm-tera.log 2>&1 || echo ARM FAIL
Q=/Volumes/Daten/Development/PiRusTOS/sdk/apps/qed/build
T=/Volumes/Daten/Development/PiRusTOS/sdk/apps/teradesk/build/dist
for v in old new; do DIRS=QED EXTRA="QED/QED.NAP=$Q/QED.NAP QED/qed.rsc=$Q/qed.rsc" INF=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/m/QED.INF bash drv.sh qed-$v qed-$v $v & done
DIRS=TERA EXTRA="TERA/DESKTOP.NAP=$T/DESKTOP.NAP TERA/desktop.rsc=$T/desktop.rsc TERA/icons.rsc=$T/icons.rsc TERA/cicons.rsc=$T/cicons.rsc" INF=/Volumes/Daten/Development/PiRusTOS/target-agents/agent-a7bc6787c75976a65/m/TERA.INF bash drv.sh tera tera new &
wait
