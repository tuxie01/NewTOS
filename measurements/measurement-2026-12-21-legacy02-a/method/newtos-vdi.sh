# NewTOS side of the pre-flight table and of V03/V12 (run from the main tree, instruments current)
cd /Volumes/Daten/Development/PiRusTOS
cargo xtask tosdump vdi tosdump/cases/vdi-all.tsv \
  --tree target-agents/agent-a1bc5fa56d4ee4fdb/frozen \
  --out target-agents/agent-a1bc5fa56d4ee4fdb/wt/measurements/measurement-2026-12-21-legacy02-a/runs/vdi-all \
  --reference tosdump/reference/EMUTOS-1a7484ab-VDI-all-falcontc.BIN \
  --scratch target-agents/agent-a1bc5fa56d4ee4fdb/scratch
