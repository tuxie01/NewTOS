#!/usr/bin/env bash
# save.sh : card with foreign tokens -> choose 32, Save (save32) -> reboot with the saved line, choose 16, Save (save16)
set -uo pipefail
A=$(cd "$(dirname "$0")/.." && pwd)
cd "$A/wt"
bash "$A/m/card.sh" "$A/run/card.img" "$A/m/cmdline-seed.txt" >/dev/null || exit 1
cp "$A/run/card.img.manifest" "$A/m/"
extract() { for f in CMDLINE.TXT CMDLINE.BAK CMDLINE.NEW; do if mcopy -n -o -i "$A/run/card.img@@32256" "::$f" "$A/run/$1-$f" 2>/dev/null; then echo "== $f $(wc -c < "$A/run/$1-$f" | tr -d ' ') bytes"; xxd "$A/run/$1-$f"; else echo "== $f absent"; fi; done; }
shots() { for s in 800:desk 2400:dialog 3800:popup 4800:chosen 6200:confirm 7400:saved 8600:closed; do printf '%s:%s-%s ' "${s%:*}" "$1" "${s#*:}"; done; }
extract before > "$A/out/files-before.txt"
APPEND="console=tty1 serial=on quiet" bash "$A/m/run.sh" "$A/bin/save32.img" "$A/run/card.img" "$A/out" save32 150 $(shots save32)
extract after32 > "$A/out/files-after-save32.txt"; cp "$A/run/card.img" "$A/run/card-after32.img"
APPEND="$(tr -d '\r\n' < "$A/run/after32-CMDLINE.TXT")" bash "$A/m/run.sh" "$A/bin/save16.img" "$A/run/card.img" "$A/out" save16 150 $(shots save16)
extract after16 > "$A/out/files-after-save16.txt"
