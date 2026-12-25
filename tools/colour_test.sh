#!/bin/sh
# Restart the game with the current build, then photograph your car's smoke: stock, pink, blue.
cd "$(dirname "$0")/.."
PID=$(tasklist //FI "IMAGENAME eq azimuth.exe" //FO CSV //NH | grep -i azimuth | head -1 | cut -d'"' -f4)
[ -n "$PID" ] && taskkill //PID "$PID" //F
for i in $(seq 1 20); do tasklist | grep -qi azimuth.exe || break; sleep 0.5; done
sh tools/start_game.sh || exit 1
grep "TireSmoke\]" D:/Games/FH2/azimuth-windows/fh2-mods/platform.log | grep -v command: | cut -c1-160
F=../FH2-EventLab/build/tools/fh2mod.exe
$F TireSmoke mine 1 0 0.8; sh tools/burnout.sh pink; $F TireSmoke status
$F TireSmoke mine 0 0.4 1; sh tools/burnout.sh blue; $F TireSmoke status
$F TireSmoke off; sh tools/burnout.sh stock
grep -iE "crash|fault|switched off" D:/Games/FH2/azimuth-windows/fh2-mods/platform.log | tail -5 | cut -c1-200
