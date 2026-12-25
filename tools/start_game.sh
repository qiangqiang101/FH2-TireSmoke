#!/bin/sh
# Install the build and start the game into free roam (uses EventLab's virtual pad and input helpers, next to this repo).
# It won't touch a game that's already running.
cd "$(dirname "$0")/.."
AZ=D:/Games/FH2/azimuth-windows; LOG=$AZ/fh2-mods/platform.log; T=../FH2-EventLab/tools/test
PS="powershell -NoProfile -ExecutionPolicy Bypass -File"
tasklist | grep -qi azimuth.exe && { echo "the game is already running"; exit 1; }
cp -v build/TireSmoke.dll $AZ/fh2-mods/TireSmoke.dll || exit 1
python -c "import socket; socket.create_connection(('127.0.0.1', 47811), timeout=1)" 2>/dev/null || { (python $T/pad.py serve >/dev/null 2>&1 &); sleep 3; }
powershell -NoProfile -Command "Start-Process -FilePath '$AZ/azimuth.exe' -WorkingDirectory '$AZ'"
sleep 8
$PS $T/input.ps1 focus >/dev/null
python $T/pad.py press B >/dev/null; sleep 0.7; python $T/pad.py press B >/dev/null; sleep 0.7
$PS $T/input.ps1 click 151 593 >/dev/null
ready() { grep -q "\[EventLab\] props: ready" $LOG; }
for i in $(seq 1 60); do ready && break; sleep 1; done
ready || { python $T/pad.py press A >/dev/null; for i in $(seq 1 60); do ready && break; sleep 1; done; }
sleep 15
for try in 1 2 3 4; do
    $PS $T/input.ps1 focus >/dev/null; python $T/pad.py press A >/dev/null
    for i in $(seq 1 60); do ../FH2-EventLab/build/tools/fh2mod.exe EventLab status 2>/dev/null | grep -q "world update" && { sleep 6; echo "in the world"; exit 0; }; sleep 1; done
done
echo "the world didn't start"; exit 1
