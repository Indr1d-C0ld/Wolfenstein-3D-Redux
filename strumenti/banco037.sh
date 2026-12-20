#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
name=${1:-visita}
if [[ $name == azione ]];then export MEL_ENEMY037=1 MEL_TRACE026=1;fi
mkdir -p ".re/037/$name"
export MEL_TRACE037=1 MEL_TRACE016=1 MEL_PROBE037=1 MEL_FRAMES029="$PWD/.re/037/$name" AUTO27=2 MEL_TEST010=prova037 ECWOLF_PROFILO=qa037probe$name SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software
if [[ $name == azione ]];then unset MEL_FRAMES029;fi
timeout -k 2 80 stdbuf -oL strumenti/ombre037.sh it 42 "$name" avanzata avanzata wasd --res 960 600 >.re/037/$name.log 2>&1
log=.re/037/$name.log
if [[ $name == azione ]];then
    grep PATROL037_OK "$log"
    grep SIGHT037_OK "$log"
    grep finish37 "$log"
    grep noise36 "$log"
    grep sweep37 "$log"
else
    grep STEPS037_OK "$log"
    grep LIGHT37 "$log"
    for r in 2 6 12;do grep -q "STEP37 reach=$r " "$log";done
    grep -E 'DIST37|STEP37|COIN37' "$log"
fi
