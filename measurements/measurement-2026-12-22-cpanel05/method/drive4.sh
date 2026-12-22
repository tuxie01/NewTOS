#!/usr/bin/env bash
B=$(cd "$(dirname "$0")/.." && pwd); cd $B
A=$B/wt/sdk/apps
TRIG=up:DESKTOP=t EXTRA="CMDLINE.TXT=$B/m/INIT.TXT TD/DESKTOP.NAP=$A/teradesk/build/dist/DESKTOP.NAP TD/desktop.rsc=$A/teradesk/build/dist/desktop.rsc TD/icons.rsc=$A/teradesk/build/dist/icons.rsc TD/cicons.rsc=$A/teradesk/build/dist/cicons.rsc TD/TERADESK.INF=$B/m/TERADESK.INF" bash m/go.sh t TD.INF 300
TRIG=up:QED=q EXTRA="CMDLINE.TXT=$B/m/INIT.TXT QED/QED.NAP=$A/qed/build/QED.NAP QED/qed.rsc=$A/qed/build/qed.rsc" bash m/go.sh q QED.INF 300
