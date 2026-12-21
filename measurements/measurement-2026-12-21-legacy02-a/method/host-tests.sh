# Host tests cited by the LEGACY02 part A verdicts, run in the audit worktree at 00cb53cfa
set -x
cargo test -p tos-api --lib -- build:: vdi::workstation::tests::dev_tab_39
cargo test -p tos-api --test vdi_reference --test vdi_reference_overlay_bit --test aes_desk_prefs_radio --test aes_graf_growbox_desk --test aes_a100_a102_desk_menu_geometry
cargo test -p xtask -- programs_tests::desktop_depends_only_on_newtos_gem_and_tos_types
