#!/bin/bash
# Same dumps through the comparator before the change (3f4dcea02) and after (a48a00829).
# $1 = agent dir, $2 = output dir (absolute).
A=$1; O=$2; mkdir -p $O; M=$(cd "$(dirname "$0")" && pwd); R=$A/wt/tosdump/reference; C=$A/wt/tosdump/cases
cmpone() { n=$1; table=$2; ref=$3; dump=$4
  for v in old new; do t=$A/wt/tosdump/host/build/tosdiff; [ $v = old ] && t=$A/old/tosdump/host/build/tosdiff
    $t $C/$table.tsv $R/EMUTOS-1a7484ab-$ref.BIN $dump > $O/$n.$v.txt 2>&1; eval rc_$v=$?; done
  same=DIFFERENT; cmp -s $O/$n.old.txt $O/$n.new.txt && same=identical
  echo "$n old_rc=$rc_old [$(grep 'cases differ' $O/$n.old.txt)] new_rc=$rc_new [$(grep 'cases differ' $O/$n.new.txt)] output=$same"; }
while read -r name table ref; do cmpone AES-$name $table $ref $A/newtos/AES-$name/AES.BIN; done < $M/aes-tables.txt
cmpone AES-r1-vdiplanes32 aes-r1 AES $A/newtos/AES-r1-vdiplanes32/AES.BIN
cmpone BIOS bios-r1 BIOS $A/other/BIOS/BIOS.BIN
cmpone XBIOS xbios-system-r1 XBIOS-system $A/other/XBIOS/BIOS.BIN
cmpone GEMDOS gemdos-mc-paths BIOS-mc-paths-disk $A/other/GEMDOS/BIOS.BIN
cmpone VDI vdi-r2 VDI-r2 $A/other/VDI/VDI.BIN
