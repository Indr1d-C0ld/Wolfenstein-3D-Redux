#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
export MEL_FORCE041=1 MEL_TRACE041=1 MEL_PROBE041=1 AUTO27=2 MEL_TEST010=prova041 ECWOLF_PROFILO=qa041force SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software
log=.re/041/resistenza.log
timeout -k 2 65 stdbuf -oL strumenti/contatto041.sh it 42 azione avanzata avanzata wasd --res 480 300 >"$log" 2>&1
for key in LOCK SPLIT ATTACK BENT;do grep "${key}041_OK" "$log";done
