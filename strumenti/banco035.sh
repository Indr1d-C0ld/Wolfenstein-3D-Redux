#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
name=visita
if [[ ${MEL_CHAIN035:-} == 1 ]];then name=catena;fi
mkdir -p ".re/035/$name"
export MEL_TRACE035=1 MEL_TRACE016=1 MEL_PROBE035=1 MEL_FRAMES029="$PWD/.re/035/$name" AUTO27=2 MEL_TEST010=prova035 ECWOLF_PROFILO=qa035probe$name SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy SDL_RENDER_DRIVER=software
timeout -k 2 80 stdbuf -oL strumenti/rottami035.sh it 42 visita avanzata avanzata wasd --res 960 600 >.re/035/$name.log 2>&1
grep -E "(BREAK|CHAIN)035_OK" .re/035/$name.log
