#!/usr/bin/env bash
# update.sh : panel saves (inj-save), then the trial package's KARTE/ is copied over the same card
# image (mtools, partition at LBA 63), then the panel is opened again (inj-back).
set -uo pipefail
A=$(cd "$(dirname "$0")/.." && pwd); cd $A/method; K=$A/cmp/new/NewTOS-0.7.2/KARTE; C=$A/run/upd.sd
I="$C@@32256"
drive() { specs=$(awk '$2=="shot"{print $1":"$3}' $1.actions | tr '\n' ' ')
  bash run.sh $A/bin/inj-$1.img $C $A/run/$1 $1 200 $specs | grep -v "'return'" | tail -2
  echo "exc=$(grep -ciE 'EXC|PANIC' $A/run/$1/$1-serial.log)"; }
show() { echo "--- $1"; mdir -b -/ -i "$I" ::/ | grep -iE 'config|cmdline|/ACC/'
  echo "CONFIG.TXT:"; mtype -i "$I" ::/config.txt | grep -E '^hdmi_(group|mode)'
  echo "CMDLINE.TXT: $(mtype -i "$I" ::/CMDLINE.TXT 2>&1)"; }
cp -c $A/run/pkg.sd $C; show before-save
drive save; show after-save
(cd $K && find . -type f | sed 's#^\./##' | while read -r f; do MTOOLS_SKIP_CHECK=1 mcopy -o -i "$I" "$f" "::/$f" || echo COPYFAIL $f; done)
show after-update
drive back
dd if=$C of=$A/run/upd-part.img bs=512 skip=63 2>/dev/null; fsck_msdos -n $A/run/upd-part.img | tail -3
