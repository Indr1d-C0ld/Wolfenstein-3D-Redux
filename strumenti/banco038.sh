#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .re/038/azione
export MEL_TRACE026=1 MEL_TRACE016=1 MEL_PROBE038=1 MEL_FRAMES029="$PWD/.re/038/azione" AUTO27=2 MEL_TEST010=prova038 ECWOLF_PROFILO=qa038probe SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software
log=.re/038/azione.log
timeout -k 2 80 stdbuf -oL strumenti/tracce038.sh it 42 azione avanzata avanzata wasd --res 960 600 >"$log" 2>&1
for key in SILENT STASH HIDDEN_SAVE DISCOVERY LOST ALERT;do grep "${key}038_OK" "$log";done
for key in silent drag drop stash exposed found lost confirm;do grep " ${key}38 " "$log";done
[[ $(grep -c ' found38 ' "$log") == 1 ]]
