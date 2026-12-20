#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .re/039/azione
export MEL_TRACE039=1 MEL_TRACE026=1 MEL_TRACE016=1 MEL_PROBE039=1 MEL_FRAMES029="$PWD/.re/039/azione" AUTO27=2 MEL_TEST010=prova039 ECWOLF_PROFILO=qa039probe SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software
log=.re/039/azione.log
timeout -k 2 80 stdbuf -oL strumenti/gesti039.sh it 42 azione avanzata avanzata wasd --res 960 600 >"$log" 2>&1
for event in HANDS BLOCKED INTERRUPT;do grep "${event}039_OK" "$log";done
for i in {1..8};do grep -qE "^HAND39 [0-9]+ $i " "$log";done
[[ $(grep -c ^LAND39 "$log") == 2 ]]
! grep -E 'MISSING039' "$log"
