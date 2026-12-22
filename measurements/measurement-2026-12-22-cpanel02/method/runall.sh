#!/usr/bin/env bash
B=$(cd "$(dirname "$0")/.." && pwd); cd $B/m
drv(){ bash drv.sh "$@"; }
( drv five & drv both & drv ref_sec & drv ref_twice & wait )
( drv ref_incl & drv ref_key & drv ref_big & drv ref_bad & wait )
( W=1920 H=1080 drv two & drv ro & drv none & drv l640 & wait )
( APPEND="serial=on vdiplanes=32" drv l640p32 & W=1920 H=1080 drv l1920 & W=1920 H=1080 APPEND="serial=on vdiplanes=32" drv l1920p32 & wait )
cp -c $B/run/two.sd $B/run/two.sd.after-two
cp -c $B/run/two.sd $B/run/two2.sd
drv two2
echo ALLDONE
