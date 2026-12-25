#!/bin/sh
# Hold throttle, brake and full lock for a few seconds and take pictures of the smoke: burnout.sh <name> [throttle brake steer]
cd "$(dirname "$0")/.."
T=../FH2-EventLab/tools/test; PS="powershell -NoProfile -ExecutionPolicy Bypass -File"; OUT=${SHOTS:-C:/tmp/tiresmoke}; mkdir -p "$OUT"
$PS $T/input.ps1 focus >/dev/null
python $T/pad.py set "${2:-1}" "${3:-0}" "${4:-1}" >/dev/null; sleep 3
$PS $T/screenshot.ps1 "$OUT/$1_1.png" >/dev/null; sleep 1
$PS $T/screenshot.ps1 "$OUT/$1_2.png" >/dev/null
python $T/pad.py set 0 1 0 >/dev/null; sleep 1.5; python $T/pad.py reset >/dev/null
