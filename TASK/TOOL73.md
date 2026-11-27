# TOOL73 — `land` and `accept` remove the developer's scratch although the receipt's `Agent:` line carries a name

Status: OPEN (2026-11-27) | Priority: P3

Type: developer (host tool), then tester. Owner decision 2026-11-27. Spec: n/a, host tool.

## Facts

- `cargo xtask land` and `cargo xtask accept` delete the scratch directories of the agents a ticket's receipts record
  (`Agent:` header lines; `tools/xtask/src/scratch.rs`, through `remove_agent_dir` in `tools/hooks/agent-scratch.sh`).
- On 2026-11-27 they refused for every developer of SND06, BIOS22 and XBIOS06: the receipts hold
  `Agent: developer-bios22 (Opus, agent a0ddd1d14851f7f0e)` and the id check prints
  "agent id '…' is not [A-Za-z0-9_-]; nothing removed". The lead removed the directories by hand
  (`cargo xtask scratch-clean <id>`), 6-12 GiB each.
- The developer brief asks for `Agent: <your agent name>` (`.claude/agents/developer.md`, section "Receipt"); a name
  is not the id that names `target-agents/agent-<id>/`. Testers wrote `Agent: tester-<id>`.
- `cargo xtask accept` also refuses the directory of the tester that is still running; that part is intended.

## Work

1. Decide with the owner's brief text in mind which form the receipt header carries (the bare agent id, or a name
   plus the id) and make one of: the brief and the header check require the id form, or the scratch step extracts the
   id from the line (the 17-character `a…` id after `agent `). Keep the refusal for anything else.
2. Host tests for the accepted forms and for a refused line.

## Acceptance

- A receipt with the header form the developer brief prescribes lets `land` remove that developer's scratch
  directory; an id that does not match `[A-Za-z0-9_-]` after extraction is still refused with the same message.
- `cargo xtask test` green.
