#!/usr/bin/env bash
# The runs of this directory, in this order, one QEMU at a time.
M=$(cd "$(dirname "$0")" && pwd)
$M/run.sh r1-frog         'C:\IMAGES\FROG.GIF'     'serial=on'             150
$M/run.sh r2-enlwfis      'C:\IMAGES\ENLWFIS.GIF'  'serial=on'             150
$M/run.sh r3-enlwofis     'C:\IMAGES\ENLWOFIS.GIF' 'serial=on'             150
$M/run.sh r4-frogh199     'C:\IMAGES\FROGH199.GIF' 'serial=on'             90
$M/run.sh r5-frog-mpoff   'C:\IMAGES\FROG.GIF'     'serial=on memprot=off' 90
