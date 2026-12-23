cd "$(dirname "$0")"
bash drv.sh pages16 pages new & APPEND="serial=on vdiplanes=32" bash drv.sh pages32 pages new &
W=1920 H=1080 bash drv.sh big16 big new & W=1920 H=1080 APPEND="serial=on vdiplanes=32" bash drv.sh big32 big new &
bash drv.sh rounds-old rounds-old old & bash drv.sh rounds-new rounds-new new & wait
