#!/usr/bin/env bash
# The runs of TASK/ZVIEW06's fix, in this order, one QEMU at a time
# (AGENT_DIR set, method/prepare.sh done, sdk/zview/build-zview.sh built).
M=$(cd "$(dirname "$0")" && pwd)
$M/run.sh r1-frog       'C:\IMAGES\FROG.GIF'           'serial=on'
$M/run.sh r2-enlwfis    'C:\IMAGES\ENLWFIS.GIF'        'serial=on'
$M/run.sh r3-enlwofis   'C:\IMAGES\ENLWOFIS.GIF'       'serial=on'
$M/run.sh r4-frogh199   'C:\IMAGES\FROGH199.GIF'       'serial=on'
$M/run.sh r5-frog-mpoff 'C:\IMAGES\FROG.GIF'           'serial=on memprot=off'
$M/run.sh c1-ticut      'C:\IMAGES\TICUT.GIF'          'serial=on'
$M/run.sh s2-ti         'C:\IMAGES\TI.GIF'             'serial=on'
for s in T.GIF T.GOD T.JPG T.NEO T.PC1 T.PI1 T.RAW T1.IMG T24.BMP T24.TGA T4.IMG T8.BMP TPAL.PNG TRGB.PNG TRLE.TGA; do
  $M/run.sh "p-$(echo "$s" | tr 'A-Z.' 'a-z-')" "C:\\ZVIEW\\SAMPLES\\$s" 'serial=on'
done
