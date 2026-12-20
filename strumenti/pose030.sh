#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
for mode in classica avanzata;do
  mkdir -p .re/030/"$mode"
  MEL_FREEZE030=1 MEL_TRACE030=1 MEL_TRACE016=1 MEL_FRAMES029="$PWD/.re/030/$mode" AUTO27=2 MEL_TEST010=prova030 ECWOLF_PROFILO=qa030"$mode" SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software timeout -k 2 60 stdbuf -oL strumenti/impianto030.sh it 42 visita "$mode" avanzata wasd --res 960 600 >.re/030/"$mode".log 2>&1
  grep POSE030 .re/030/"$mode".log
done
